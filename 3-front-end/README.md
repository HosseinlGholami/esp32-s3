# Device screens

| Home | Diagnostics |
|---|---|
| ![Home with sample values](home/preview.png) | ![Diagnostics in the editor](dianogstic/preview.png) |
| [Open Home](http://127.0.0.1:5055/?page=home) · [Source](home/page.json) | [Open Diagnostics](http://127.0.0.1:5055/?page=dianogstic) · [Source](dianogstic/page.json) |

## Edit a page

1. Start [UI Designer](../2-tools/UI-designer/README.md) from the project root using `.\2-tools\UI-designer\start.ps1`. Leave the terminal running.
2. Double-click **Open in UI Designer.url** in either folder, follow a link above, or select **Open device pages** from the editor's project menu. **Open JSON** also accepts either `page.json`. Both screens load together so their buttons can navigate between them.
3. Pick a screen in the toolbar. Drag widgets, resize them or edit their properties. In **Preview**, tap **Diagnostics >** and **< Home** to navigate. Preview simulates hardware locally. Press Escape to return.
4. Click **Save page** or press Ctrl+S outside a text field. This writes only the selected source page. Save each changed page before closing the editor. The project menu's **Save JSON** downloads a separate copy of the complete design.
5. Click **Generate C** to combine the two saved pages into [layout.c](../components/service/ui/generated/layout.c) and [design.json](../components/service/ui/generated/design.json). Follow the [build instructions](../2-tools/UI-designer/README.md#generate-and-build) to select these screens on the device. The default firmware still uses the original M1 screen.

## Screen behavior

**Home** is screen 0. The device name comes from the parameter registry. Prices, chart and change values are sample data marked DEMO. **Diagnostics** opens screen 1. The source folder retains the spelling `dianogstic` used in the project.

**Diagnostics** provides five numbered targets. Tap each three times to complete 15 taps. A short mark appears for every accepted tap. The screen displays color bars, memory, touch and codec status, raw and mapped coordinates, speaker volume, microphone level, tap total, elapsed minutes and touch errors. Minus and plus adjust persisted volume. Record captures two seconds, Play replays the clip, Tone starts a test and Clear cancels or discards the clip.

The [UI renderer](../components/service/ui/designed_ui.c) reads the [diagnostic snapshot](../components/service/param/include/param_diag.h). The [front end](../components/logic/front-user/designer_front.c) sends `CORE_EVENT_NAVIGATE` with the destination from the tapped button. The [core FSM](../components/logic/core-fsm/README.md#page-transitions) owns the active page and validates transitions. Both screens use DIAGNOSTICS_STATE. The preview PNGs are reference images, and saving a page updates its JSON only.
