# UI service

[Drawing API](include/ui.h) · [Gesture API](include/interaction.h) · [Renderer](ui.c) · [Hit testing](interaction.c)

## Generated screens

The [UI Designer](../../../2-tools/UI-designer/README.md) writes [layout.c](generated/layout.c) and [design.json](generated/design.json) when you click **Generate C**. Edit the JSON through the designer and regenerate both files. Keep custom rendering logic in [designed_ui.c](designed_ui.c) and the shared data types in [layout.h](layout.h).

With `CONFIG_ES3C28P_DESIGNED_UI=y`, this component builds the generated layout and renderer. [designed_ui_poll()](include/designed_ui.h) reports a navigation request and destination to [front-user](../../logic/front-user/designer_front.c). The service has no core dependency.

The [device page sources](../../../3-front-end/README.md) include Home and Diagnostics. Bindings prefixed with DIAG_ read live diagnostic data or touch coordinates. The renderer refreshes changed fields and overlapping foreground widgets during polling.

## Default diagnostics screen

Use `PRIV_REQUIRES ui`. Call `ui_init()` with the initial diagnostic snapshot, then update individual regions as their values change. Use `ui_ok()` to detect transfer failure. One task owns drawing and gesture state.

Pass each touch sample to `interaction_update()`. Pass zero fingers on release or a negative count on read failure. The result identifies a tap. For a target tap, read the zero-based target index from the gesture.

[front-user](../../logic/front-user/README.md) chooses when to refresh, polls touch and translates tap results into application events. This service has no dependency on the FSM.

## Runtime overlays

The [five-page layout](../../../3-front-end/README.md) supplies placeholders for the live chart and editable fields. The renderer overlays a case-sensitive keyboard and a paged Wi-Fi picker. It suppresses live page redraws while an overlay owns input and restores the page on close. A change to scan state cancels a held touch to avoid selecting a newly drawn row. Keep widget indices synchronized with the [simulator](../../../2-tools/UI-scenarios/README.md).
