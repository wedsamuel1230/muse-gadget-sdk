/*
 * Copyright (c) Meta Platforms, Inc. and affiliates.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

/*
 * ESP32-S3-DevKitC-1 + 2.0" ST7789 (the XiaoZhi breadboard kit plus a panel):
 * ESP32-S3-WROOM-1 N16R8, 16 MB flash, 8 MB octal PSRAM, a 240x320 ST7789 on
 * SPI2, an INMP441 microphone on I2S1, a MAX98357A amplifier on I2S0, and the
 * BOOT button on GPIO 0. No PMU, battery gauge, touch or second button.
 *
 * The pin map and the parts come from
 * https://github.com/wedsamuel1230/muse-gadget-sdk/issues/1 (the proposal for
 * this board), with the panel's control pins as the builder wired them: LCD
 * SCLK 12, MOSI 11, CS 3, DC 9, RST 10, backlight 8; mic WS 4 / SCK 5 / SD 6;
 * amp BCLK 15 / LRC 16 / DIN 7. GPIO 3 is a strapping pin on the S3, sampled
 * at reset only; CS idles high, so it does not hold the chip in a boot mode.
 * GPIO 19 and 20 are the chip's USB, 26-32 the flash and 33-37 the octal
 * PSRAM, so nothing lands on them. SPI2's IO_MUX pins are 11 and 12, which is
 * why the panel takes that bus.
 *
 * The panel runs turned: a 240x320 part drawn as 320x240 landscape, the way
 * board_atk_dnesp32s3_box.c turns the same controller (swap_xy plus
 * mirror(true, false), rotation 1), so LVGL's profile stays ROTATE_0.
 *
 * Audio has no codec chip: the amplifier is a MAX98357A and the microphone an
 * INMP441, both register-less, on separate one-direction I2S buses. That is
 * the same arrangement as board_waveshare_s3_lcd19.c, which this audio half
 * follows: the amplifier is built on esp_codec_dev's dummy codec, and the
 * microphone reads its own channel so its 32-bit slots survive
 * esp_codec_dev_open().
 */
#include <math.h>

#include "driver/gpio.h"
#include "driver/i2s_std.h"
#include "driver/ledc.h"
#include "driver/spi_master.h"
#include "dummy_codec.h" /* dummy_codec_new: the register-less codec */
#include "esp_check.h"
#include "esp_codec_dev.h"
#include "esp_codec_dev_defaults.h" /* audio_codec_new_i2s_data, audio_codec_new_gpio */
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_log.h"
#include "esp_lv_adapter.h"
#include "freertos/FreeRTOS.h"

#include "muse_audio.h"     /* MUSE_AUDIO_RATE */
#include "muse_board.h"
#include "muse_lvgl_hold.h" /* every pause bounded (muse_lvgl_hold.h) */
#include "muse_mem.h"       /* MUSE_UI_CORE, MUSE_UI_PRIORITY */

static const char *TAG = "board";

#define LCD_HOST SPI2_HOST
#define LCD_SCLK GPIO_NUM_12
#define LCD_MOSI GPIO_NUM_11
#define LCD_CS GPIO_NUM_3
#define LCD_DC GPIO_NUM_9
#define LCD_RST GPIO_NUM_10
#define LCD_BL GPIO_NUM_8

/* As the UI draws it: the 240x320 panel turned 90 degrees. */
#define LCD_H_RES 320
#define LCD_V_RES 240
/* 20 MHz: on a breadboard with dupont jumpers, 40 MHz tore the picture into
 * diagonal streaks while the same module ran 40 MHz clean on short probes.
 * Raise it only with short, shielded wiring; these panels take 26-40 MHz. */
#define LCD_PCLK_HZ (20 * 1000 * 1000)
/* Two strips of 320 x 8 (5 KB each) in internal DMA RAM: 32-line buffers run
 * internal RAM down far enough that Link and Muse's sessions cannot connect
 * (board_atk_dnesp32s3_box2.c). */
#define DRAW_BUF_LINES 8

#define BOOT_GPIO GPIO_NUM_0

/* Audio. Neither part has registers and they share no bus: the amplifier is
 * transmit-only on I2S0, the microphone receive-only on I2S1. */
#define AMP_BCLK GPIO_NUM_15
#define AMP_WS GPIO_NUM_16
#define AMP_DOUT GPIO_NUM_7
#define MIC_BCLK GPIO_NUM_5
#define MIC_WS GPIO_NUM_4
#define MIC_DIN GPIO_NUM_6

/* An INMP441 is about -26 dBFS at 94 dB SPL, and this one ran at full scale
 * with Muse's default 30 dB (self-test peak 32767), so the gain is trimmed by
 * 12 dB: set_mic_gain applies `db - MIC_GAIN_OFFSET_DB`. */
#define MIC_GAIN_OFFSET_DB 12

#define BL_LEDC_MODE LEDC_LOW_SPEED_MODE
#define BL_LEDC_CHANNEL LEDC_CHANNEL_0
#define BL_LEDC_TIMER LEDC_TIMER_0
#define BL_LEDC_RES LEDC_TIMER_10_BIT
#define BL_DUTY_MAX ((1u << 10) - 1u)

static esp_lcd_panel_handle_t s_panel;
static esp_lcd_panel_io_handle_t s_io;
static muse_gpio_button_t s_boot;
static i2s_chan_handle_t s_mic_rx;
static int s_mic_gain_q8 = 256;
static int32_t s_mic_dc[2];            /* each slot's zero level, x256 */

static esp_err_t init(void)
{
    /* The backlight is active high on the usual module: 0 holds it off until
     * the panel is up, and brightness scales the duty. */
    const ledc_timer_config_t timer = {
        .speed_mode = BL_LEDC_MODE,
        .duty_resolution = BL_LEDC_RES,
        .timer_num = BL_LEDC_TIMER,
        .freq_hz = 5000,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    ESP_RETURN_ON_ERROR(ledc_timer_config(&timer), TAG, "backlight timer");
    const ledc_channel_config_t channel = {
        .gpio_num = LCD_BL,
        .speed_mode = BL_LEDC_MODE,
        .channel = BL_LEDC_CHANNEL,
        .timer_sel = BL_LEDC_TIMER,
        .duty = 0,
        .hpoint = 0,
    };
    ESP_RETURN_ON_ERROR(ledc_channel_config(&channel), TAG, "backlight channel");

    ESP_RETURN_ON_ERROR(muse_gpio_button_init(&s_boot, BOOT_GPIO), TAG, "boot button");
    return ESP_OK;
}

static lv_display_t *display_start(lv_indev_t **touch)
{
    *touch = NULL; /* no touch panel on the breadboard kit */

    const spi_bus_config_t bus = {
        .sclk_io_num = LCD_SCLK,
        .mosi_io_num = LCD_MOSI,
        .miso_io_num = GPIO_NUM_NC,
        .quadwp_io_num = GPIO_NUM_NC,
        .quadhd_io_num = GPIO_NUM_NC,
        .max_transfer_sz = LCD_H_RES * DRAW_BUF_LINES * (int)sizeof(uint16_t),
    };
    if (spi_bus_initialize(LCD_HOST, &bus, SPI_DMA_CH_AUTO) != ESP_OK) {
        ESP_LOGE(TAG, "spi bus");
        return NULL;
    }
    const esp_lcd_panel_io_spi_config_t io_cfg = {
        .cs_gpio_num = LCD_CS,
        .dc_gpio_num = LCD_DC,
        .spi_mode = 0,
        .pclk_hz = LCD_PCLK_HZ,
        .trans_queue_depth = 32,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
    };
    if (esp_lcd_new_panel_io_spi(LCD_HOST, &io_cfg, &s_io) != ESP_OK) {
        ESP_LOGE(TAG, "panel io");
        return NULL;
    }
    const esp_lcd_panel_dev_config_t panel_cfg = {
        .reset_gpio_num = LCD_RST,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB,
        .bits_per_pixel = 16,
    };
    if (esp_lcd_new_panel_st7789(s_io, &panel_cfg, &s_panel) != ESP_OK) {
        ESP_LOGE(TAG, "panel");
        return NULL;
    }
    esp_lcd_panel_reset(s_panel);
    esp_lcd_panel_init(s_panel);
    /* Every ST7789 backend in this tree inverts; these modules expect it. */
    esp_lcd_panel_invert_color(s_panel, true);
    /* The 240x320 panel is a full 240x320 controller: no gap, no offsets. A
     * module that rolls the picture needs set_gap(0, 80) instead. */
    esp_lcd_panel_set_gap(s_panel, 0, 0);
    /* Landscape: rotation 1 of the controller, as the ATK boxes do it. */
    esp_lcd_panel_swap_xy(s_panel, true);
    esp_lcd_panel_mirror(s_panel, true, false);
    esp_lcd_panel_disp_on_off(s_panel, true);

    esp_lv_adapter_config_t adapter_cfg = ESP_LV_ADAPTER_DEFAULT_CONFIG();
    adapter_cfg.task_core_id = MUSE_UI_CORE;
    adapter_cfg.task_priority = MUSE_UI_PRIORITY;
    if (esp_lv_adapter_init(&adapter_cfg) != ESP_OK) {
        ESP_LOGE(TAG, "lv adapter");
        return NULL;
    }
    const esp_lv_adapter_display_config_t disp_cfg = {
        .panel = s_panel,
        .panel_io = s_io,
        .profile = {
            .interface = ESP_LV_ADAPTER_PANEL_IF_OTHER,
            .rotation = ESP_LV_ADAPTER_ROTATE_0, /* the panel is already turned */
            .hor_res = LCD_H_RES,
            .ver_res = LCD_V_RES,
            .buffer_height = DRAW_BUF_LINES,
            .use_psram = false,
            .require_double_buffer = true,
        },
        .tear_avoid_mode = ESP_LV_ADAPTER_TEAR_AVOID_MODE_NONE,
    };
    lv_display_t *disp = esp_lv_adapter_register_display(&disp_cfg);
    if (!disp || esp_lv_adapter_start() != ESP_OK) {
        ESP_LOGE(TAG, "lv display");
        return NULL;
    }
    return disp;
}

static bool display_lock(int timeout_ms)
{
    return esp_lv_adapter_lock(timeout_ms) == ESP_OK;
}

static void set_brightness(int pct)
{
    if (pct < 0) pct = 0;
    if (pct > 100) pct = 100;
    ledc_set_duty(BL_LEDC_MODE, BL_LEDC_CHANNEL, (uint32_t)pct * BL_DUTY_MAX / 100);
    ledc_update_duty(BL_LEDC_MODE, BL_LEDC_CHANNEL);
}

static void panel_sleep(bool sleep)
{
    esp_lcd_panel_disp_sleep(s_panel, sleep);   /* SLPIN/SLPOUT; GRAM is kept */
}

static void display_pause(bool pause)
{
    muse_lvgl_hold(MUSE_LVGL_HOLD_SCREEN, pause);
}

static unsigned poll_buttons(void)
{
    /* One button, so it is the talk button: push-to-talk and pairing
     * confirmation. There is no touch and no second key, so Settings are
     * unreachable on the device; setup is over BLE (the AtomS3 profile
     * has the same shape). */
    return muse_gpio_button_poll(&s_boot);
}

static void wait_buttons(int timeout_ms)
{
    muse_gpio_button_t *const buttons[] = {&s_boot};
    muse_gpio_buttons_wait(buttons, 1, timeout_ms);
}

/* The microphone's data interface. It has no set_fmt, so esp_codec_dev_open()
 * can't reconfigure the channel back to 16-bit slots. */
static int mic_enable(const audio_codec_data_if_t *h, esp_codec_dev_type_t type, bool on)
{
    (void)h;
    (void)type;
    (void)on;
    return ESP_CODEC_DEV_OK;
}

/* A MEMS mic's slot has a small DC offset, which the gain would turn into
 * clipping: each slot's zero level is tracked and taken off first. */
static int mic_read(const audio_codec_data_if_t *h, uint8_t *data, int size)
{
    (void)h;
    size_t got;
    if (i2s_channel_read(s_mic_rx, data, size, &got, pdMS_TO_TICKS(1000)) != ESP_OK || got != (size_t)size) {
        return ESP_CODEC_DEV_READ_FAIL;
    }
    int16_t *s = (int16_t *)data;
    for (int i = 0; i < size / 2; i++) {
        int32_t *dc = &s_mic_dc[i & 1];
        *dc += (s[i] * 256 - *dc) >> 8;
        int v = (s[i] - (*dc >> 8)) * s_mic_gain_q8 >> 8;
        s[i] = v > INT16_MAX ? INT16_MAX : v < INT16_MIN ? INT16_MIN : v;
    }
    return ESP_CODEC_DEV_OK;
}

/* The dummy codec has no gain, so the mic's gain is applied in mic_read. */
static void set_mic_gain(esp_codec_dev_handle_t mic, int db)
{
    (void)mic;
    s_mic_gain_q8 = (int)(256.0f * powf(10.0f, (db - MIC_GAIN_OFFSET_DB) / 20.0f));
}

/* The amplifier is register-less, so it is built on the dummy codec: the I2S
 * data interface does the work and `pa_pin = -1` says there is no enable line
 * to drive. Muse wants one duplex bus, but this board has two single-direction
 * ones, so each gets its own esp_codec_dev handle. */
static esp_err_t audio_init(esp_codec_dev_handle_t *spk, esp_codec_dev_handle_t *mic)
{
    i2s_chan_handle_t amp_tx = NULL;
    i2s_chan_config_t amp_chan = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    amp_chan.auto_clear = true;
    ESP_RETURN_ON_ERROR(i2s_new_channel(&amp_chan, &amp_tx, NULL), TAG, "amp channel");
    const i2s_std_config_t amp_std = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(MUSE_AUDIO_RATE),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT,
                                                        I2S_SLOT_MODE_STEREO),
        .gpio_cfg = {
            .mclk = I2S_GPIO_UNUSED,
            .bclk = AMP_BCLK,
            .ws = AMP_WS,
            .dout = AMP_DOUT,
            .din = I2S_GPIO_UNUSED,
        },
    };
    ESP_RETURN_ON_ERROR(i2s_channel_init_std_mode(amp_tx, &amp_std), TAG, "amp std");
    ESP_RETURN_ON_ERROR(i2s_channel_enable(amp_tx), TAG, "amp enable");

    i2s_chan_config_t mic_chan = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_1, I2S_ROLE_MASTER);
    mic_chan.auto_clear = true;
    ESP_RETURN_ON_ERROR(i2s_new_channel(&mic_chan, NULL, &s_mic_rx), TAG, "mic channel");
    i2s_std_config_t mic_std = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(MUSE_AUDIO_RATE),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT,
                                                        I2S_SLOT_MODE_STEREO),
        .gpio_cfg = {
            .mclk = I2S_GPIO_UNUSED,
            .bclk = MIC_BCLK,
            .ws = MIC_WS,
            .dout = I2S_GPIO_UNUSED,
            .din = MIC_DIN,
        },
    };
    /* 32-bit slots (64 clocks a frame), which an INMP441 needs. Each sample is
     * the slot's top 16 bits. */
    mic_std.slot_cfg.slot_bit_width = I2S_SLOT_BIT_WIDTH_32BIT;
    mic_std.slot_cfg.ws_width = 32;
    ESP_RETURN_ON_ERROR(i2s_channel_init_std_mode(s_mic_rx, &mic_std), TAG, "mic std");
    ESP_RETURN_ON_ERROR(i2s_channel_enable(s_mic_rx), TAG, "mic enable");

    audio_codec_i2s_cfg_t amp_i2s = { .port = I2S_NUM_0, .tx_handle = amp_tx };
    const audio_codec_data_if_t *amp_data = audio_codec_new_i2s_data(&amp_i2s);
    const audio_codec_gpio_if_t *gpio_if = audio_codec_new_gpio();
    ESP_RETURN_ON_FALSE(amp_data && gpio_if, ESP_ERR_NO_MEM, TAG, "codec interfaces");

    dummy_codec_cfg_t amp_dummy = { .gpio_if = gpio_if, .pa_pin = -1 };
    const audio_codec_if_t *amp_codec = dummy_codec_new(&amp_dummy);
    ESP_RETURN_ON_FALSE(amp_codec, ESP_FAIL, TAG, "dummy codec");
    static const audio_codec_data_if_t mic_data = { .enable = mic_enable, .read = mic_read };

    /* Non-const: esp_codec_dev_new takes a plain esp_codec_dev_cfg_t *. */
    esp_codec_dev_cfg_t out_cfg = {
        .dev_type = ESP_CODEC_DEV_TYPE_OUT,
        .codec_if = amp_codec,
        .data_if = amp_data,
    };
    esp_codec_dev_cfg_t in_cfg = {
        .dev_type = ESP_CODEC_DEV_TYPE_IN,
        .data_if = &mic_data,
    };
    *spk = esp_codec_dev_new(&out_cfg);
    *mic = esp_codec_dev_new(&in_cfg);
    ESP_RETURN_ON_FALSE(*spk && *mic, ESP_FAIL, TAG, "codec dev");
    ESP_LOGI(TAG, "audio: MAX98357 on I2S0 tx, INMP441 on I2S1 rx");
    return ESP_OK;
}

static const muse_board_t s_board = {
    /* The model name; devices/README.md lists it under the same words. */
    .name = "ESP32-S3-DevKitC-1 with 2.0-inch ST7789",
    .width = LCD_H_RES,
    .height = LCD_V_RES,
    .round = false,
    .touch = false,
    .diagonal_in = 2.0f,
    .talk_button = "boot",
    /* BOOT sits on the left edge under the USB sockets, and it is the only
     * key: no aux hint, and Settings are unreachable on the device; setup is
     * over BLE. */
    .talk_hint = { LV_ALIGN_BOTTOM_LEFT, 10, -10 },
    .frame_ms = 40,
    .init = init,
    .display_start = display_start,
    .display_lock = display_lock,
    .display_unlock = esp_lv_adapter_unlock,
    .set_brightness = set_brightness,
    .panel_sleep = panel_sleep,
    .display_pause = display_pause,
    .audio_init = audio_init,
    .mic_slot = 0,              /* one mic, on the left slot */
    .set_mic_gain = set_mic_gain,
    .poll_buttons = poll_buttons,
    .wait_buttons = wait_buttons,
    /* No battery gauge, and no PMU or latch to power off with, so no
     * .read_power and no .power_off: Settings offers no Power off. */
};

/* Home Link's app_main starts Muse with this board (main/main.c). */
const muse_board_t *muse_board_get(void)
{
    return &s_board;
}
