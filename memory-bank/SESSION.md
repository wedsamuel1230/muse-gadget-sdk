# Session Log

## 2026-12-10 — Pipeline init + ESP32-S3-DevKitC-1/ST7789 board profile

**Objective:** Stand up this repository's agent pipeline (`AGENTS.md`,
`PIPELINE.md`, `memory-bank/`) and implement fork issue #1: a full-UI board
profile for an ESP32-S3-DevKitC-1 (N16R8) with a 2.0" 240×320 ST7789 panel run
as 320×240 landscape, an INMP441 mic and a MAX98357A amp.

**Actions:**
- Initialized `memory-bank/` from the `memory-bank-management` templates and
  wrote the repository's `AGENTS.md` and `PIPELINE.md`.
- Discovered the board recipe and the closest existing profiles
  (`board_waveshare_s3_lcd19.c` for the register-less INMP441/MAX98357 audio,
  `board_atk_dnesp32s3_box*.c` for a 320×240 ST7789 landscape panel).
- Split the issue into tickets under
  `memory-bank/plans/2026-12-10-esp32s3-devkitc-st7789/`.

**Verified:**
- `python3 -m unittest tests.test_esp32s3_devkitc_st7789` → 7 tests, OK.
- `IDF_EXPORT=$HOME/.espressif/v6.0.3/esp-idf/export.sh tools/muse/board.sh build devkitc-st7789` → `Project build complete`, `muse-gadget.bin` 0x221000 B, 47 % of the app partition free, no compiler warnings from the new file.
- Generated `build-muse-esp32s3-devkitc-st7789/sdkconfig` → `CONFIG_MUSE_BOARD_ID="esp32s3_devkitc_st7789"`, `CONFIG_SPIRAM_MODE_OCT=y`, `CONFIG_HOMEHUB_BUTTON_GPIO=0`, `CONFIG_CODEC_DUMMY_SUPPORT=y`.
- `tools/muse/board.sh dir devkitc-st7789` → `build-muse-esp32s3-devkitc-st7789`.
- Whole suite (v6.0.3 exported): 2377 tests, 26 failures + 4 errors + 46 skips, all in modules this change does not touch (Apple clang 21 `-Werror` on harness fakes, missing FreeInk and libopus); `test_avatar_install`, `test_board_sh_logs`, `test_ble_gadget_boards`, `test_minimal_profile`, `test_link_oled_status`, `test_atk_dnesp32s3_box2` pass.
- Earlier board build under the machine's default ESP-IDF v6.0.2 failed only at `cmake/validate_config.cmake:190` (needs ≥ v6.0.3); v6.0.3 was installed to `/Users/wed/.espressif/v6.0.3/esp-idf` for this run.
- `ctest --test-dir esp32/simulator/build` after adding `MUSE_SIM_BOARD=devkitc`
  → 76/76 passed; simulator logs `UI up: 320x240, 160 px Muse`; home,
  listening, thinking and 4-line subtitles render without clipping.
- Flashed board: backlight on, panel black. Console excerpt shows
  `muse_audio: self-test @ 30 dB: mic L -22.0 dBFS`, heartbeat, no error line;
  the `muse_ui: UI up` line was not in the pasted window, so the panel path is
  still the suspect. Awaiting the first 5 s of the log.

**Decisions:**
- [DEC] Landscape 320×240 (Wed's call), via `esp_lcd_panel_swap_xy` +
  `esp_lcd_panel_mirror(true, false)`, the way the ATK boxes turn the same
  panel; `ESP_LV_ADAPTER_ROTATE_0` in the profile.
- [DEC] Draw buffers: 8 lines × 320 px, internal RAM, double-buffered — the
  ATK box2 lesson at this width.
- [DEC] One button (BOOT) means talk only; there is no touch or menu key, so
  Settings are unreachable on the device and set-up is over BLE, as on the
  AtomS3 profile.

**Status:** ✅ Complete — build, docs, CI, UI and the panel are proved on
Wed's unit (20 MHz; see the hardware outcome below).

**Bring-up outcome (same session, hardware):**
- Boots and runs: `muse: board: ESP32-S3-DevKitC-1 with 2.0-inch ST7789`,
  `muse_ui: UI up: 320x240, 160 px Muse`, audio self-test, mic audible.
- Standalone probe on the same pins fills colours at 40 MHz mode 0 → panel,
  driver and wiring topology are sound in isolation.
- Under the full firmware the panel's SPI command stream is unreliable: 2 of 6
  labelled colour slots landed in the last boot, INVON applied on some boots
  and not others, LVGL's flush pixels (logged, ret 0) did not reach the glass.
  Ruled out: clock rate (1 MHz failed too), io instance/queue depth, LVGL,
  the board file's code path. No camera was attached. Only serial-visible
  correlation: the USB console dies on boots whose Wi-Fi scan runs, and was
  stable on the one boot with no scan.
- Diagnosis detail: H1-H21 rows in
  `plans/2026-12-10-esp32s3-devkitc-st7789/verification.md`.
- All `BRING-UP-ONLY` diagnostic code removed; the board file and overlay are
  back to their committed content and rebuilt clean.
- After Wed replaced the dupont jumpers and the panel clock dropped to
  **20 MHz**, the unit renders the setup screen (`Set up Wi-Fi`,
  `MuseGadget-6F1280`) and the avatar in 320x240 landscape, photographed by
  Wed. 40 MHz on the same wiring streaked the picture, so the earlier
  intermittent command loss was the 40 MHz/long-jumper combination.
- Still open on the unit: pairing/Wi-Fi end to end, mic level (peak 32767
  clips), amplifier output, avatar frame rate.

**Lessons:**
- [P0] A display bring-up must light the backlight before drawing: this
  board's LEDC duty is 0 until the UI applies brightness, so a pre-UI colour
  window is invisible and looks like a dead panel.
- [P0] Proving the panel with a standalone probe first is what separated
  "firmware wrong" from "wire loses commands"; it cost one small project and
  saved the whole bisect.
- [P1] IDF v6's SPI panel io is not thread-safe: after
  `esp_lv_adapter_start()` only the LVGL worker may touch it, or the boot task
  deadlocks. Instrument through `esp_lv_adapter_set_draw_bitmap_callbacks`.

---
