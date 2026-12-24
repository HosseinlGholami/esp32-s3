# Product requirements — Voice-enabled market monitor

**Draft v0.1 · 25 December 2026 · ES3C28P · ESP-IDF v6.1.1**

## 1. Product and release goal

A desk display tracks Bitcoin, gold and selected commodities over Wi-Fi. A user can glance at the latest prices, hear a siren when an asset rises quickly, and ask for a price or the local time without touching the screen.

The first release succeeds when a user can set up the device without a computer, leave it running overnight, and tell which asset triggered an alarm, how far it moved and how recent the quote is.

**Requested behavior** includes internet monitoring, an alarm above 3% in one hour, configurable thresholds and sirens, and spoken answers to “BTC” and “time.” The currency, instruments beyond Bitcoin and gold, timing targets and interaction details below are proposed defaults for review.

### Example experience

At 09:00 the device records Bitcoin at $100,000. At 10:00 it receives $103,100. The display shows **BTC +3.10% in 1 hour** and plays the selected siren. The user taps **Silence**, then says “BTC.” The device answers “Bitcoin is one hundred three thousand one hundred US dollars.” Monitoring continues. These prices are fictional test data.

## 2. First release

| Priority | Deliverable |
|---|---|
| Required | Wi-Fi setup, time synchronization, BTC and gold dashboard, rolling one-hour change, visual and audible alerts, on-device settings, hands-free price and time queries, and clear handling of stale data. |
| Proposed addition | Silver as a third instrument, using the same display, alarm and voice controls. |
| Later | Downward alerts, other time windows, charts, additional currencies, a browser settings page, mobile notifications and more voice languages. |
| Outside scope | Trading, account balances, investment recommendations and price predictions. |

### Default watchlist

| Display | Price definition | Voice phrases | Initial state |
|---|---|---|---|
| BTC/USD | US dollars per bitcoin | “B T C”, “Bitcoin” | Enabled |
| XAU/USD | US dollars per troy ounce of spot gold | “Gold”, “gold price” | Enabled |
| XAG/USD | US dollars per troy ounce of spot silver | “Silver”, “silver price” | Optional, disabled |

The instrument catalog defines each symbol, unit, source, market schedule, spoken name and display precision. Adding a supported commodity should reuse the same dashboard and alert logic. Never silently substitute a futures contract, a stablecoin pair or a local retail price for the selected instrument.

## 3. Touchscreen experience

Use the [ES3C28P hardware](../readme.md) in portrait orientation at 240 × 320 pixels. Design for a finger and a short glance. Keep the two default assets visible together. Use text and symbols alongside color.

### First start

1. Select a 2.4 GHz Wi-Fi network and enter the password using the touchscreen. Offer password reveal, retry and change-network controls.
2. Synchronize the clock over the internet and confirm the local time zone. Propose **Asia/Tehran**, editable by the user. Store quote times in UTC.
3. Show the watchlist, default alert rule, microphone state and **Test sound** button. Explain that hands-free mode listens locally. Let the user enable or decline it.
4. Open the dashboard as soon as setup finishes. Show each valid price immediately, even while the first hour of history is being collected.

### Dashboard example

The following layout uses illustrative values. Each asset row opens its own details and alert controls.

    10:00    Wi-Fi OK     Mic on
    ----------------------------
    BTC / USD           ↑ 1 hour
    $103,100.00           +3.10%
    Updated 10:00       Alarm on
    ----------------------------
    GOLD / USD per troy oz
    $2,520.00             +0.80%
    Updated 09:59       Alarm on
    ----------------------------
       Alerts          Settings

Show **Collecting history**, **Stale**, **Market closed**, **Offline** or **No quote** where applicable. Show the last quote time and date across day boundaries. Never render missing data as a zero price or zero change. Asset details show the feed name, baseline price and time, latest price and time, and active rule.

### Settings

| Screen | User controls | Proposed default |
|---|---|---|
| Watchlist | Enable or hide supported assets. Hiding an asset disables its alerts after confirmation. | BTC and gold |
| Asset alert | Enable, set percentage from 0.1% to 50.0% in 0.1-point steps, select sound and preview it | Enabled, strictly above 3.0% in 60 minutes |
| Sound | Choose Siren, Beep or Silent per asset. Set master alarm volume and preview for two seconds. | Siren, 40% volume |
| Voice | Hands-free on/off, microphone mute, speech volume and test response | Hands-free opt-in, English, 50% volume |
| Network and clock | Change or forget Wi-Fi, set time zone and inspect last successful synchronization | 24-hour display |

**Save** applies valid settings and persists them across reboot. **Cancel** discards edits. Show validation errors next to the affected field. Display the resulting rule in plain language before saving, for example “Alert when Bitcoin rises more than 3.0% in 60 minutes.” Alarm silence and speech volume are independent. Screen previews never create alert records.

## 4. Internet data and reliability

| ID | Requirement |
|---|---|
| DATA-01 | Fetch quotes over HTTPS at startup and every 60 seconds while the instrument is trading. Prefer batched requests. Each quote needs a symbol, price, currency, unit and source timestamp. |
| DATA-02 | Accept only positive, finite prices for the configured instrument. Discard out-of-order quotes, duplicates and timestamps more than 30 seconds ahead of synchronized time. A repeated quote must not refresh its age. |
| DATA-03 | A quote older than 180 seconds is stale. Keep its value and timestamp visible with a warning. Suppress new alarms and current-price speech for stale, offline, closed or unsynchronized states. |
| DATA-04 | Track each feed independently. Gold can be closed while BTC continues updating. Use the provider's market status or a verified schedule. When status is unknown, show data age and never infer closure from a network failure. |
| DATA-05 | Retry a failed connection after 5, 15, 30 and then 60 seconds, respecting any longer provider retry interval. Keep touch, time and other working feeds available. Recover automatically without reboot. |
| DATA-06 | Keep at least 65 minutes of timestamped observations per instrument in RAM. Clear incompatible history after a source, unit or instrument change. On restart or market reopening, collect fresh history unless verified historical quotes are available. |

Before choosing a provider, verify BTC/USD and spot metal coverage, timestamps, actual publication delay, rate limits, display rights, cost and reachability on the intended network. Continuous one-minute polling needs **1,440 requests per day** for one batched feed, before retries. Evaluate a small backend if the provider requires a shared secret or device polling exceeds the quota. Never label delayed quotes as live.

## 5. Alarm behavior

**AL-01 — Calculation.** For each new, valid quote at source time *t*, select the newest valid observation at or before *t − 60 minutes*, at most 90 seconds earlier than that target. Use the same instrument, source, units and trading session. If none qualifies, show **Collecting history** and skip the alarm. Do not compare with the start of the clock hour.

    change_pct = 100 × (latest_price − baseline_price) / baseline_price
    trigger when change_pct > configured_threshold_pct

Compare using unrounded prices and decimal-safe arithmetic. Round for display only. If rounding obscures a crossing, show extra precision on the alert. A fall of any size does not trigger a rise alarm.

**AL-02 — Trigger and rearm.** The first qualifying result above the threshold triggers one event, including after warm-up. Keep that asset latched while it stays above the threshold. Rearm only after a valid result at or below it. Missing quotes, loss of Wi-Fi, silence and acknowledgement do not rearm the rule. A saved threshold change or newly enabled rule takes effect on the next fresh quote. Changing volume or sound alone must not create another event.

**AL-03 — Indication.** Within two seconds of accepting a triggering quote, show the asset, old and new prices, percentage, threshold and local event time. Play the chosen sound for up to 15 seconds unless muted. **Silence** stops playback immediately and leaves the event visible. **Acknowledge** stops playback and clears that event from the active list.

**AL-04 — Multiple events.** Keep separate records for simultaneous triggers. Play one sound at a time, prioritizing the largest percentage rise among simultaneous audible events. Show the number of active events. Keep the last 20 events in a local history for the current power session. Acknowledging an event must not disable later alerts.

## 6. Voice and speaker

After hands-free opt-in, recognize the following short commands directly, without requiring a button or wake phrase. Provide a tap-to-listen fallback when hands-free mode is off. Microphone mute disables both paths and remains visible on the dashboard.

| User says | Expected response |
|---|---|
| “BTC” or “Bitcoin” | Speak the latest displayed BTC price in US dollars. |
| “Gold” | Speak the latest gold price in US dollars per troy ounce. |
| “Silver” | Speak the price if enabled, otherwise say “Silver is off.” |
| “Time” | Speak local time, for example “It is ten fifteen A M.” |
| “BTC” with stale data | Say “Bitcoin price is unavailable. Last update at nine forty.” Omit the timestamp if no quote exists. |
| “Gold” during a confirmed closure | Say “Gold market is closed.” Identify any price read out as the last close only if the feed confirms it. |
| “Time” before synchronization | Say “Time is not synchronized.” |

Use the same rounded price snapshot for speech and screen. Speak whole dollars and nonzero cents. A price query reads the cached quote without forcing a network request. Time remains available offline while the synchronized clock is valid.

Recognize commands and produce spoken numbers locally. Discard microphone samples after processing. Store or transmit no recordings. Ignore low-confidence background speech. Pause recognition during speaker playback to avoid self-triggering. An audible alarm interrupts speech. Resume listening after playback ends. Do not queue interrupted speech.

## 7. Engineering constraints and validation

- **Platform.** Use the [installed ESP-IDF toolchain](../system-requierment/readme.md), 16 MB flash, 8 MB octal PSRAM, ILI9341V display, FT6336G touch and ES8311 audio codec. Budget space for voice models, speech assets and UI before choosing the final partition table.
- **Hardware check.** Confirm a compatible speaker is connected and verify amplifier polarity and output on the actual board. Test the microphone during Wi-Fi and display activity. Coordinate touch and audio on their shared I²C bus.
- **Responsiveness.** Give touch feedback within 200 ms. Start a spoken response within two seconds of command completion in at least 95% of trials. Network or audio operations must not block screen updates.
- **Privacy and credentials.** Validate server certificates. Protect saved credentials, mask them in the interface and exclude them from source control and logs. Provide a reset action with confirmation that clears local credentials and preferences.
- **Prototype first.** Prove local recognition of the letters B, T and C, spoken number playback and coexistence with Wi-Fi on this SDK. If direct commands cause too many false activations, review a wake phrase with the product owner before changing the interaction.

## 8. Acceptance tests

Use a controlled quote feed and clock for repeatable price tests. Values below are test fixtures.

| ID | Test | Pass condition |
|---|---|---|
| AT-01 | Start with no saved settings, join Wi-Fi and receive one valid BTC quote. | Price and age appear immediately. The one-hour field shows warm-up and no siren sounds. |
| AT-02 | Use a flat $100 baseline. Supply $103.00, then $103.01 one minute later against another $100 baseline. | Exactly 3% stays quiet. 3.01% triggers one event within two seconds. |
| AT-03 | With the same baseline, supply $104, $105, $103 and $104. Silence the first event. | Two events total. Remaining above the threshold creates no repeat. Returning to 3% rearms it. |
| AT-04 | At 10:37, offer baseline candidates at 09:00, 09:36 and 09:38. Repeat without 09:36. | Select 09:36. Without it, show warm-up and skip evaluation. |
| AT-05 | Set BTC to 5% and Silent, leave gold at 3% and Siren, then reboot. Simulate a 4% rise in both after warm-up. | Both settings persist. Only gold triggers. A later BTC rise above 5% creates a visual alert without audio. |
| AT-06 | Disconnect Wi-Fi, repeat an old quote, request BTC and time, then reconnect. | No false alarm or current-price claim. Previously synchronized time works. Fresh quotes and monitoring resume automatically. |
| AT-07 | Close the gold feed while BTC remains active. Trigger BTC, then reopen gold after a long gap. | BTC still alerts. Gold shows closure, then collects a valid baseline before alerting. |
| AT-08 | Trigger BTC and gold together. Silence and acknowledge one event. | Playback never overlaps. Both events are recorded and the other remains visible. |
| AT-09 | Test “BTC”, “gold” and “time” ten times each with three speakers at 0.5 m in a quiet room. | At least 27 of 30 trials per command produce the correct answer. At least 95% of recognized commands meet the latency target. |
| AT-10 | Mute the microphone, reboot and speak commands. Then enable hands-free mode and play test sounds. | Mute persists. While muted the device captures no speech. Speaker output never triggers a command. |
| AT-11 | Run for 24 hours with feed errors, malformed prices, periodic Wi-Fi outages and an eight-hour background conversation recording. | No crash, manual restart, duplicate alarm or invalid-price alert. At most one unintended voice response during the eight-hour test. |

## 9. Delivery sequence and open decisions

1. **Hardware and feasibility.** Bring up the screen, touch, speaker and microphone. Test direct voice commands and measure memory usage. Validate candidate data feeds on the target network.
2. **Monitoring.** Deliver Wi-Fi setup, clock, quote validation, dashboard, one-hour history and repeatable alarm tests.
3. **Interaction.** Add saved settings, sound previews, alarm handling, local speech and microphone controls.
4. **Release check.** Run the acceptance tests on the physical board and record results against the firmware version.

Resolve these decisions before finalizing scope.

| Decision | Proposed starting point |
|---|---|
| Which gold price and currency does the user want? | International spot gold per troy ounce in USD. Confirm whether local gold per gram in toman is needed. |
| Which additional assets are most useful? | Silver first. Confirm the next commodities before buying feed access. |
| Which spoken language and time zone? | English commands and replies, Asia/Tehran time. Confirm Persian support and preferred time format. |
| Where should configuration live? | On the touchscreen. Confirm whether phone access over local Wi-Fi is also required. |
| Which provider and operating budget? | Select after testing freshness, availability, licensing and monthly cost. No paid dependency is assumed. |
