# Verification — ESP32-S3-DevKitC-1 + ST7789 2.0" board profile

Machine: macOS 25.6 arm64, no board attached. ESP-IDF v6.0.3 was installed at
`~/.espressif/v6.0.3/esp-idf` for this run, because the repository's config
gate rejects v6.0.2 (`CONFIG_MBEDTLS_CERTIFICATE_BUNDLE_CROSS_SIGNED_VERIFY
needs ESP-IDF v6.0.3 or later`).

| # | Requirement | Check | Result |
|---|---|---|---|
| R1 | Kconfig, CMake branch, component rule | `tests/test_esp32s3_devkitc_st7789.py::test_kconfig_and_component_rule_know_it` | pass (13-test run, 2026-12-10) |
| R2 | Board identity (320×240, no touch, 2.0") | `test_landscape_geometry`, `test_no_touch_and_no_power_off`, `.name` assertion | pass |
| R3 | ST7789 landscape panel, 8-line internal buffers | `test_landscape_geometry`, and the board build compiling `board_esp32s3_devkitc_st7789.c` | pass |
| R4 | Backlight LEDC on GPIO21 | `test_pins_follow_the_proposal` (`LCD_BL 21`) + build | pass |
| R5 | MAX98357A on I2S0, INMP441 on I2S1 with 32-bit slots | `test_pins_follow_the_proposal` + build (compiles `dummy_codec_new`, `mic_read`) | pass (build-level only) |
| R6 | BOOT is the talk button, no touch/aux | `test_no_touch_and_no_power_off` | pass |
| R7 | Overlay: 16 MB flash, octal PSRAM, USB-Serial/JTAG, dummy codec | `test_overlay_selects_the_board`; generated `build-muse-esp32s3-devkitc-st7789/sdkconfig` shows `CONFIG_MUSE_BOARD_ESP32S3_DEVKITC_ST7789=y`, `CONFIG_SPIRAM_MODE_OCT=y`, `CONFIG_CODEC_DUMMY_SUPPORT=y`, `CONFIG_MUSE_DEVICE_MODEL_NAME="ESP32-S3-DevKitC-1 with 2.0-inch ST7789"` | pass |
| R8 | Helper, port, avatar alias | `test_tools_know_it`; `tools/muse/board.sh dir devkitc-st7789` | pass |
| R9 | Docs rows and limits | `grep` in `devices/README.md`, `esp32/AGENTS.md` (board row, section, features column, build table) | pass |
| R10 | CI builds the board | `test_ci_builds_it` against `.github/workflows/esp32.yml` | pass |
| R11 | Wiring regression test exists and passes | `python3 -m unittest tests.test_esp32s3_devkitc_st7789` | 7 tests, OK |
| — | Firmware build | `IDF_EXPORT=$HOME/.espressif/v6.0.3/esp-idf/export.sh tools/muse/board.sh build devkitc-st7789` (after `rm -rf build-muse-esp32s3-devkitc-st7789`) | **pass**: `Project build complete`; `muse-gadget.bin` 0x221000 B, smallest app partition 0x400000 B, 47 % free |
| — | Whole host suite | `python3 -m unittest discover -s tests -p 'test_*.py'` with v6.0.3 exported | 2377 tests: 26 failures, 4 errors, 46 skipped. Every failing module is outside this change: Apple clang 21's `-Werror,-Wunused-function`/`-Wunneeded-internal-declaration` on test harness fakes (`test_owner_data`, `test_lwip_tcp_options`, `test_setup_ota_round`, `test_mg_play`, `test_mg_ble`, `test_ble_ota`, `test_link_wifi_known`, `test_noise_device_key_handshake`, `test_link_open_wifi_setup`), FreeInk's source not checked out (`test_muse_eink_*`), and libopus not present (`test_mg_codecs`). The modules around this change pass: `test_esp32s3_devkitc_st7789` (7), `test_atk_dnesp32s3_box2`, `test_avatar_install`, `test_ble_gadget_boards`, `test_board_sh_logs`, `test_minimal_profile`, `test_link_oled_status` |

## Environment notes

- The board build with the machine's default `idf.py` (v6.0.2) stops at the
  config gate, not at this board's code. With v6.0.3 exported it builds.
- `tests.test_avatar_install` and one test in it run `idf.py` from `PATH`; with
  v6.0.2 exported they fail on the same gate, which is why the suite is run
  with v6.0.3 exported.

## Not verified (no hardware)

- Boot log, pairing, avatar render, touch-free Settings reachability on a
  device.
- Panel orientation, inversion, SPI clock tolerance and the 0/80 gap question
  on a retail module.
- Microphone level and amplifier output.
