# ES3C28P touchscreen design

Open [index.html](index.html) directly in a browser. Use a finger or mouse. Choose **1×** for the native pixel grid or **2×** for a larger review. Browser zoom and screen density affect physical size. Only the dark screen inside the frame belongs on the LCD.

![Twelve LCD views at 240 by 320 pixels each](screens.png)

## Try the main flows

| Goal | Actions |
|---|---|
| First use | Choose **First start**, select a sample network, confirm the time zone, test sound and choose hands-free or tap-to-talk. The first hour shows prices while history accumulates. |
| Change an alarm | Tap **BTC** or **Gold** → **Rise alarm** → adjust with + or − → **Sound** → select and preview → **Done** → **Save**. Cancel discards unsaved edits. |
| Review a price move | Choose **3% alarm demo**. **Silence** stops the siren and leaves the event pending. Return to prices and tap **Alerts** to reopen it. **Acknowledge** clears the pending state and keeps the history record. |
| Ask a question | Tap the microphone, then choose BTC, Gold or Time. A text preview represents the spoken answer. Compare the reply in **Offline** and **First hour**. |
| Control privacy | **Settings → Voice & mic → Mute microphone → Save**. The home status changes to Muted. Both listening paths are blocked. |

## Native layout

Portrait, 240 × 320 pixels, 43.2 × 57.6 mm active area. Coordinates are measured from the top left. The two full-width price cards keep the default assets visible without scrolling. The little bells and chevrons are indicators inside the larger buttons.

| Region | x, y | Width × height in pixels |
|---|---|---|
| Time, connection and microphone status | 0, 0 | 240 × 34 |
| Bitcoin card | 7, 34 | 226 × 113 |
| Gold card | 7, 153 | 226 × 113 |
| Alerts, microphone and settings | 0, 266 | 240 × 54 |
| Secondary screen title and back control | 0, 0 | 240 × 48 |
| Secondary screen contents | 0, 48 | 240 × 272 |
| Active alarm | 0, 0 | 240 × 320 |

Use at least 44 × 44 pixels (7.92 × 7.92 mm) per touch target. Provide pressed feedback within 200 ms. From home, swipe left for Alerts or right for Settings. Swipe right on a secondary page to go back. Trigger after more than 22% of screen width with horizontal movement at least 1.5 times the vertical movement. Cancel the tap when a swipe wins. Require explicit controls on the alarm screen to avoid accidental dismissal.

## Firmware handoff

- **Typography** — Use tabular numerals, 28 px prices, 40 px alarm change, 17 px titles, 14 px controls and 11–12 px secondary text. Measure actual LVGL font widths. Reserve room for signs, thousands separators and cents. Reduce the price font if necessary and never clip digits.
- **Color** — Background `#0A121B`, control `#172534`, text `#F5F8FA`, secondary text `#A1B5C6`, positive and primary action `#63EFCB`, negative `#FF917D`, alarm action `#FF996D`. Pair color with signs, units and status labels. Verify contrast after conversion to RGB565.
- **Navigation** — The active alarm takes priority over all screens. Preserve unsaved edits underneath. Display an event snapshot so incoming ticks cannot change the alert being read. Keep alarms for other assets available in the event list.
- **Settings** — Use 0.1 percentage-point steps over 0.1–50.0%. For the physical device, add press-and-hold repeat for large adjustments and stop on release. Keep volume, permission and per-asset rule settings separate.
- **Physical checks** — At [M1](../trd/README.md), verify rotation, touch mapping, edge taps and readability on the actual panel. At M5 and M6, repeat the [PRD acceptance tests](../prd/README.md) with the live monitor and audio components.

## Prototype scope

All data and times are illustrative. The 3% scenario injects a fixed event, independent of edited thresholds. Settings last until reset or page reload. Changing the simulated state starts a new example event history. Network setup uses a sample password. The preview does not access the microphone, play audio, connect to Wi-Fi or run the price engine. A full keyboard, additional watchlist assets, and simultaneous alert history remain for firmware design.
