# Discovery — ESP32-S3-DevKitC-1 + ST7789 2.0" board profile

Source: fork issue
[wedsamuel1230/muse-gadget-sdk#1](https://github.com/wedsamuel1230/muse-gadget-sdk/issues/1)
(mirror of upstream proposal facebookincubator/muse-gadget-sdk#683).

## Hardware (from the issue)

| Part | Detail |
|---|---|
| MCU | ESP32-S3-DevKitC-1, WROOM-1 **N16R8** — 16 MB flash, 8 MB **octal** PSRAM |
| Display | 2.0" ST7789, 240×320 native, SPI, no touch |
| Mic | INMP441, I2S MEMS, register-less |
| Amp | MAX98357A class-D, 8 Ω 3 W |
| Button | BOOT on GPIO0, the only user control |
| USB | the chip's own USB-Serial/JTAG (`303a:1001`, `usbmodem`) |

Proposed pin map (issue): LCD SCLK 12, MOSI 11, CS 10, DC 9, RST 8, BL 21;
**As wired** (Wed, 2026-12-10, after the first build): LCD CS 3, DC 9, RST 10,
BL 8. SCLK 12 and MOSI 11 unchanged.
mic WS 4 / SCK 5 / SD 6; amp BCLK 15 / LRC 16 / DIN 7; BOOT 0. GPIO 33-37
(octal PSRAM), 19/20 (native USB), 26-32 (flash) stay clear.

## References read in this repository

| Question | Evidence |
|---|---|
| Shape of a register-less mic + amp board | `esp32/components/muse/boards/board_waveshare_s3_lcd19.c` — INMP441 on I2S1 with 32-bit slots and DC tracking (`mic_read`), MAX98357A on I2S0 built on `dummy_codec_new` with `pa_pin = -1` |
| 320×240 ST7789 landscape | `esp32/components/muse/boards/board_atk_dnesp32s3_box.c:194-215` — `esp_lcd_new_panel_st7789`, `invert_color(true)`, `swap_xy(true)`, `mirror(true,false)`, `hor_res 320 / ver_res 240`, `ESP_LV_ADAPTER_ROTATE_0` |
| Draw-buffer budget at 320 px | `board_atk_dnesp32s3_box2.c:28-31` — 8 lines, internal RAM, because 32 lines starved internal RAM |
| Panel driver availability | ESP-IDF v6.0.3 ships `esp_lcd_panel_st7789.h`; used by 9 existing boards |
| Board wiring points | `esp32/devices/AGENTS.md` step 6 (Kconfig, CMake, idf_component.yml, board file, overlay, helper) |
| Managed-component rule | `esp32/components/muse/idf_component.yml:72` lists every LVGL board id for `espressif/esp_lvgl_adapter` |
| Overlay layout | `esp32/devices/sdkconfig.muse-waveshare-s3-lcd19` (16 MB, octal PSRAM, USB-Serial/JTAG, `CONFIG_CODEC_DUMMY_SUPPORT`) |
| Helper/port/avatar wiring | `esp32/tools/muse/board.sh` case list, `esp32/tools/muse/ports.py` `USB`/`COMMANDS`, `esp32/tools/muse/avatar.py` `BOARDS`/`CHAT_BOARDS` |
| One-button precedent (no menu button) | `board_m5stack_atoms3.c` — `.talk_button` only, no `.aux_button` |

## Decisions

- **Orientation: 320×240 landscape** (Wed, 2026-12-10). The panel is turned
  with `swap_xy` + `mirror(true,false)`, so LVGL draws 320×240 and
  `ESP_LV_ADAPTER_ROTATE_0` stays the rotation, exactly as the ATK boxes do.
  Portrait was the alternative and is rejected.
- **Board name:** `esp32s3-devkitc-st7789`; Kconfig `MUSE_BOARD_ESP32S3_DEVKITC_ST7789`,
  id `esp32s3_devkitc_st7789`, overlay
  `devices/sdkconfig.muse-esp32s3-devkitc-st7789`, helper alias
  `devkitc-st7789`.
- **Draw buffers:** 8 lines at 320 px (5 KB each), two of them, internal RAM.
- **SPI clock:** start at 40 MHz, the rate these modules usually tolerate; a
  fallback to 26 MHz is documented in the board file, not a Kconfig option.
- **Colour inversion:** `esp_lcd_panel_invert_color(panel, true)`, as every
  other ST7789 backend in the tree.
- **No second button:** BOOT is talk/setup only; Settings stay on BLE. Adding
  a menu key would invent hardware the kit does not have.

## Open questions

| Question | Owner | Handling |
|---|---|---|
| Does a retail 2.0" ST7789 module need the 240×320 offset gap (0,80)? | Wed, on hardware | Board code sets gap (0,0); a panel that shows a rolled image needs `set_gap(0,80)` — recorded in the board comment |
| 40 MHz stable on the module's flex cable? | Wed, on hardware | Fallback constant documented |
| Boot log, render capture, pairing on the real kit | Wed, on hardware | Out of scope for this session; no board attached here |

## Parked

- Upstream PR: waits for the hardware run (see master plan).
