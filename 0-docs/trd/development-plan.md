# Development plan — ES3C28P market monitor

**Current state:** M1 diagnostic firmware implemented and built. PC tests passed. Follow the [M1 hardware test procedure](m1-test.md) to complete physical validation.

**First demo:** Power on the board, see the memory status and a color pattern, tap five targets, then record and play back a short phrase. This verifies the hardware used by every later feature without requiring an internet connection.

Use the [TRD](README.md) for technical requirements, the [PRD](../prd/README.md) for acceptance tests and the [LCD prototype](../lcd-design/index.html) for navigation. Build the application in the workspace root. Keep the [sample projects](../../1-sampel_project/README.md) as references.

## 1. First sprint — M1 hardware diagnostics

Allow **2–3 engineer-days** with the board, a USB-C data cable and a compatible speaker available. The [entry point](../../main/main.c) selects diagnostics using Kconfig. The [build defaults](../../sdkconfig.defaults) select ESP32-S3, 16 MB flash, octal PSRAM and USB Serial/JTAG. A compiled image alone cannot confirm the fitted hardware.

### Day 1 — Get pixels on the display

- [ ] **M1.1 · Establish the baseline.** Build from the root with Ctrl+Shift+B or the commands below. Record the SDK version, firmware revision and build result. Identify the board revision and USB port. Before replacing the factory demo, preserve a recoverable backup if needed. Keep flash dumps outside Git.
- [x] **M1.2 · Start the board component.** Added [board services](../../components/service/board/include/board.h) and a shared pin map based on the [hardware reference](../readme.md). Dependencies are explicit for the minimal build. The amplifier is configured to start muted.
- [x] **M1.3 · Boot diagnostics.** Report detected flash, initialized PSRAM, available internal RAM, reset reason and initialization failures over USB. If a peripheral fails, keep the diagnostic log accessible and report which step failed.
- [ ] **M1.4 · Display.** Initialize the ILI9341V in 240 × 320 portrait. Respect the shared board reset. Draw an edge border, labeled corners and red, green, blue, white and black patches. Enable the backlight after the first frame.

**Day 1 evidence:** A boot log and a photo showing the whole border, correct orientation and recognizable colors. Investigate memory mismatches before adding voice models.

### Day 2 — Touch and microphone

- [x] **M1.5 · Shared bus.** Initialize one I²C bus for touch and codec. Verify the FT6336G at `0x38` and identify the codec independently. Record discovery results. Neither driver should recreate the bus.
- [ ] **M1.6 · Touch mapping.** Show targets at (22,22), (217,22), (120,160), (22,297) and (217,297). Use 44 × 44 pixel hit areas. Display the raw and mapped coordinates. Test each target three times. Verify that one swipe does not also activate a button.
- [ ] **M1.7 · Audio input.** Configure the ES8311 and I²S. Display a microphone level meter. Capture a two-second sample only after a deliberate tap. A proposed 16 kHz, mono, 16-bit buffer costs 64,000 bytes. Keep it in RAM and discard it after playback or cancellation.

**Day 2 evidence:** Record successful taps out of 15, edge errors, microphone response to quiet and speech, and available memory. Do not retain audio recordings.

### Day 3 — Playback and integration

- [ ] **M1.8 · Speaker.** Confirm the speaker connector and amplifier marking against the [schematic](../hw-doc/2.8inch_ESP32-S3_Display_Schematic.pdf). The vendor references disagree about the amplifier part. Verify the active-low enable on GPIO1. Start playback at low volume and mute on completion, cancellation or error.
- [ ] **M1.9 · Combined test.** Repeat capture and playback while tapping the screen for ten minutes. Track I²C errors, resets, audio interruptions, touch response and minimum available memory. Confirm that the last recording cannot be replayed after it is discarded.
- [ ] **M1.10 · Close M1.** Repeat from cold boot. Record the final build and test evidence in the table below. Preserve diagnostic mode for later regression tests. Keep normal boots from starting microphone capture.

**Exit condition:** Expected memory detected, correct full-screen colors and orientation, all five touch positions mapped, intelligible playback and ten minutes of combined operation without bus errors or resets. Mark missing physical tests as pending.

### Build from PowerShell

Run from the project root. These commands build locally and leave the device unchanged.

```powershell
. .\0-docs\system-requierment\activate.ps1
idf.py --version
idf.py build
idf.py size
```

### Implemented M1 layout

| Location | Responsibility |
|---|---|
| `main/main.c` | Select operating mode, initialize components and report startup status |
| `components/service/board/include/board.h` | Public board services and initialization results |
| `components/base/board_hw/include/board_pins.h` | Shared GPIO assignments and signal polarities |
| `components/service/board/board.c` | Startup, status and parameter synchronization |
| [Hardware transport](../../components/base/board_hw/README.md) | Shared I²C and ES8311/I²S ownership |
| [LCD](../../components/base/lcd/README.md), [touch](../../components/base/touch/README.md), [mic](../../components/base/mic/README.md), [speaker](../../components/base/speaker/README.md) | Individually reusable peripheral APIs |
| [Parameters](../../components/service/param/README.md) | Typed controls, callbacks and NVS persistence |
| [front-user](../../components/logic/front-user/README.md) | LCD drawing, gestures and UI events |
| [core-fsm](../../components/logic/core-fsm/README.md) | Diagnostics state, event handling and live data publication |
| [diagnostics](../../components/service/diagnostics/README.md) | Hardware measurements, recording, playback and tone test |
| `main/Kconfig.projbuild` | Build-time switch for diagnostic mode |

Inspect the [sample board package](../../1-sampel_project/esp32_s3_es3c28p/README.md) for initialization order and component candidates. Verify dependency resolution on ESP-IDF 6.1.1 and record tested versions before adopting them. Keep the first display test independent of LVGL so that a panel fault can be isolated from a UI fault.

### M1 evidence register

| Check | Record | Status |
|---|---|---|
| Baseline and diagnostic builds | ESP-IDF 6.1.1, initial M1 application 253,024 bytes. See [test procedure](m1-test.md). | Build and host tests passed |
| Board and memory | First COM4 log confirmed ESP32-S3 chip revision v0.2, 16 MiB flash and 8 MiB PSRAM. PCB revision unconfirmed. | Memory verified |
| Display and touch | First COM4 log reached 15/15 taps with zero touch errors. Visual rotation and colors still need inspection. | Touch count verified |
| Audio | Both test tones detected after refactoring. See [audio tests](m1-test.md). | Voice intelligibility check pending |
| Combined operation | Duration, errors, resets, minimum free memory | Pending |

## 2. Remaining delivery sequence

| Stage | Work in order | Demonstration and decision |
|---|---|---|
| M2 · 3–5 days | Evaluate timestamped BTC/USD and spot XAU/USD feeds on the target network. Define a normalized quote and save redacted fixtures. Prototype local command recognition and spoken numbers with Wi-Fi active. | Demonstrate fresh quotes and offline speech from test values. Record feed cost and limits, recognition results, latency and resource usage. Re-estimate if a backend or custom speech model is needed. |
| M3 · 3–5 days | Implement touch-based setup, Wi-Fi recovery, UTC synchronization, validated HTTPS requests, quote freshness and independent market status. | Disconnect and reconnect Wi-Fi. Show stale data accurately. Keep BTC active while gold is closed. |
| M4 · 3–4 days | Implement portable history, exact threshold comparisons, per-asset latches and a simulated clock. Replay one hour of prices without waiting an hour. | Pass AT-02 through AT-04. At a 100.00 baseline, 103.00 stays quiet and 103.01 triggers once. |
| M5 · 4–6 days | Port the touchscreen design to LVGL. Connect quotes, saved settings, sound previews, active alerts, silence and acknowledgement. | Demonstrate a standalone monitor. Pass the non-voice parts of AT-01 through AT-08, including settings after reboot. |
| M6 · 5–8 days | Add hands-free opt-in, persistent mute, tap-to-listen, local replies and alarm priority. | Pass AT-06, AT-09 and AT-10 with the microphone and speaker on the board. |
| M7 · 3–5 days | Rebuild from a clean checkout, repeat all acceptance tests and run the 24-hour endurance test. | Archive the firmware, dependency versions, recovery procedure and AT-01 through AT-11 results. |

**Scheduling:** M3 and M4 can proceed independently once M2 defines the quote format. If the board or speaker is unavailable, work on the simulated quote fixtures and host tests while hardware checks remain pending. A provider outage should not block alarm development.

**Planning totals for one developer:** 15–23 engineer-days through the standalone monitor, 20–31 through voice integration and 23–36 through release validation. These estimates assume an existing board and suitable speech and data providers. Review them after M2.

## 3. Decisions by milestone

| When | Decision | Working assumption |
|---|---|---|
| Before first flash | Factory image recovery and board identification | Preserve the shipped demo before overwriting it |
| Before M2 feed selection | Gold instrument, currency and acceptable service cost | Spot gold per troy ounce and BTC in USD. No paid service selected |
| Before M2 speech selection | Command language and interaction | English, local recognition, direct “BTC”, “gold” and “time” |
| Before M3 setup | Time zone and configuration surface | Editable Asia/Tehran default and on-device touchscreen |
| Before M5 scope freeze | Extra assets | Deliver BTC and gold first. Defer silver unless confirmed |
