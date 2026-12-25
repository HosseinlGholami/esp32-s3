# Technical requirements — ES3C28P voice-enabled market monitor

Draft 0.1 · 25 December 2026 · Based on the [product requirements](../prd/README.md)

Start with the [development plan and M1 checklist](development-plan.md).

Use [UI Designer](../../2-tools/UI-designer/README.md) to prototype touch screens and generate the layout for the [UI service](../../components/service/ui/README.md). The front end forwards navigation requests to the [core FSM](../../components/logic/core-fsm/README.md#page-transitions), which owns the active page.

## 1. Delivery plan

Plan for **seven milestones**. M5 delivers a useful desktop monitor with live prices, saved settings and audible alarms. M6 adds hands-free queries. M7 qualifies the complete release on the physical board.

The [firmware entry point](../../main/main.c) now starts [M1 diagnostics](m1-test.md) by default. Its [build defaults](../../sdkconfig.defaults) select ESP32-S3, 16 MB flash, octal PSRAM and the USB Serial/JTAG console. The diagnostic build and PC tests pass. Physical M1 validation and M2–M7 remain open.

| Milestone | What you can demonstrate at the end | Depends on | Engineer-days |
|---|---|---|---:|
| M1 · Board bring-up | Touch the screen, record a short microphone sample in RAM and hear it through the speaker | Board, data cable, speaker | 2–3 |
| M2 · Feasibility | Show real BTC and gold quotes and demonstrate local recognition and number playback on the board | M1, candidate feed access | 3–5 |
| M3 · Connectivity and live data | Set up Wi-Fi by touch, synchronize time and see fresh prices with their ages | M2 feed decision | 3–5 |
| M4 · Price history and alerts | Replay an hour of test prices in seconds and prove when alarms fire and rearm | Agreed quote format from M2 | 3–4 |
| M5 · Standalone monitor | Change and save a threshold, preview a siren and acknowledge a real or simulated event | M1, M3, M4 | 4–6 |
| M6 · Voice interface | Say “BTC”, “gold” or “time” and hear the correct reply while monitoring continues | M2 voice decision, M5 | 5–8 |
| M7 · Release validation | Reproduce the build and pass the full acceptance suite and 24-hour endurance test | M6 | 3–5 |

**Planning estimate for one experienced embedded developer** — 15–23 working days through M5, 23–36 days overall, roughly 5–8 working weeks. These are estimates for the existing board and a USB-powered prototype. They assume access to a suitable data feed, compatible speech models and a speaker. Re-estimate after M2 if a backend, model training, custom PCB or enclosure is needed. Provider approval and hardware delivery time are excluded.

M3 and M4 can proceed independently once the quote format is fixed. Keep a simulated feed available throughout development so market closures, API limits and the one-hour wait never block testing.

## 2. Milestone completion criteria

### M1 — Board bring-up

- Preserve the factory firmware before first flash if it must be recoverable. Record the board revision and verify the speaker connection against the [hardware reference](../readme.md).
- Create a board component for display, backlight, touch, ES8311 codec, amplifier and microphone. Initialize the shared I²C bus once. Keep pin definitions in this component.
- Build a diagnostic screen with color bars, touch coordinates, microphone level, playback test and memory statistics. Discard recorded audio after testing.

**Pass when** a cold boot reports the expected flash and PSRAM, the five touch targets at the corners and center align with the display, and microphone playback is intelligible. Repeat playback and touch together for ten minutes without a bus error or reset. Save the pin map, boot log and measurements.

### M2 — Resolve the two main technical risks

**Market data.** From the intended network, request BTC/USD and spot XAU/USD in dollars per troy ounce. Capture redacted examples of success, missing fields and rate limiting. Verify source time, actual delay, market status, permitted display use and cost. At one request per minute a batched feed needs 1,440 daily requests before retries. Separate continuously polled endpoints need up to 2,880.

**Voice.** Evaluate local command recognition with ESP-SR as a candidate. Verify the selected model, language, redistribution rights and build compatibility with ESP-IDF 6.1.1. Prototype replies from locally stored, licensed speech fragments for numbers, currency, units and time. Test “B T C”, “Bitcoin”, “gold” and “time” with Wi-Fi and the display active.

**Pass when** both feeds provide timestamps usable within the 180-second freshness limit during trading, and a board demonstration recognizes each required phrase and speaks a variable price and time offline using test values. Record recognition attempts, response latency, model size, peak RAM and flash use. Review whether either approach needs redesign before committing to the full implementation.

**Decision if blocked.** A delayed feed cannot satisfy the live-price requirement. Select another provider or revise the requirement explicitly. If a provider requires a shared secret, estimate a backend before proceeding. If direct speech fails, retain tap-to-listen for development and review a wake phrase with the product owner. Hands-free acceptance remains open.

### M3 — Connectivity and live quotes

- Implement touchscreen Wi-Fi setup, masked password entry, retry, forget-network and time-zone selection. Synchronize UTC and provide a local clock. Propose Asia/Tehran for the initial zone.
- Implement independent feed adapters, validation and status indicators. Schedule polling outside the UI task. Keep the last accepted price and source time visible during outages.
- Test boot without credentials, invalid credentials, network loss, invalid server certificate, malformed data, rate limiting, clock loss and reconnection.

**Pass when** a user can set up both assets without a PC. One feed can fail or close while the other updates. Stale data is clearly labeled, reconnection is automatic, and previously synchronized time remains usable while valid. Save a redacted reconnect log.

### M4 — Deterministic alert engine

- Implement the calculation in a portable module that accepts timestamped data, settings and a controllable clock. It must run in a host test without Wi-Fi, display hardware or real-time waits.
- Implement per-asset history, threshold comparisons, latching, rearming, session boundaries and independent event IDs. Replay the fixtures in section 4.

**Pass when** automated tests cover AT-02 through AT-04, both sides of each timing boundary, missing history, falling prices, duplicate data and independent assets. Save expected and actual event sequences.

### M5 — Standalone touchscreen monitor

- Build dashboard, asset detail, alert list and settings screens for 240 × 320 portrait. Include the current price, unit, source age, signed hourly change and alarm state. Keep BTC and gold visible together.
- Support threshold, sound, volume, preview, Save, Cancel, Silence and Acknowledge. Preserve settings across reboot. Provide confirmed reset and a test for interrupted settings writes.
- Connect the live and simulated feeds to the same alert engine. Test concurrent events, silent alerts, market reopening and offline recovery.

**Pass when** AT-01 through AT-08 pass for the display, settings and alarms. Touch feedback takes at most 200 ms. A qualifying quote produces its banner and any enabled sound within two seconds of acceptance. Repeat AT-06 with spoken queries in M6.

### M6 — Local voice interface

- Add explicit hands-free opt-in, persistent microphone mute, tap-to-listen, speech volume and a visible listening state. Muting must stop microphone capture and discard buffered samples.
- Resolve each recognized command against a single dashboard snapshot. Speak whole dollars, nonzero cents, units and local time correctly. Explain missing, stale or closed data using the PRD responses.
- Pause recognition while playing audio. An audible alarm preempts speech. Discard interrupted speech and resume listening only if still enabled.

**Pass when** AT-06, AT-09 and AT-10 pass. Three speakers each say each primary command ten times at 0.5 m. Require at least 27 correct answers out of 30 **per command** and speech onset within two seconds for at least 95% of recognized trials. Verify mute after reboot, self-trigger prevention and offline time queries. Store counts and timings only.

### M7 — Release validation

- Build from a clean checkout with pinned dependencies. Record firmware revision, SDK version, component lockfile, partition map, build sizes and board revision.
- Repeat AT-01 through AT-11 on the target board. Use a controlled feed for price boundaries and a live feed for connectivity checks. Include 24 hours of operation, intermittent outages, invalid responses and eight hours of background conversation.
- Log reset reasons, minimum free internal RAM and PSRAM, task stack margins, dropped messages, alert latency and unintended voice responses. Redact network credentials and personal information.

**Pass when** all eleven PRD tests pass. Require zero crashes, manual restarts, invalid-price alarms or duplicate alerts, and at most one unintended response in eight hours. Archive the firmware, flashing instructions, recovery procedure, test results and known limitations.

## 3. Firmware architecture

Use the [existing ESP-IDF setup](../system-requierment/readme.md). Keep startup and component wiring in `main`. The following component names describe planned responsibilities.

| Component | Owns | Interface |
|---|---|---|
| `board` | SPI display, shared I²C, touch, I²S and amplifier | Device handles and diagnostics |
| `settings` | Versioned nonvolatile preferences, credentials and reset | Validated settings snapshot and change events |
| `connectivity` | Wi-Fi, UTC synchronization and retry timers | Connectivity state, clock validity and local time |
| `market` | Provider adapters, HTTPS, schedules and normalized quotes | Validated quote or feed status per asset |
| `monitor` | History, baseline, rule state and last 20 events in RAM | Read-only dashboard snapshots and alert events |
| `ui` | LVGL screens, gestures and visual alerts | User actions and rendering |
| `voice` | Local recognition, command mapping and reply formatting | Command events and speech requests |
| `audio` | Microphone capture, speaker playback, mute and priorities | Audio state, alarm control and completion events |

### Data flow and concurrency

    Wi-Fi + clock → HTTPS feeds → quote validator → monitor → dashboard
                                                      ↓
    Touch → saved rules → monitor                 alert events → audio
    Microphone → local recognition → snapshot lookup → spoken reply → audio

Use FreeRTOS queues between blocking operations and the UI. A single task owns LVGL. The monitor alone updates history and latch state. Audio owns playback and microphone access. Components are logical boundaries and can share tasks. Choose task stacks and priorities from measurements.

Use a bounded quote queue, a latest-value snapshot for rendering and a separate event queue for alarms. Never silently discard an alarm. On queue overflow, retain the active event in the monitor, flag the fault and resynchronize consumers. Network requests must have bounded timeouts. Avoid holding a bus lock during network calls or speech inference.

## 4. Quote and alarm specification

**Normalized quote** — asset ID, source ID, currency, unit, session ID, integer price, decimal scale, UTC source timestamp, monotonic receipt time and market status. Compare only observations from the same feed, instrument, unit, scale and continuous trading session. Midnight alone does not reset a continuously traded asset.

**Freshness.** Poll at startup and every 60 seconds during trading. Retry failures after 5, 15, 30 and then 60 seconds, respecting longer provider limits. Reject invalid prices, unexpected instruments, non-increasing source timestamps and quotes more than 30 seconds in the future. Use source time for age. Duplicate responses cannot renew freshness. Suppress alarms and current-price speech when offline, closed, unsynchronized or older than 180 seconds.

**History.** Retain at least 65 minutes per asset. Start with 96 entries at the nominal polling rate. Size for the maximum accepted rate or grow capacity if retries or backfill would evict required observations. At 32 bytes per entry, 96 entries for three assets cost 9,216 bytes before container overhead. Confirm the actual structure size. Keep history in RAM. Show warm-up after reboot or a new session until a qualifying baseline exists.

**Baseline.** For quote time `t`, choose the latest valid source timestamp in the inclusive interval `[t − 3690 s, t − 3600 s]`. Missing baseline means no evaluation. Never interpolate across gaps or calculate against a future sample.

**Threshold.** Store basis points from 10 to 5,000 in steps of 10. The default 300 means 3.00%. Convert decimal input without floating-point rounding. Use checked integer products with documented safe input bounds. Reject out-of-range values before multiplication.

    above = (current − baseline) × 10000 > baseline × threshold_bps

Only positive baselines are valid. Compare before rounding for display. If a rounded percentage hides a crossing, show more digits. A new enabled rule starts armed. Trigger once on the first qualifying result and latch it. Rearm after a valid result at or below threshold. Silence, acknowledgement, gaps and audio edits preserve the latch. A threshold change or re-enable starts a new evaluation on the next fresh quote.

| Fixture | Expected result |
|---|---|
| Baseline 100.00, current 103.00 then 103.01, threshold 300 | First stays quiet, second fires |
| Flat baseline 100, current 104 → 105 → 103 → 104 | Events on first and last observations only |
| Quote 10:37:00, candidates 09:35:29, 09:35:30, 09:37:01 | Only 09:35:30 qualifies |
| Quote age 180 s then 181 s | First eligible, second stale |
| BTC falls 6%, gold rises 4%, both configured at 3% | Only gold fires |

**Audio policy.** Audible alarms take priority over speech and previews. For simultaneous events retain all records and play the largest audible rise first. Serialize playback and skip acknowledged or silenced events. Limit each siren to 15 seconds and previews to two seconds. Silence stops audio immediately. Acknowledge also removes the active banner. Retain the last 20 records separately from active events.

## 5. Storage, privacy and resource checks

- Use versioned NVS settings with validated ranges and a recoverable previous configuration. Commit only on Save. Proposed defaults are Siren at 40%, speech at 50%, hands-free off and a 300-basis-point rise per enabled asset.
- Use certificate-validated HTTPS. Keep credentials out of the repository, fixtures and logs. Review credential protection and the recovery process before release. Never transmit or persist microphone recordings.
- Measure internal RAM, PSRAM, largest free block and task margins during simultaneous HTTPS, rendering and speech. Prefer partial display buffers. Two 240 × 40 RGB565 buffers need 38,400 bytes. Measure audio and model allocations separately.
- Confirm partition sizes after measuring the application, speech model and reply assets. The configured 16 MB flash capacity alone does not establish available application space. Keep the chosen partition table under version control.
- Scope the first release to BTC and gold. Keep silver optional. Confirm USD versus local pricing, language, time zone and phone-based configuration before expanding scope. A backend, mobile app and cloud speech are excluded from this estimate.

## 6. Requirements coverage

| PRD area | Milestones | Evidence |
|---|---|---|
| Board constraints and privacy | M1, M2, M6, M7 | Hardware checklist, memory measurements, AT-10 |
| DATA-01 through DATA-06 | M2, M3, M4, M5 | Feed samples, AT-01, AT-04, AT-06, AT-07 |
| AL-01 through AL-04 | M4, M5 | Replay tests, AT-02, AT-03, AT-04, AT-05, AT-08 |
| Voice and audio | M2, M6 | AT-06, AT-09, AT-10 |
| Release reliability | M7 | Full suite including AT-11 and endurance report |

**First engineering task:** prepare the M1 diagnostic build and confirm the speaker, microphone, LCD and touch hardware on the actual device. Keep the factory image recoverable before any destructive flash operation.
