# Tickets — ESP32-S3-DevKitC-1 + ST7789 2.0" board profile

One session. Order matters only through the blocking edges; each ticket ends
with its own acceptance check.

## T1 — Board source
**Blocked by:** none
**Files:** `esp32/components/muse/boards/board_esp32s3_devkitc_st7789.c` (new)
**Change:** `muse_board_t` with `.name = "ESP32-S3-DevKitC-1 + ST7789 2.0\""`,
`width 320 / height 240`, `round false`, `touch false`, `diagonal_in 2.0`,
`talk_button "boot"`; `init()` (LEDC backlight on GPIO21, BOOT button),
`display_start()` (SPI2, ST7789 40 MHz, invert, swap_xy + mirror, no gap,
8-line buffers, `ROTATE_0`), `set_brightness`, `panel_sleep`, `poll_buttons`,
`wait_buttons`, `audio_init`/`mic_read`/`set_mic_gain` copied from the
Waveshare 1.9 profile with this pin map.
**Acceptance:** compiles in the board build (T2 makes it reachable); the file
carries the Apache header and a comment citing issue #1 and the pins.

## T2 — Kconfig, CMake, managed components
**Blocked by:** T1 (source exists)
**Files:** `esp32/components/muse/Kconfig` (choice entry + `MUSE_BOARD_ID`
default), `esp32/components/muse/CMakeLists.txt` (branch),
`esp32/components/muse/idf_component.yml` (id in the `esp_lvgl_adapter` list)
**Acceptance:** `grep -n esp32s3_devkitc_st7789` finds all three; no target
other than `esp32s3` can select the board.

## T3 — Overlay
**Blocked by:** T2 (Kconfig symbol exists)
**Files:** `esp32/devices/sdkconfig.muse-esp32s3-devkitc-st7789` (new)
**Acceptance:** sets `CONFIG_IDF_TARGET="esp32s3"`,
`CONFIG_MUSE_BOARD_ESP32S3_DEVKITC_ST7789=y`, model id/name, 16 MB flash,
octal PSRAM, USB-Serial/JTAG console, `CONFIG_CODEC_DUMMY_SUPPORT=y`, and the
panel's LVGL draw-unit / Wi-Fi buffer tuning; overlay header comment names
chip, flash, PSRAM, USB, panel and pins.

## T4 — Helper, port and avatar wiring
**Blocked by:** T3 (profile suffix decided)
**Files:** `esp32/tools/muse/board.sh` (case + two usage strings),
`esp32/tools/muse/ports.py` (`USB`, `COMMANDS`), `esp32/tools/muse/avatar.py`
(`BOARDS`, `CHAT_BOARDS`)
**Acceptance:** `tools/muse/board.sh dir devkitc-st7789` prints
`build-muse-esp32s3-devkitc-st7789`; `python3 tools/muse/ports.py --help`
still runs.

## T5 — Docs and CI
**Blocked by:** T2, T3 (names fixed)
**Files:** `esp32/devices/README.md` (board row, features column, per-board
profile row, a short section), `esp32/AGENTS.md` (supported-boards table row),
`.github/workflows/esp32.yml` (board at the end of the build list)
**Acceptance:** the board appears with its limits: no touch, one button,
Settings over BLE, not yet run on hardware; CI would build its overlay pair.

## T5b — Wiring regression test
**Blocked by:** T1-T5
**Files:** `esp32/tests/test_esp32s3_devkitc_st7789.py` (new)
**Acceptance:** the test fails if the CI entry, overlay, Kconfig id, helper
alias, landscape rotation or pin map is dropped.

## T6 — Verify
**Blocked by:** T1-T5b
**Acceptance (commands, output recorded in `verification.md`):**
1. `cd esp32 && python3 -m unittest discover -s tests -p 'test_*.py'`
2. `cd esp32 && tools/muse/board.sh build devkitc-st7789`

## T7 — Learn
**Blocked by:** T6
**Acceptance:** `verification.md` rows carry command output; `SESSION.md`
entry updated with `Verified:`; `activeContext.md` names the next action.
