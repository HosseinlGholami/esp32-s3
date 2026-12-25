# UI service

[Drawing API](include/ui.h) · [Gesture API](include/interaction.h) · [Renderer](ui.c) · [Hit testing](interaction.c)

Use `PRIV_REQUIRES ui`. Call `ui_init()` with the initial diagnostic snapshot, then update individual regions as their values change. Use `ui_ok()` to detect transfer failure. One task owns drawing and gesture state.

Pass each touch sample to `interaction_update()`. Pass zero fingers on release or a negative count on read failure. The result identifies a tap. For a target tap, read the zero-based target index from the gesture.

[front-user](../../logic/front-user/README.md) chooses when to refresh, polls touch and translates tap results into application events. This service has no dependency on the FSM.
