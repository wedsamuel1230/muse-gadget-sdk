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

#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "esp_err.h"
#include "esp_lcd_touch.h"
#include "lvgl.h"
#include "muse_input.h"

/* Reads in a row that fail before a press the panel can no longer read ends, as lost (it clicks nothing). */
#define MUSE_LCD_TOUCH_LOST_READS 3
#define MUSE_LCD_TOUCH_POINTS 5

/* esp_lvgl_adapter's touch read for a panel read through esp_lcd_touch (custom_touch_read). The adapter's own read
 * ignores esp_lcd_touch_read_data()'s error and reports no finger, a lift for pairing and a release (a click) for
 * LVGL. Here a failed read is no read, neither a lift nor a touch, until a read works (muse_input_touch_read_failed:
 * where the adapter reads only after the panel's interrupt it returns its last state between reads without calling
 * this, so that state is no read either), and returns the last read's points with ESP_OK, since the adapter releases
 * the press on any error. Failed reads end a held press as lost (no click): three in a row, or the first where the
 * adapter reads only after the panel's interrupt (none may follow). One touch panel per board, read on LVGL's task. */
static inline esp_err_t muse_lcd_touch_read(esp_lcd_touch_handle_t tp, esp_lcd_touch_point_data_t *points,
                                            uint8_t *count, uint8_t max_count, void *ctx)
{
    (void)ctx;
    static esp_lcd_touch_point_data_t last[MUSE_LCD_TOUCH_POINTS];
    static uint8_t last_count;
    static int failed;
    static bool lost;
    bool ok = esp_lcd_touch_read_data(tp) == ESP_OK && esp_lcd_touch_get_data(tp, points, count, max_count) == ESP_OK;
    muse_input_touch_read_failed(!ok);   /* not read: neither a lift nor a touch for pairing's order; the press stays */
    if (ok) {
        failed = 0;
        last_count = *count < MUSE_LCD_TOUCH_POINTS ? *count : MUSE_LCD_TOUCH_POINTS;
        memcpy(last, points, last_count * sizeof(*points));
    } else {
        bool irq = tp->config.int_gpio_num != GPIO_NUM_NC;   /* as the adapter decides */
        if (last_count && (irq || ++failed >= MUSE_LCD_TOUCH_LOST_READS)) {
            last_count = 0;
            failed = 0;
            lost = true;
        }
        *count = last_count < max_count ? last_count : max_count;
        memcpy(points, last, *count * sizeof(*points));
    }
    lv_indev_t *indev = lv_indev_active();   /* LVGL's read of this panel, or NULL (a read outside it) */
    if (lost && indev) {
        lv_indev_wait_release(indev);   /* ended by failed reads: no click */
        lost = false;
    }
    return ESP_OK;
}
