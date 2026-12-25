# Core finite state machine

[Public API](include/core_fsm.h) · [Event handler](core_fsm.c) · [Setting conversion](settings.c) · [Main task](../../../main/main.c)

Use `PRIV_REQUIRES core-fsm`. The only application state is `DIAGNOSTICS_STATE`. All events leave the device in that state. Recording, playback and tone measurement are phases of the [audio worker](../../service/diagnostics/loopback.c).

## Page transitions

The core owns the active page within `DIAGNOSTICS_STATE`. The generated front end registers the layout's page count once during startup. The core selects page 0 (Home). The original M1 screen skips registration and stays on Diagnostics.

| Current page | Requested destination | Result |
|---|---|---|
| Home | `CORE_PAGE_DIAGNOSTICS` | Diagnostics |
| Diagnostics | `CORE_PAGE_HOME` | Home |
| Either | Current page | No redraw |
| Either | Out of range or display offline | Reject and keep the current page |

```c
esp_err_t result = core_fsm_dispatch((core_event_t){
    .type = CORE_EVENT_NAVIGATE,
    .page = CORE_PAGE_DIAGNOSTICS,
});
```

The [front end](../front-user/designer_front.c) reads `core_fsm_page()` after dispatch and before each input poll so other clients on the owner task can request navigation too. Generated projects can use additional zero-based destinations within their registered page count. Navigation does not write NVS or reset diagnostic counters.

## Execution

1. Call `core_fsm_init()` once. It starts the diagnostic services and publishes the first [snapshot](../../service/param/include/param_diag.h).
2. Dispatch USB commands and UI events from the same task. Dispatch runs synchronously. A setting string must remain valid until the call returns. Other tasks and interrupts must hand requests to this owner task.
3. Call `core_fsm_tick()` before polling the UI. It synchronizes board controls, clears pending audio on mute and publishes live readings. The main loop delays 20 ms between iterations.

```c
esp_err_t result = core_fsm_dispatch((core_event_t){
    .type = CORE_EVENT_SET_PARAM,
    .setting = {PARAM_DEVICE_NAME, "DESK 1"},
});
```

## Event contract

All event constants use the `CORE_EVENT_` prefix.

| Event | Effect |
|---|---|
| NAVIGATE | Validate the destination and update the active page. |
| TARGET | Increment one of five counters up to three. Reject out-of-range indices. |
| RECORD, TONE | Request capture or tone measurement while idle and unmuted. |
| PLAY | Play a ready clip once. A stale Play request cannot start capture. |
| CLEAR | Ask the worker to cancel and erase the clip. |
| VOLUME_DOWN, VOLUME_UP | Adjust persisted speaker volume by five points within 0–100. |
| SET_PARAM | Parse and validate a typed setting through the parameter registry. |
| TOUCH_ERROR | Count a failed touch read. |
| DISPLAY_ERROR | Mark the display offline, cancel audio and block new audio starts. |

Check the returned `esp_err_t`. For audio, success means a command was sent. Read `param_diag_read().audio` on subsequent ticks to observe progress. Parameter validation and NVS errors propagate to the caller. The UI and USB adapter share this contract.
