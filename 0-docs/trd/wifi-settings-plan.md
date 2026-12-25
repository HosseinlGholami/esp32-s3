# Wi-Fi settings screen — implementation plan (early M3 vertical slice)

> Historical design notes. See the [current firmware guide](../../readme.md), [device screens](../../3-front-end/README.md) and [Wi-Fi service](../../components/service/wifi/README.md) for implemented behavior.

Draft 0.1 · 25 December 2026 · Based on the [TRD](README.md) and [PRD](../prd/README.md)

This plan pulls a focused slice of **M3 — Connectivity** forward, ahead of the
formal milestone order (the project is still at M1). It adds a Wi-Fi settings
screen reachable from the generated UI, with an on-screen keyboard for SSID
and password entry, Save/Cancel semantics, and a real `esp_wifi` STA connect
attempt. Everything else M3 eventually needs (time sync, retry backoff curve,
forget-network, network status in the main dashboard) stays out of scope here.

## Why this shape

Three things do not exist anywhere in the firmware today, and this feature
needs all three:

1. **A runtime-editable text field.** `widget_t` (`components/service/ui/layout.h`)
   is entirely `const`/compile-time-baked by the UI Designer generator. There
   is no keyboard, no cursor state, no editable buffer.
2. **Save/Cancel staging.** Every `param_set_*` call commits to NVS
   immediately (`components/service/param/param.c`, `write_value()`). Nothing
   stages a draft today.
3. **A Wi-Fi component.** Confirmed absent from the real firmware tree — only
   present in unrelated vendor sample projects under `1-sampel_project/`,
   which are not part of this build. `esp_wifi` has never been added to any
   component's `REQUIRES`/`PRIV_REQUIRES`; `sdkconfig` has no
   `CONFIG_ESP_WIFI_*` options yet.

The plan below adds each as a seam that keeps the existing contracts intact:
synchronous `core_fsm_dispatch`, the single `DIAGNOSTICS_STATE`, and
host-testability via `tests/m1`.

Decisions already made with the user and assumed below:

- The on-screen keyboard renders uppercase-only (the 5×7 bitmap font has no
  lowercase and `designed_ui.c` force-uppercases via `toupper()` at render
  time) but the **stored/typed value keeps true mixed case**, so a real WPA2
  password round-trips correctly. A shift key still toggles state (recolored,
  not re-glyphed) so the user can tell which case they're typing.
- The keyboard and the two text fields are **hand-written C**, not
  round-tripped through the UI Designer's `design.json`/`generate()` — the
  generator's static-array model can't express ~40 interactive keys with
  shift-dependent behavior. The page's static chrome (title, status label,
  Save/Cancel buttons, Home's nav button) stays designer-generated.
- The Wi-Fi radio calls are split behind a seam (`wifi_service.c` state
  machine vs. `wifi_radio.c` hardware calls) so the state machine — not the
  real `esp_wifi_*` calls — is host-testable, mirroring how
  `tests/m1/board_fixture.h` fakes `diagnostics_*`/`lcd_*`/`touch_*` today.

## A. New param keys

Append to `ParamKey_e` in `components/service/param/include/param.h`, before
`PARAM_COUNT` (the schema is append-only — no reordering/retyping of existing
keys, no NVS migration needed):

```c
PARAM_WIFI_SSID, PARAM_WIFI_PASSWORD,
```

In `components/service/param/param.c`'s schema table:

```c
[PARAM_WIFI_SSID]     = {"wifi_ssid", PARAM_TYPE_STRING, true, 0, 32, 1, {.str = ""}},
[PARAM_WIFI_PASSWORD] = {"wifi_pass", PARAM_TYPE_STRING, true, 0, 63, 1, {.str = ""}},
```

- `min=0` on both (unlike `PARAM_DEVICE_NAME`'s `min=1`): an empty SSID is the
  legitimate "never configured" sentinel the Wi-Fi component checks before
  attempting to connect; an empty password is a legitimate open network.
- `max=32` for SSID (802.11 limit), `max=63` for password (WPA2-PSK ASCII
  passphrase limit) — both fit well within `PARAM_STRING_CAPACITY` (64,
  including NUL).
- `persist=true` on both — credentials must survive reboot.
- Initial value `""` for both — there's no sane non-empty factory default.

**Console exposure.** `main/console.c`'s `execute()` resolves any param by
name from USB Serial/JTAG with no allow-list — `p wifi_pass=...` would set
it, and `p wifi_pass` (no `=`) would print it back in cleartext. Add a 2-line
denylist in `execute()`: after the name match succeeds, `if (key ==
PARAM_WIFI_PASSWORD) return ESP_ERR_NOT_FOUND;` (same not-found response as
an unknown key, to avoid confirming the key exists). Leave `wifi_ssid`
readable/writable over console — networks broadcast their SSID, it isn't a
secret. Do not touch `param.c` itself (no masking flag on `param_info_t`) —
this is the only place plaintext exposure actually happens.

## B. Save/Cancel staging

New files in `components/logic/core-fsm/` (sibling to the existing
`settings.c`, not a new component — needs no hardware access and `core-fsm`
already depends on `param`):

- `wifi_draft.h` / `wifi_draft.c`

```c
enum { WIFI_DRAFT_SSID_CAP = 33, WIFI_DRAFT_PASSWORD_CAP = 64 }; // includes NUL
typedef struct { char ssid[WIFI_DRAFT_SSID_CAP]; char password[WIFI_DRAFT_PASSWORD_CAP]; bool dirty; } wifi_draft_t;

esp_err_t wifi_draft_begin(void);           // reload from param, clear dirty — call on page entry
esp_err_t wifi_draft_set_ssid(const char *text);
esp_err_t wifi_draft_set_password(const char *text);
const wifi_draft_t *wifi_draft_get(void);
wifi_draft_t *wifi_draft_mutable(void);     // for designed_ui.c's widget.buffer to point at
void wifi_draft_cancel(void);               // discard in-RAM edits only
esp_err_t wifi_draft_save(void);            // validate, param_set_string both keys, else unchanged
```

Plain fixed-array struct, not a `ParamValue_u` — no dependency on param
internals beyond `param_get_string`/`param_set_string`.

`CORE_EVENT_SET_PARAM`/`core_setting_set` stay untouched (they commit
immediately — correct for volume-style params). Add three new events to
`core_event_type_t` in `core_fsm.h`:

```c
CORE_EVENT_WIFI_FIELD,   // stage one field's text; reuses the existing .setting{key,text} union member
CORE_EVENT_WIFI_SAVE,    // validate + commit draft, then kick off a connect attempt
CORE_EVENT_WIFI_CANCEL,  // discard draft edits
```

Dispatch in `handle_diagnostics()` (`core_fsm.c`) — no new `core_state_t`;
Wi-Fi save/cancel/field-edit are new event *types*, not new states, same as
how audio/navigation/taps already coexist in one handler:

```c
case CORE_EVENT_WIFI_FIELD:
    return event.setting.key == PARAM_WIFI_SSID ? wifi_draft_set_ssid(event.setting.text)
         : event.setting.key == PARAM_WIFI_PASSWORD ? wifi_draft_set_password(event.setting.text)
         : ESP_ERR_INVALID_ARG;
case CORE_EVENT_WIFI_SAVE: {
    esp_err_t err = wifi_draft_save();
    if (err == ESP_OK) wifi_service_connect(draft.ssid, draft.password); // non-blocking, see E
    return err;
}
case CORE_EVENT_WIFI_CANCEL:
    wifi_draft_cancel();
    return ESP_OK;
```

`navigate()` calls `wifi_draft_begin()` when `destination == CORE_PAGE_SETTINGS`
— so re-entering the page always reloads from last-saved values, which also
makes "leave without saving" safe even without an explicit Cancel tap.

`core-fsm`'s `CMakeLists.txt`: add `wifi_draft.c` to `SRCS`, add `wifi` to
`PRIV_REQUIRES`.

## C. Text-input widget + keyboard

`components/service/ui/layout.h` — one new kind, three new `widget_t` fields
(default-zero for every existing generated widget, so nothing already
generated changes behavior):

```c
enum { W_LABEL, W_BUTTON, W_PANEL, W_BAR, W_CHART, W_LINE, W_TEXTFIELD };
// widget_t gains: char *buffer; size_t buffer_cap; bool mask;
```

`buffer`/`buffer_cap` point at a caller-owned buffer (the draft's `ssid`/
`password` fields) instead of the static `text` pointer; `mask` renders
bullet characters instead of contents.

`designed_ui.c` changes:
- `content()`: `W_TEXTFIELD` returns `w->buffer` (or a masked scratch string
  when `w->mask`).
- `draw_widget()`: extend the existing label/button glyph-blit branch to also
  cover `W_TEXTFIELD` (same `toupper()` + 5×7 glyph lookup — display stays
  uppercase-only per the decision above); add a caret column after the last
  character.
- A **keyboard overlay**, not a widget kind or a `page_t` screen — modeling it
  as a `CORE_PAGE_*` would leak a UI-only concern into `core_fsm`'s
  page-count contract. Internal statics: `keyboard_open`, `keyboard_target`,
  `editing_buf[WIFI_DRAFT_PASSWORD_CAP]`. A fixed `static const widget_t
  keyboard_keys[]` (~40 entries, QWERTY rows, reusing `W_BUTTON` for each key)
  is drawn directly over the current page's pixels and captures all touch
  hit-testing until Done/Cancel, then the overlay is erased by redrawing the
  underlying page (`draw_page(shown)` already exists for this).
- Shift indicator: swap `fg`/`bg` on the shift key itself when active — no
  font changes needed.

`designed_ui.h`: two new `ui_action_t` values, keeping keypress-level detail
internal to `designed_ui.c` (the FSM has no use for individual keystrokes):

```c
UI_WIFI_FIELD,  // a field finished editing; *destination carries which ParamKey_e
UI_WIFI_SAVE,   // Save tapped on the settings page
UI_WIFI_CANCEL, // Cancel tapped on the settings page
```

Plus one accessor: `const char *designed_ui_wifi_text(void);` (borrowed,
valid until the next poll — same convention as other snapshot reads).

`designer_front.c`'s `front_user_poll()` gains three cases mirroring the
existing `UI_NAVIGATE` case (dispatch, then `sync_page()` where a redraw is
needed):

```c
case UI_WIFI_FIELD: send((core_event_t){.type = CORE_EVENT_WIFI_FIELD,
                          .setting = {(ParamKey_e)destination, designed_ui_wifi_text()}}); return;
case UI_WIFI_SAVE:   send((core_event_t){.type = CORE_EVENT_WIFI_SAVE}); return;
case UI_WIFI_CANCEL: send((core_event_t){.type = CORE_EVENT_WIFI_CANCEL}); sync_page(); return;
```

## D. UI Designer tool changes

Minimal — the keyboard and text fields are hand-written (section C), so:

- **No** new entry in `app.py`'s `KINDS` — adding one without the generator
  ever emitting `buffer`/`mask` would validate in the UI but never work.
- **No** `font.json` changes (display stays uppercase-only).
- **Do** extend `PAGE_NAMES = ("home", "dianogstic")` to a 3-tuple adding
  `"settings"`, and create `3-front-end/settings/page.json` for the page's
  static chrome (title, status label, Save/Cancel buttons) plus two
  placeholder widgets marking where the real text fields go. The
  validation/generation code already loops over `PAGE_NAMES`, so this is
  mechanical.
- **Do** add `"WIFI_SAVE"`, `"WIFI_CANCEL"` to `app.py`'s `EVENTS` list so the
  Save/Cancel buttons can bind `action` to them through the existing
  generator path.
- Home page gains one more designer-authored `W_BUTTON` with
  `action: "screen:2"`.

## E. Wi-Fi component

New component `components/service/wifi/` (`wifi_service.h/.c`,
`wifi_radio.h/.c` internal seam, `CMakeLists.txt`):

```c
typedef enum { WIFI_SERVICE_IDLE, WIFI_SERVICE_CONNECTING, WIFI_SERVICE_CONNECTED, WIFI_SERVICE_FAILED } wifi_service_state_t;
typedef struct { wifi_service_state_t state; int8_t rssi; uint32_t attempts; } wifi_service_status_t;

esp_err_t wifi_service_init(void);                                   // call once from board_init()
esp_err_t wifi_service_connect(const char *ssid, const char *password); // non-blocking
esp_err_t wifi_service_disconnect(void);
wifi_service_status_t wifi_service_status(void);
```

`CMakeLists.txt`: `REQUIRES param`, `PRIV_REQUIRES esp_wifi esp_netif
esp_event nvs_flash`.

**Seam**: `wifi_service.c` holds the public API + state machine (no
`esp_wifi.h` include); `wifi_radio.c` holds the actual `esp_wifi_init`/
`esp_wifi_connect`/event-handler glue behind a small internal
`wifi_radio.h`. A host test links a fake `wifi_radio.c` in place of the real
one — exactly paralleling how `board_fixture.h` fakes `diagnostics_*` today.

**Concurrency**: `esp_wifi_connect()` is already asynchronous (progress comes
through the event loop, not the caller), so no dedicated FreeRTOS task is
needed. What's missing is a timeout — add a one-shot `esp_timer` (~15s)
started in `wifi_service_connect()`, cancelled on `IP_EVENT_STA_GOT_IP`; on
expiry it calls `esp_wifi_disconnect()` and sets `WIFI_SERVICE_FAILED`. Event
handlers update a `static wifi_service_status_t` behind a `portMUX_TYPE`
critical section, copied exactly like `param_diag_publish`/`param_diag_read`.
`core_fsm_tick()` reads it once per 20ms tick — cheap, non-blocking.

**Integration into `board.c`**: `board_status_t` gains `esp_err_t wifi;`
appended at the end; `board_init()` gains `status.wifi =
wifi_service_init();` after the `touch_init()` line, before
`board_sync_controls()`. `board`'s `CMakeLists.txt` gets `wifi` added to
`PRIV_REQUIRES`.

**Status surfaced to the UI**: add `uint8_t wifi_state; int8_t wifi_rssi;`
(plain types, **not** the enum) to `param_diag_t`
(`components/service/param/include/param_diag.h`) — plain types specifically
to avoid a `param` ↔ `wifi` circular component dependency. `core_fsm_tick()`
casts `wifi_service_status().state` into the plain field when populating the
snapshot; `param`'s `CMakeLists.txt` stays untouched. Add a `DIAG_WIFI` key to
`layout.h`'s diagnostic-binding enum, and a case in `designed_ui.c`'s
`diagnostic_text()` formatting `"WIFI CONNECTING"` / `"WIFI OK -54DBM"` /
`"WIFI FAILED"` / `"WIFI OFF"`.

## F. Settings page

`core_fsm.h`'s page enum gains `CORE_PAGE_SETTINGS = 2` — nothing else about
`page_count`/`navigate()`/`core_fsm_register_pages()` needs to change, since
`page_count` is already dynamic and the only bound check is
`destination >= page_count`.

Composition: the designer-generated `settings/page.json` chrome (title,
status label bound to `DIAG_WIFI`, Save/Cancel buttons, two placeholder
widgets marking field geometry) renders first via the normal `draw_page()`
path; `designed_ui.c` then splices in the two real `W_TEXTFIELD` widgets at
runtime, geometry copied from the placeholders' `x,y,w,h` (documented
convention: "placeholder widgets at known indices in the generated Settings
array"), `.buffer`/`.buffer_cap`/`.mask` pointing at
`wifi_draft_mutable()->ssid` / `->password`. This splice-by-index coupling is
a known wart — call it out in comments at both the `page.json` and the splice
site, since it's the most likely source of a future bug if the Settings
layout is edited casually.

`activate()` in `designed_ui.c` gets one more branch, checked before the
existing target/event checks: tapping a `W_TEXTFIELD` opens the keyboard
(internal side effect, no `ui_action_t` needed).

## G. Kconfig

New option in `main/Kconfig.projbuild`, nested under the existing
`ES3C28P_DESIGNED_UI` (the Settings page only exists in the designed-UI code
path — there is no hand-coded-UI equivalent):

```
config ES3C28P_WIFI_SETTINGS
    bool "Enable Wi-Fi settings screen and STA connect"
    depends on ES3C28P_DESIGNED_UI
    default n
```

Gate the new `wifi` component's `CMakeLists.txt` and `core-fsm`'s
`PRIV_REQUIRES wifi` behind `if(CONFIG_ES3C28P_WIFI_SETTINGS)`, mirroring how
`components/service/ui/CMakeLists.txt` already swaps sources on
`CONFIG_ES3C28P_DESIGNED_UI`. `board.c` needs exactly one `#ifdef
CONFIG_ES3C28P_WIFI_SETTINGS` around the `wifi_service_init()` line.

**`main.c` needs no change** — confirmed `core_fsm_init()` →
`diagnostics_init()` (`components/service/diagnostics/diagnostics.c:37`) →
`board_init()`, so `wifi_service_init()` is already reached transitively.

## H. Testing

New `tests/m1/wifi_settings_test.c`, built the same way as
`tests/m1/navigation_test.c` (links `designed_ui.c`, `designer_front.c`,
`core_fsm.c`, `settings.c`, `wifi_draft.c`, `param.c`, `param_diag.c`) plus a
fake `wifi_radio.c` that just records `connect_calls`/`last_ssid`/
`last_password` without touching real `esp_wifi.h`. Add a matching
build+run block to `tests/m1/run.ps1`.

Assertions to cover:
1. `wifi_draft_begin()` loads the persisted (initially empty) values, `dirty == false`.
2. Editing without saving doesn't touch `param`/NVS (`commits` counter from the fixture's `storage_save` fake stays flat).
3. Cancel discards edits; a later `wifi_draft_begin()` reverts cleanly.
4. Save commits both fields (`commits` +2) and triggers exactly one `wifi_radio_start_connect` call with the matching credentials.
5. An over-length password is rejected before any commit (`ESP_ERR_INVALID_SIZE`), draft unchanged.
6. Keyboard shift actually changes the byte appended to the buffer (lowercase vs. uppercase ASCII) even though the glyph renders the same — this is the one assertion that proves mixed-case round-trips.
7. Touch-driven navigation to/from Settings via `press()`, reusing `navigation_test.c`'s pattern.

**Out of scope for host tests**: the real `esp_wifi_connect()`/event-loop glue
in `wifi_radio.c` — no `esp_wifi.h` outside the ESP-IDF toolchain. That's
exactly what the seam in section E exists to isolate; actual AP join is a
manual on-hardware check (per the TRD's M3 pass criteria).

## I. Build order

1. **Param keys** + console denylist — mechanical, 3 files, test independently first.
2. **Draft/staging module** — new infrastructure, 4 files, host-testable against existing fixtures with no UI/keyboard/wifi yet.
3. **Text-input widget rendering** — new infrastructure, 2 files (`layout.h`, `designed_ui.c`), testable via direct `widget_t` + pixel assertions, no keyboard yet.
4. **Keyboard interaction** — new infrastructure, the most UI-code-heavy stage, 3 files; do after 2–3 are solid.
5. **Wi-Fi component** — mostly standard ESP-IDF boilerplate, ~7 files; the one stage that can't be host-tested, so get real-hardware feedback on it early (e.g. trigger it from a throwaway console command before the Settings page exists).
6. **Settings page wiring** — mostly mechanical (designer path) plus the fragile splice, ~5 files.
7. **Tests** — round out `wifi_settings_test.c` with the stages-3–6-dependent assertions, add the `run.ps1` block.

## Critical files

- `components/service/ui/layout.h`
- `components/service/ui/designed_ui.c`
- `components/logic/core-fsm/core_fsm.c`, `include/core_fsm.h`
- `components/service/param/param.c`
- `components/service/board/board.c`
- `2-tools/UI-designer/app.py`
- `tests/m1/run.ps1`
