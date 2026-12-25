# Core finite state machine

[Public API](include/core_fsm.h) · [Event handler](core_fsm.c) · [Setting conversion](settings.c) · [Main task](../../../main/main.c)

Use `PRIV_REQUIRES core-fsm`. The only application state is `DIAGNOSTICS_STATE`. All events leave the device in that state. Recording, playback and tone measurement are phases of the [audio worker](../../service/diagnostics/loopback.c).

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
| TARGET | Increment one of five counters up to three. Reject out-of-range indices. |
| RECORD, TONE | Request capture or tone measurement while idle and unmuted. |
| PLAY | Play a ready clip once. A stale Play request cannot start capture. |
| CLEAR | Ask the worker to cancel and erase the clip. |
| VOLUME_DOWN, VOLUME_UP | Adjust persisted speaker volume by five points within 0–100. |
| SET_PARAM | Parse and validate a typed setting through the parameter registry. |
| TOUCH_ERROR | Count a failed touch read. |
| DISPLAY_ERROR | Mark the display offline, cancel audio and block new audio starts. |

Check the returned `esp_err_t`. For audio, success means a command was sent. Read `param_diag_read().audio` on subsequent ticks to observe progress. Parameter validation and NVS errors propagate to the caller. The UI and USB adapter share this contract.
