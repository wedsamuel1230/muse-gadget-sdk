# Spec — ESP32-S3-DevKitC-1 + ST7789 2.0" board profile

## Behaviour

A new selectable full-UI board ("ESP32-S3-DevKitC-1 + ST7789 2.0\"") that
draws the Muse avatar and settings UI on a 240×320 ST7789 SPI panel turned to
**320×240 landscape**, records from an INMP441 and plays through a MAX98357A,
and uses BOOT as push-to-talk and pairing confirmation.

## Requirements

| # | Requirement | Seam |
|---|---|---|
| R1 | `CONFIG_MUSE_BOARD_ESP32S3_DEVKITC_ST7789=y` builds `boards/board_esp32s3_devkitc_st7789.c` for `esp32s3` only | `components/muse/Kconfig`, `CMakeLists.txt` |
| R2 | The board reports itself as 320×240, non-round, non-touch, 2.0", `muse_board_get()` returns it | board file `s_board` |
| R3 | Panel: ST7789 over SPI2 (SCLK 12, MOSI 11, CS 10, DC 9, RST 8), 40 MHz, inverted, `swap_xy` + `mirror(true,false)`, no gap, 8-line double buffers in internal RAM | `display_start()` |
| R4 | Backlight on GPIO21, LEDC PWM, 10-bit, 0-100 % brightness | `init()`, `set_brightness()` |
| R5 | Audio: MAX98357A on I2S0 (BCLK 15, LRC 16, DIN 7) through `dummy_codec_new`; INMP441 on I2S1 (BCLK 5, WS 4, DIN 6) with 32-bit slots, DC tracking and software mic gain | `audio_init()`, `mic_read()`, `set_mic_gain()` |
| R6 | BOOT (GPIO0) is the talk button; `poll_buttons`/`wait_buttons` use it; no touch, no aux | `init()`, `poll_buttons()` |
| R7 | Overlay loads after `sdkconfig.muse`, pins the 16 MB flash / octal 8 MB PSRAM / USB-Serial/JTAG console profile, and enables `CONFIG_CODEC_DUMMY_SUPPORT` | `devices/sdkconfig.muse-esp32s3-devkitc-st7789` |
| R8 | `tools/muse/board.sh build devkitc-st7789` builds it; the port map and avatar map know the alias | `tools/muse/board.sh`, `ports.py`, `avatar.py` |
| R9 | Docs list the board and its limits (no touch, one button, no menu key, set up over BLE, untested on hardware) | `devices/README.md`, `esp32/AGENTS.md` |
| R10 | CI builds `muse-esp32s3-devkitc-st7789` with `sdkconfig.muse` then this overlay, appended at the end of the build list | `.github/workflows/esp32.yml` |
| R11 | A host test pins the wiring, the landscape geometry and the pin map | `esp32/tests/test_esp32s3_devkitc_st7789.py` |

## Constraints

- Pins and parts come from issue #1; the file cites the issue and the design
  it copies.
- No new managed component: `esp_lcd_panel_st7789` is part of ESP-IDF, and the
  LVGL adapter already ships for other boards — the id only joins that rule.
- No hardware is attached: proof is the host suite plus a clean board build.

## Out of scope

- Hardware validation, screenshots, upstream PR.
- Touch, battery gauge, power-off latch (the devkit has none).
