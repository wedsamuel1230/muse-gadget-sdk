# Master Plan

## Milestones

1. [x] **Pipeline baseline** — `AGENTS.md`, `PIPELINE.md`, `memory-bank/`
   canonical files (2026-12-10).
2. [x] **Board profile: ESP32-S3-DevKitC-1 + ST7789 2.0"** — board source,
   Kconfig/CMake, overlay, helper wiring, CI, docs, test (fork issue #1).
3. [x] **Build proof** — `tools/muse/board.sh build devkitc-st7789` green
   under ESP-IDF v6.0.3; host suite failures are environment-only.
4. [ ] **Hardware run — blocked.** Builds, boots, audio and UI render; the
   panel's SPI command stream is unreliable in the breadboard wiring (2 of 6
   slots in the last boot, INVON inconsistent, no camera attached). Needs
   rewiring (short jumpers, common ground, decoupling) or another board to
   compare. Evidence in `plans/2026-12-10-esp32s3-devkitc-st7789/verification.md`.
5. [ ] **Upstream PR** — after the hardware run; not before.

## Upcoming Work

- [ ] SPIRAM/flash profile check against the N16R8 module (octal PSRAM needs
      `CONFIG_SPIRAM_MODE_OCT`).
- [ ] ST7789 panel tuning on real hardware: colour inversion, 40 MHz vs 26 MHz,
      draw-buffer height.
- [ ] Decide whether a second GPIO (e.g. a strap-free pin) becomes the menu
      button on the breadboard kit.

## Completed

- [x] Memory bank and pipeline documents initialized.

---
*Last Updated: 2026-12-10*
