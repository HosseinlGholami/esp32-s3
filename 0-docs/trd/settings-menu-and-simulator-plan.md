# Settings menu restructuring, OTA fields, and UI simulator — plan

> Historical design notes. See the [current firmware guide](../../readme.md), [device screens](../../3-front-end/README.md) and [Wi-Fi service](../../components/service/wifi/README.md) for implemented behavior.

Draft 0.1 · 25 December 2026 · Based on the [TRD](README.md), the [Wi-Fi settings plan](wifi-settings-plan.md)

This covers five related, queued requests: shrinking Diagnostics and moving it under
Settings; turning Settings into a 3-entry menu (Connection / Update rate /
Diagnostics); opening Settings via a left-swipe on Home instead of a button; adding
OTA URL + server address fields under Connection; and a new browser-based FSM/UI
simulator at `2-tools/UI-scenarios`.

## A. Page model: 5 pages, not 3

`core_fsm.h`'s page enum grows from `{HOME=0, DIAGNOSTICS=1, SETTINGS=2}` to:

```c
enum {
    CORE_PAGE_HOME = 0,
    CORE_PAGE_SETTINGS = 1,       // menu: 3 buttons
    CORE_PAGE_CONNECTION = 2,     // Wi-Fi SSID/password (today's fields) + OTA URL + server address
    CORE_PAGE_UPDATE_RATE = 3,    // price polling interval
    CORE_PAGE_DIAGNOSTICS = 4,    // today's M1 diagnostic fields, same content, smaller layout
};
```

Renumbering `DIAGNOSTICS`/`SETTINGS` is safe — nothing persists a page index, and
`core_fsm_register_pages()`/`navigate()` only care about `page_count`, not which
index means what. The existing `CORE_EVENT_WIFI_FIELD/SAVE/CANCEL` events, `wifi_draft`
module, and `W_TEXTFIELD`/keyboard machinery move from "the Settings page" to "the
Connection page" unchanged — only the page index and `page.json` filename change.

## B. Settings menu page

New `3-front-end/settings/page.json`: title + 3 buttons, each `action: "screen:N"`
(Connection, Update Rate, Diagnostics) + a `< HOME` button. This is the first page
that is **pure navigation**, no live bindings — simplest page in the app, fully
designer-generated, no runtime splice needed.

## C. Connection page (was: Settings)

Today's `3-front-end/settings/page.json` content (SSID/password fields, Save/Cancel,
status label) moves to `3-front-end/connection/page.json`, plus two more fields:

New params in `param.c`'s schema (append-only, before `PARAM_COUNT`):
```c
[PARAM_OTA_URL]    = {"ota_url", PARAM_TYPE_STRING, true, 0, 127, 1, {.str = ""}},
[PARAM_OTA_SERVER] = {"ota_server", PARAM_TYPE_STRING, true, 0, 63, 1, {.str = ""}},
```
`PARAM_STRING_CAPACITY` is 64, which is too small for a full URL (127 is a more
realistic ceiling for `https://host/path/firmware.bin`) — this means
`PARAM_STRING_CAPACITY` itself needs raising from 64 to 128 (touches every existing
string param's storage, but the schema's `min/max` per-field bounds are unaffected;
only the shared `ParamValue_u.str[]` array size changes, which is binary-compatible
with existing NVS blobs as long as new reads/writes use the new capacity consistently).
Flag this specifically for review before implementing — it is the one part of this
plan that touches existing, working infrastructure rather than adding new fields.

Two more `W_TEXTFIELD` splice slots on the Connection page (same runtime-splice
technique as the SSID/password fields today), bound to `PARAM_OTA_URL`/`PARAM_OTA_SERVER`,
reusing the same keyboard overlay (it already supports arbitrary text, not just
Wi-Fi-shaped strings — `/`, `.`, `:` are already in the font and keyboard layout).
Save commits all four fields together (SSID, password, OTA URL, OTA server) through
the existing `wifi_draft_save()` pattern, generalized to a `connection_draft` covering
all four (rename `wifi_draft` -> `connection_draft` or keep `wifi_draft` for the two
Wi-Fi fields and add a second small `ota_draft` module — **recommend keeping them
separate**, since Wi-Fi draft already has well-tested Save/Cancel/dirty semantics and
OTA fields have no connect-attempt side effect on Save, just a plain persist).

Saving the OTA fields does **not** trigger a download (per the earlier scoping
decision — no update-fetch code exists yet); it only persists the URL/server for
whenever that capability is added later.

## D. Update Rate page

New `3-front-end/update-rate/page.json`: a label showing the current interval, +/-
buttons (reusing the existing `UI_VOLUME_UP`/`DOWN`-style event pattern — new
`UI_RATE_UP`/`UI_RATE_DOWN` or reuse of a generic "adjust this bound param" event),
and a `< BACK` button to the Settings menu.

New param:
```c
[PARAM_MARKET_POLL_S] = {"poll_s", PARAM_TYPE_INT16, true, 15, 600, 15, {.i16 = 60}},
```
15–600 seconds in 15s steps, default 60s (matches today's hardcoded
`PRICE_POLL_MS` in `market_service.c`). `market_task()`'s `vTaskDelay(pdMS_TO_TICKS(PRICE_POLL_MS))`
becomes `vTaskDelay(pdMS_TO_TICKS(current_poll_s * 1000))`, reading the param each
cycle (cheap, no need to cache) so a change takes effect on the next cycle without
a reboot.

## E. Diagnostics page — shrink, move

Content is unchanged (memory, touch/codec status, raw/XY, 5 targets, volume, audio
controls, taps, stats) but the page moves from a standalone Home-accessible screen to
a Settings-menu entry, and the **layout shrinks** to make room for a `< BACK` button
in the space the current `< HOME` occupies (same geometry, different `target`/label).
No widget content changes — purely a navigation-depth change (one more tap to reach
it) and the page.json's own back-button `action` pointing at the Settings menu instead
of Home.

## F. Left-swipe-on-Home gesture

Today's gesture state machine in `designed_ui_poll()` is tap-only: `down`/`cancelled`
booleans, `cancelled = true` on >12px movement. A swipe needs to recognize deliberate
horizontal movement **instead of** cancelling it. New state:

```c
static int swipe_dx; // accumulated horizontal displacement since finger-down
```

In the `p.fingers` branch (finger still down), track `swipe_dx = p.x - x` alongside the
existing cancel-on->12px check — but only cancel-as-a-tap, not reject the gesture
outright, when `abs(dy) <= abs(dx)` (mostly horizontal) and `|dx|` hasn't yet crossed
the swipe threshold. On release: if `swipe_dx <= -60` (60px left, per the "drag past a
distance threshold" decision) and the page is Home, treat it as `UI_NAVIGATE` to
`CORE_PAGE_SETTINGS` instead of running normal tap `activate()`. A swipe that ends
short of the threshold, or on any other page, falls back to normal tap/cancel
behavior — this is additive, not a replacement for existing tap handling.

This logic lives in `designed_ui_poll()`/a new `swipe_hit()` sibling to `activate()`,
checked before the normal tap path, only when `shown == home_page()`.

## G. Build order

1. Param schema changes (OTA URL/server, poll rate, `PARAM_STRING_CAPACITY` bump) —
   mechanical, host-testable immediately like the original Wi-Fi param additions.
2. Page enum renumbering + `core_fsm.c`/`designer_front.c` updates for 5 pages —
   mostly mechanical, `navigate()`/`wifi_draft_begin()` trigger condition moves from
   `CORE_PAGE_SETTINGS` to `CORE_PAGE_CONNECTION`.
3. Settings menu page (new, pure-navigation, simplest of the five).
4. Connection page: migrate existing SSID/password splice + add two OTA text fields
   + the second draft module.
5. Update Rate page: new page + param + `market_service.c`'s poll-interval read.
6. Diagnostics page: move/shrink, update its back-button target.
7. Swipe gesture on Home.
8. Host tests: extend `wifi_settings_test.c`-style coverage for the new navigation
   depth (Home -> Settings -> Connection, etc.), the swipe threshold, and the rate
   param's bounds.
9. Real ESP-IDF build verification (same discipline as the Wi-Fi settings build).
10. `2-tools/UI-scenarios`: separate, independent effort (no firmware changes), built
    after the above lands so it has stable page.json shapes to simulate against.

## H. UI-scenarios simulator (separate tool, built last)

A new Flask or static-JS app (matching `2-tools/UI-designer`'s existing stack for
consistency) that:
- Loads `3-front-end/*/page.json` directly (same files the firmware's generator
  reads), renders each page to an HTML canvas at 240×320 scaled up for visibility.
- Re-implements a **pure-logic port** of `core_fsm`'s event handling (page navigation,
  Wi-Fi/Connection draft staging, target taps, volume) in Python or JS — not a WASM
  build of the real C, since the real `core_fsm.c` depends on ESP-IDF headers
  (`esp_err.h`, FreeRTOS) that don't exist outside the toolchain; a logic-equivalent
  reimplementation mirrors the same rules the host test suite already encodes, so the
  C tests in `tests/m1/` and this simulator's port should assert the same behaviors.
- Driven by mouse clicks (tap) and click-drag (swipe) on the canvas, with a small
  event log panel showing which `CORE_EVENT_*`-equivalent fired and the resulting
  page/draft state — useful for demoing navigation flows to a non-technical viewer
  without flashing hardware.
- Explicitly out of scope: audio/mic simulation, real network calls (Wi-Fi
  connect/market fetch are mocked with a dropdown to force states like "connecting"/
  "failed"/"stale" for visual testing).

This is a substantial standalone tool and should get its own focused design pass
once A–G above are implemented and the page shapes are stable, rather than being
speculatively built against a page model that's still moving.

## Open question to confirm before implementation

`PARAM_STRING_CAPACITY` 64 → 128 (section C) is the one change here that touches
already-shipped, tested infrastructure rather than purely adding new fields. Confirm
this is acceptable before starting, or decide on a shorter OTA URL cap (e.g. keep 64,
accept that only short URLs/shortlinks fit) as a lower-risk alternative.
