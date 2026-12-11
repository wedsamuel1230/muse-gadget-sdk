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
| R4 | Backlight LEDC on GPIO8 | `test_pins_follow_the_wiring` (`LCD_BL 8`) + build | pass |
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

## Hardware bring-up, 2026-12-10 (Wed's DevKitC + 2.0" ST7789)

| Observation | Evidence |
|---|---|
| Audio wiring matches XiaoZhi `bread-compact-wifi/config.h` exactly: mic WS/SCK/DIN 4/5/6, speaker DIN/BCLK/LRCK 7/15/16 | `https://raw.githubusercontent.com/78/xiaozhi-esp32/main/main/boards/bread-compact-wifi/config.h` |
| Mic captures: `muse_audio: self-test @ 30 dB: mic L -15.4 dBFS (peak 32767, dc 1015), R -100.0 dBFS` | console log; left slot has signal, right is silent, peak clips |
| Muse firmware boots and draws: `muse: board: …`, `muse_ui: UI up: 320x240, 160 px Muse` | console log, no panel/spi error |
| Standalone probe (`/tmp/panel-check`, no LVGL) shows solid colours at **40 MHz, SPI mode 0** (red first), plus 26/10/4 MHz and 10 MHz mode 3 | Wed watched the labelled sweep; panel and wiring are good |
| Muse firmware showed a black panel before and after the one-shot 9 s test pattern | likely missed window; Muse now re-flashed to confirm |

Open: whether the Muse build's flush path lights the panel at 40 MHz, given the
probe does.

## Display bring-up diagnosis, 2026-12-10 (panel black under Muse, probe fine)

Every row cites the log line, code path or artifact that decided it.

| # | Hypothesis | Status | Deciding evidence |
|---|---|---|---|
| H1 | Panel or wiring broken | ruled out | probe `/tmp/panel-check` fills solid colours on the same pins at 40 MHz SPI mode 0 (Wed watched); same IDF v6.0.3 builtin `esp_lcd/src/esp_lcd_panel_st7789.c` in both builds (`build/esp-idf/esp_lcd/CMakeFiles/__idf_esp_lcd.dir/src/esp_lcd_panel_st7789.c.obj`) |
| H2 | Panel/IO creation fails under Muse | ruled out | boot log has no `spi bus`/`panel io`/`panel` error; `esp_lvgl:adapter: LVGL adapter initialized successfully`, `LVGL task started successfully` |
| H3 | esp_lvgl_adapter missing from the build (component-manager rules) | ruled out | `esp32s3_devkitc_st7789` is in the `esp_lvgl_adapter` rules list in `components/muse/idf_component.yml`; adapter log lines above |
| H4 | Another part of the app steals GPIO 3/8/9/10/11/12 | ruled out (static inspection) | grep over `main/ components/link/ components/muse`: the only other user is `wxm_boot_mgr.c` (GPIO 10), guarded by `#if CONFIG_MUSE_BOARD_WXM_WG1200` in `main/app.c:5524` — compiled out for this board |
| H5 | The 30 s pre-LVGL window proved "commands do not reach the panel" | ruled out (the test was blind) | `init()` leaves the backlight LEDC at duty 0 and nothing raises it until `muse_ui`'s `apply_brightness()` after `UI up` — so the window ran with the backlight off and could not have shown colour either way. Wed's "showed nothing" is not evidence about the flush path. Next flash sets `set_brightness(100)` first. |
| H6 | `trans_queue_depth` 32 (board) vs 10 (probe) breaks the pre-LVGL draws | open — bisect A | next flash draws the probe sweep at depth 10 AND the board window at depth 32, backlit, in one boot |
| H7 | App environment (Wi-Fi/BLE/PSRAM-XIP/PM init before `display_start`) kills the panel | open — bisect B | next flash runs the probe's exact io/panel/queue sequence inside the full firmware; visible colours acquit the environment |
| H8 | LVGL adapter flush path never fires (io callback/buffer mismatch) | open | `display_bridge_v9_flush_default` (esp_lvgl_adapter 0.6.4) swaps RGB565 then calls `esp_lcd_panel_draw_bitmap`; on success `lv_display_flush_ready` comes ONLY from the panel-io `on_color_trans_done` ISR (`display_bridge_v9_register_vsync` → `esp_lcd_panel_io_register_event_callbacks`). If that callback is not delivered, the first LVGL flush never completes. Next flash's post-`esp_lv_adapter_start()` magenta draw separates "panel path alive under the adapter" from "only LVGL's own flushes fail". |
| H9 | `link.main: boot:` line at t≈15 s means a crash/reset loop | ruled out | `components/muse_restart/README.md`: the boot line is repeated "now and again 15 s later" on purpose, for log captures that attach late |
| H10 | USB serial drop at t≈15 s (one boot) is a panel-related crash | unexplained, not blocking | `OSError: Device not configured` while reading `/dev/cu.usbmodem1101`; a later boot ran past 32 s to `UI up` with the same firmware. Candidate: USB-Serial/JTAG re-enumeration; no panic text was captured. Watch whether it repeats. |
| H11 | Adapter byte-swap or colour order produces black | unlikely, open | wrong swap gives wrong hues, not black; the probe's unswapped fills were visible. Decided by Wed's hues in the next flash. |
| H12 | Auto-sleep puts the panel to sleep (SLPIN) while Wed watches | real but later than the report | `muse_input: sleeping (auto-sleep)` at t=120 s (sleep 120 s setting) → `panel_sleep(true)`; the reported black-from-boot predates this. Original report's "backlight on" matches `update_sleep()` also dropping brightness to 0 only at asleep time. |

Adapter flush contract for `ESP_LV_ADAPTER_PANEL_IF_OTHER` v9 (0.6.4),
TEAR_AVOID_MODE_NONE, ROTATE_0 — from
`managed_components` cache copy of `espressif/esp_lvgl_adapter` 0.6.4:

- `esp_lv_adapter_register_display()` requires `panel_io` (else
  `panel_io handle required for interface OTHER`, `esp_lv_adapter.c`/bridge
  create), then registers `on_color_trans_done` on that io
  (`esp_lcd_panel_io_register_event_callbacks`, one warning line
  `register panel IO callbacks failed (%d)` if it fails).
- Each LVGL flush: stride compaction → `lv_draw_sw_rgb565_swap` →
  `esp_lcd_panel_draw_bitmap(panel, x1, y1, x2+1, y2+1, buf)`. On success
  nothing is signalled inline; the SPI ISR's `on_color_trans_done` →
  `display_bridge_v9_handle_vsync` → `display_manager_flush_ready(disp)` is
  the only completion signal. A flush that never completes freezes LVGL on
  its first frame.
- `esp_lv_adapter_start()` creates the LVGL worker task at
  `MUSE_UI_CORE`/`MUSE_UI_PRIORITY` (core = audio core, prio 5).
- The one check that proves the flush path fires: LVGL refreshes after
  `esp_lv_adapter_start()` with the io callbacks intact — instrumented in the
  bring-up flash as a direct `esp_lcd_panel_draw_bitmap` magenta after start
  (visible: panel path alive; LVGL then own path) plus per-stage
  `draw_bitmap` fail counts in the serial log.

### Flash 2 (2026-12-10 21:07, diagnostic build): serial evidence

Boot log (`/tmp/diag_boot.txt`), hard reset, 95 s capture:

| t | Line | Meaning |
|---|---|---|
| 664 | `D lcd_panel.io.spi: new spi lcd panel io …` + `D lcd_panel.st7789: new st7789 panel` | probe-replica io (queue 10) created inside full firmware |
| 847 | `W board: bring-up: red 40 MHz mode 0 drawn, 0 fails` | probe sequence draws, all 240 line calls ESP_OK |
| 9124 | `W bring-up: blue 10 MHz mode 0 drawn, 0 fails` | after `del st7789 panel` / `del lcd panel io` + recreate |
| 18525 | `W bring-up: yellow 1 MHz mode 0 drawn, 0 fails` | 1 MHz also "succeeds" |
| 26525-26708 | `new spi lcd panel io` + `board cfg colour 0 drawn, 0 fails` | the board's own queue-32 io, backlit window |
| 31770/36832 | `board cfg colour 1/2 drawn, 0 fails` | queue depth 32 acquitted at call level |
| 41832/41835 | `LVGL adapter initialized successfully` / `LVGL task started successfully` | adapter up |
| — | **no** `bring-up: magenta over LVGL #1`, **no** `UI up`, hb continues to t=200 s | the post-`esp_lv_adapter_start()` direct draw from the boot task parked forever |

New facts from this flash:

- **H5 confirmed and cost one flash**: the previous "30 s window showed nothing"
  was unobservant — the backlight LEDC duty is 0 until the UI applies
  brightness. This flash called `set_brightness(100)` first, so the window was
  visible. (What Wed saw is pending; the panel state is frozen on the board.)
- **H13 ruled in (new)**: `esp_lcd_panel_io_spi.c` (IDF v6.0.3) has NO per-io
  mutex: `num_trans_inflight` is an unlocked counter and `tx_param`/`tx_color`
  share one unguarded `trans_pool`. Two tasks using one panel io corrupt the
  pool and park forever (`spi_device_get_trans_result`/`queue_trans` with
  `portMAX_DELAY`). The adapter's implied contract — only the LVGL worker
  touches the panel io after `esp_lv_adapter_start()` — is real, and my
  magenta-over-LVGL block violated it (that hang is a diagnostic artifact,
  marked for removal, not the board bug).
- **H6 (queue depth) and H7 (env) at call level**: 0 fails at both queue
  depths and at 40/10/1 MHz inside the full firmware — the SPI/DMA/driver
  layer is healthy under Wi-Fi+BLE+PSRAM. Whether pixels VISIBLY land is
  exactly what Wed's frozen-screen reading decides.

### Flash 3 (2026-12-10 21:43, unique hues) and Flash 4 (22:4x, no-scan window)

Wed's readings + serial, consolidated:

| # | Hypothesis | Status | Deciding evidence |
|---|---|---|---|
| H14 | The 30 s window of flash 1 was valid evidence that pre-LVGL draws do not reach the panel | ruled out (window was dark) | LEDC duty is 0 until the UI applies brightness; the window of the earlier build could not show colour either way |
| H15 | Slot map is ambiguous between probe-replica and board io | resolved by Wed's first-appearance timing | cyan first appeared ~25-30 s = board slot 0 (26.7-31.8 s); all three probe-replica slots (0.8-26.5 s) were black on that boot |
| H16 | Frequency (40 MHz too fast) is the cause | ruled out | the 1 MHz probe-replica slot was black too (Wed's reading, radios-on boot) |
| H17 | The colour window is radio-gated (visible == radio quiet) | NOT supported at the log level | BLE adv runs 0.74 s→end constantly through visible and black stretches; the only radio event (Wi-Fi scan) ended at 4.4 s, long before either boot's visible window opened (18.5 / 26.7 s). Windows look random, p≈1/3 |
| H18 | Panel config commands (INVON/SLPOUT/DISPON) land only sometimes | ruled IN | flash-3 boot: two visible slots showed the CODED hues (0xFFE0 "green", 0xF81F "purple"); the earlier radios-on boot showed the same slots' COMPLEMENTS (0xF800→cyan, 0x07E0→magenta). Same slot schedule, inversion state differs per boot ⇒ the INVON command itself is flaky |
| H19 | The LVGL flush path never fires / worker parked | ruled out | flush logger: 12 full-screen strips at 41.8 s + hundreds of avatar-area flushes (ret 0) for 80+ s after `UI up`; content is real (varied pixel values), 0000-code background |
| H20 | Wi-Fi scan TX bursts destabilise the shared breadboard rail | strengthened, not yet confirmed on glass | every scan boot: USB console re-enumerated within 6-15 s (chips reset, `rst:0x15 USB_UART_CHIP_RESET` on my re-open); the one no-scan boot: USB console solid for 110 s. Same board, same firmware except the scan never ran |
| H21 | A true radios-off test ran in flash 4 | no — half-executed | `esp_wifi_stop` rc 12289, `esp_bt_controller_disable` rc 259 (NimBLE owns the controller; adv stayed on). The boot's real difference: no Wi-Fi scan ran |

LVGL content (wire pixel dump, adapter swap applied): first frame uniform 0xa310
(near-black); UI = 0000-code background with a colourful avatar face in
x≈90-228, y≈60-180, animating continuously. With INVON landed that is a white
ground + face (normal Muse look); without INVON it is a black ground + muted
face — which matches the original "panel stays black" report even when the
flush pipeline is fully alive.

Pending: Wed's reading of the no-scan boot (flash 4) — (a) six slots visible?
(b) a face at 45-60 s? (c) complements or coded hues?

### Session state at hand-off (2026-12-10 ~23:00)

- Worktree: `board_esp32s3_devkitc_st7789.c` and its overlay carry clearly
  marked `/* BRING-UP-ONLY */` blocks: the backlit unique-hue window (probe
  replica sweep at queue 10, board io at queue 32), the radio stop/start
  attempt, the LVGL flush logger with wire pixel dumps, and
  `CONFIG_LCD_ENABLE_DEBUG_LOG=y` in the overlay. `python3 -m unittest
  tests.test_esp32s3_devkitc_st7789` passes with them in place.
- On the board: that exact build. One clean Wed reading of a fresh boot
  (RST) decides the branch: six slots visible + a face at 45-60 s ⇒ the
  scan's RF/rail bursts are the cause of both the flaky panel commands and
  the USB console deaths; still flaky with no scan ⇒ the remaining axis is
  the Muse-only system state (PSRAM-XIP/cache, dual-core), to bisect by
  config next.
- Serial capture etiquette learned the hard way: opening
  /dev/cu.usbmodem1101 resets the chip (rst:0x15 USB_UART_CHIP_RESET) and
  destroys an in-progress human observation of the glass. Read in one
  continuous session only, and never while Wed is watching a boot.

## Reading 8 (unique-hue build, radios partly stopped, camera attached)

- Wed: "no six colour, still only 2", and the hues match the **designed
  (complement) list** -> INVON landed this boot; still only 2 of 6 slots
  visible, so the flakiness survived the half-effective radio stop
  (`esp_wifi_stop` rc 12289 INVALID_STATE, `esp_bt_controller_disable` rc 259
  INVALID_STATE: NimBLE kept BLE advertising on).
- New fact: a **camera is attached to the board**. A DVP camera module wires
  many of the same header pins this profile uses for the panel (DVP data
  clocks on 3/4/5/6/7/8/9/10/11/12/15/16/17/18) and loads the same 3V3 rail.
  That is now the leading candidate for 'commands land sometimes'.
- Next test costs no flash: unplug the camera, reset, read the six slots.

## Reading 8 correction and close-out (Wed, 2026-12-10 evening)

- **No camera was connected.** The camera/pin-overlap hypothesis is void; the
  earlier note about a DVP module is withdrawn.
- So the flakiness is not caused by a second peripheral on the header. What
  remains is the wiring/rail environment itself: long dupont jumpers, a shared
  3V3 rail, and radio TX bursts. The only serial-visible correlation is the
  USB-Serial/JTAG console dying within 6-15 s on every boot whose Wi-Fi scan
  ran, and surviving 110 s on the one boot with no scan.
- Ruled out by evidence, not by argument: SPI clock (1 MHz failed like
  40 MHz), io instance/queue depth (the board's own io at 32 failed slots
  too), LVGL (flush logger shows real avatar pixels, ret 0), panel and driver
  (standalone probe fills colours at 40 MHz mode 0).
- Conclusion for this profile: the source is build-verified and the UI is
  proven to render; the panel's command stream is not reliable **in this
  bring-up wiring**, so the display cannot be signed off. Next attempt should
  use short/ribbon wiring with a proper ground return, a decoupled panel
  supply, and the panel on GPIOs that do not sit next to the radio/flash
  traces if the breadboard is kept.

## Hardware run resolved (2026-12-11, Wed's unit)

- After replacing the dupont jumpers and dropping SPI to **20 MHz**, the panel
  renders the Muse UI cleanly in 320x240 landscape: setup screen with the BLE
  name (`MuseGadget-6F1280`) and the avatar, correct colours, no tearing,
  photographed by Wed. 40 MHz on the same wiring streaked the picture.
- So the earlier intermittent command loss was the 40 MHz/long-jumper combo,
  not the driver, the pins or LVGL.
- Still open on this unit: pairing/Wi-Fi setup end to end, mic level (self-test
  peaked at 32767), right channel silent (`mic_slot 0` matches the left slot),
  amplifier output, avatar animation smoothness.

## Mic gain trim (2026-12-11)

| Setting | Self-test reading |
|---|---|
| `MIC_GAIN_OFFSET_DB 0` (30 dB effective) | `mic L ... peak 32767, dc 1015` — full scale |
| `MIC_GAIN_OFFSET_DB -12` (a sign slip: 42 dB effective) | `peak 30340, dc 273` — still clipped |
| `MIC_GAIN_OFFSET_DB 12` (18 dB effective) | `mic L -40.3 dBFS (peak 1215, dc 15)` — no clipping |

`set_mic_gain` applies `db - MIC_GAIN_OFFSET_DB`, so the offset is subtracted;
the working value is **12** (18 dB at the default 30 dB setting). Right channel
stays silent with `mic_slot 0`, as expected.

## Speaker: hardware proved, Muse path still silent (2026-12-11, late)

- A standalone I2S tone probe (/tmp/spk-check: 1 kHz, 16 kHz stereo, I2S0 on
  BCLK 15 / LRC 16 / DIN 7, no Muse, no Wi-Fi) was flashed and **Wed heard it**
  (asked to stop the sound). So the MAX98357A, its power and the three I2S
  lines are good.
- Under Muse the same turn produced captions and the speaking avatar but no
  sound, so the fault is in the playback path or its mute gate, not the amp:
  `muse_audio.c:682` mutes on `mirror_only || !muse_settings_speaker_on() ||
  muse_motion_quiet()`. Next checks, in order: the speaker setting and volume
  (`muse_settings.c` defaults: speaker_on true, volume 70), whether the reply's
  audio actually reaches `esp_codec_dev_write` (log a byte count), and whether
  the codec's `set_volume` reaches 0.
- CJK captions: `CONFIG_MUSE_CJK_FONT=y` added to the overlay (Unifont, ~1.2 MB
  flash) and flashed; a Chinese reply has not been looked at since.
- The board was left running the Muse firmware, silent, for the night.

## Speaker: resolved (2026-12-11)

- A 1 kHz tone injected through `muse_audio_write` (the reply's own entry point:
  mute gate, speech chain, esp_codec_dev, dummy codec, I2S0) was **audible**.
  So the amp, the I2S lines, the gate and the codec path are all good.
- Wed then reported that Muse's replies play on **neither** the phone **nor**
  the board: the conversation's replies are text-only, which is why the ptt
  chirp and the injected tone sound while no voice is heard.
- One self-inflicted detour, worth recording: a diagnostic `esp_codec_dev_open`
  placed before Muse's own open left the codec unopened for Muse, so reply
  PCM was paced into the void with captions still drawn. Any board-side audio
  probe must run **after** `muse_audio` opens the codecs (`muse_audio_write`
  from a delayed task is safe; a bare `esp_codec_dev_open` in `audio_init`
  is not).
- CJK captions: `CONFIG_MUSE_CJK_FONT=y` is now in both the overlay and the
  build's sdkconfig; the option had been ignored because a persisted
  `sdkconfig` never picks up a new overlay line on its own.
