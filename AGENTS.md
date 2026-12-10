# AGENTS.md

Entry point for agents working in this repository (a fork of
`facebookincubator/muse-gadget-sdk`). One stage, one owner, one gate:
`PIPELINE.md` defines the stages, the artifact each one writes and its gate.
Resume state lives in `memory-bank/activeContext.md`; history lives in
`memory-bank/SESSION.md`.

## What this is

Muse Gadgets: the firmware and SDKs that connect hardware to Muse Home Link.

| Area | What it holds | Read first |
|---|---|---|
| `esp32/` | ESP-IDF firmware for ESP32/C3/C5/C6/S3/P4 boards: Link transport, Muse avatar/voice/settings UI, board profiles under `components/muse/boards/` | `esp32/AGENTS.md`, then `esp32/devices/AGENTS.md` for a board |
| `linux/` | Python device SDK (Voice PE, wake word, LAN gadgets) | `linux/AGENTS.md` |
| `zephyr/` | Push-to-talk BLE firmware for the XIAO nRF54L15 | `zephyr/AGENTS.md` |
| `xplat/` | Portable codecs and media (LC3, SBC, VP8, tinyh264) shared by the firmware and simulators | `xplat/PORTING-PERF.md` |
| `portable/` | Host-testable C modules (sessions, link setup, RNG) | `portable/` sources and `esp32/tests/` |
| `protocols/` | Wire contracts: device, UI, video, mirror, avatar, commands (`mgcommands.h`) | `protocols/README.md` |
| `web-flasher/` | Browser flasher and its device-side JS helpers | `web-flasher/README.md` |
| `android/`, `ios/` | Muse Gadgets test apps (camera streaming) | each `musegadgetstest/` |
| `avatar_pixel/` | Avatar art compiler | `avatar_pixel/README.md` |
| `skills/` | Per-gadget skills (Home Link skills, not agent instructions) | `skills/README.md` |

Subdirectory `AGENTS.md` files are authoritative for their directory; read the
nearest one before editing. `esp32/devices/AGENTS.md` is the recipe for adding
a board, which is where most work here lands.

## Checks

Run the check that covers the change, not the whole tree. None needs hardware.

| Change | Command |
|---|---|
| ESP32 host tests (C/C++ compiled against fakes) | `cd esp32 && python3 -m unittest discover -s tests -p 'test_*.py'` |
| One ESP32 board's firmware | `cd esp32 && tools/muse/board.sh build <alias>` (ESP-IDF v6.0.3 on `PATH`) |
| Board-Link simulator | `cmake -S esp32/simulator -B build/simulator -G Ninja -DCMAKE_BUILD_TYPE=Debug && cmake --build build/simulator && ctest --test-dir build/simulator --output-on-failure` |
| Web flasher | `node --test web-flasher/tests/*.test.mjs` |
| Linux SDK | `cd linux && python -m pytest -q` |
| Test apps' protocol code | `android/musegadgetstest/tests/run.sh`, `ios/musegadgetstest/tests/run.sh` |

`esp32/AGENTS.md` "Tests" and "Before you hand back work" hold the details
(sanitizers, optional inputs, `tools/verify_commit.sh`). CI runs from
`.github/workflows/`.

## Conventions

- Apache-2.0 header on new source files, as in the file you copy.
- A board profile is named `<vendor>-<model>[-<chip/size>]` and that name is
  reused verbatim in the overlay, Kconfig id, helper alias and docs
  (`esp32/devices/AGENTS.md` step 3).
- Pins come from a vendor schematic, vendor firmware or a measured unit,
  cited in the file. Never guess.
- Never commit an SDK token (`mgst_…`) or print one; build output carries it.
- Upstream work: propose on the issue tracker before a PR that adds hardware
  support, and keep fork-only experiments out of upstream patches.

## Closure

Report one state: Completed, Partially completed, Blocked, Needs user
decision, Insufficient evidence. `Completed` requires the checks above run
after the last edit, with their output recorded in `memory-bank/SESSION.md`.
