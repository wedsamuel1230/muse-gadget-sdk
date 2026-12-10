# Active Context

## Agent Context

- Repository: `/Users/wed/Documents/project/GitHub/muse-gadget-sdk`, fork of
  `facebookincubator/muse-gadget-sdk`; work happens on `main` locally.
- Pipeline: `PIPELINE.md` (single session unless stated otherwise).
  Directory rules: root `AGENTS.md`, `esp32/AGENTS.md`,
  `esp32/devices/AGENTS.md` (board recipe), `linux/AGENTS.md`,
  `zephyr/AGENTS.md`.
- Toolchain present: `idf.py` → ESP-IDF **v6.0.2** at
  `~/.espressif/v6.0.2/esp-idf` (repo asks for v6.0.3), `python3` 3.14,
  `uv`, `node`. No board is attached.
- Checks: `cd esp32 && python3 -m unittest discover -s tests -p 'test_*.py'`;
  `cd esp32 && tools/muse/board.sh build <alias>`; `node --test
  web-flasher/tests/*.test.mjs`; `cd linux && python -m pytest -q`.
- Decisions already taken for issue #1: UI runs **320×240 landscape** (panel
  turned, `swap_xy` + `mirror`), portrait rejected; draw buffers 8 lines in
  internal RAM; SPI 40 MHz; ST7789 invert on.

## Current Task

Fork issue #1 — board profile for ESP32-S3-DevKitC-1 (N16R8) + 2.0" 240×320
ST7789 + INMP441 mic + MAX98357A amp. Plan folder:
`memory-bank/plans/2026-12-10-esp32s3-devkitc-st7789/`. Board, overlay, helper,
CI and docs are in place and the board builds under ESP-IDF v6.0.3; the
whole-suite run is the last check.

## Pending

- [x] T1: board source `components/muse/boards/board_esp32s3_devkitc_st7789.c`
- [x] T2: Kconfig + `MUSE_BOARD_ID`, CMakeLists branch, managed-component rule
- [x] T3: overlay `devices/sdkconfig.muse-esp32s3-devkitc-st7789`
- [x] T4: helper wiring (`board.sh`, `ports.py`, `avatar.py`)
- [x] T5: docs (`devices/README.md`, `esp32/AGENTS.md`, CI matrix)
- [x] T5b: `esp32/tests/test_esp32s3_devkitc_st7789.py`
- [x] T6: `board.sh build devkitc-st7789` under v6.0.3
- [x] T6: host suite run; failures are environment-only, none in the touched modules
- [x] T7: SESSION `Verified:` line and `verification.md` rows
- [ ] **Next:** hardware run on Wed's parts — orientation/inversion, 40 MHz vs 26 MHz, gap 0 vs 80, mic level, amplifier output
- [ ] Then: upstream PR (master-plan milestone 4)

## Recovery Instructions

1. Read this file, then `memory-bank/SESSION.md` (latest entry), then
   `memory-bank/plans/2026-12-10-esp32s3-devkitc-st7789/verification.md`.
2. Build the board with
   `IDF_EXPORT=$HOME/.espressif/v6.0.3/esp-idf/export.sh tools/muse/board.sh
   build devkitc-st7789`; the machine's default `idf.py` is v6.0.2 and is
   rejected by `cmake/validate_config.cmake`. Export the same before the host
   suite (`tests.test_avatar_install` runs `idf.py`).
3. Record the suite result in `verification.md` before calling the work done.
4. No hardware attached: a build is build-level proof; say so instead of
   claiming a boot test.

---
*Last Updated: 2026-12-10*
