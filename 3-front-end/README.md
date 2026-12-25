# Device screens

The editor and simulator load these screens in firmware order. The `settings` folder is an earlier layout outside this list.

| Index | Source | Behavior |
|---|---|---|
| 0 | [Home](home/page.json) | Live prices and gold chart. Swipe left for Settings. |
| 1 | [Settings](settings-menu/page.json) | Open a settings page or return Home. |
| 2 | [Connection](connection/page.json) | Scan, choose an SSID, enter the password and save. OTA fields are stored for future use. |
| 3 | [Update Rate](update-rate/page.json) | Change the price interval in 15-second steps. |
| 4 | [Diagnostics](dianogstic/page.json) | Test hardware and return to Settings. |

The following previews show the earlier two-screen design.

| Home | Diagnostics |
|---|---|
| ![Home with sample values](home/preview.png) | ![Diagnostics in the editor](dianogstic/preview.png) |
| [Open Home](http://127.0.0.1:5055/?page=home) · [Source](home/page.json) | [Open Diagnostics](http://127.0.0.1:5055/?page=dianogstic) · [Source](dianogstic/page.json) |

## Edit a page

1. Start [UI Designer](../2-tools/UI-designer/README.md) from the project root using `.\2-tools\UI-designer\start.ps1`. Leave the terminal running.
2. Double-click **Open in UI Designer.url** in either folder, follow a link above, or select **Open device pages** from the editor's project menu. **Open JSON** also accepts either `page.json`. All five pages load together.
3. Pick a screen in the toolbar. Drag widgets, resize them or edit their properties. Use **Preview** for button links and [UI Scenarios](../2-tools/UI-scenarios/README.md) for swipe and keyboard flows. Preview simulates hardware locally. Press Escape to return.
4. Click **Save page** or press Ctrl+S outside a text field. This writes only the selected source page. Save each changed page before closing the editor. The project menu's **Save JSON** downloads a separate copy of the complete design.
5. Click **Generate C** to combine the five saved pages into [layout.c](../components/service/ui/generated/layout.c) and [design.json](../components/service/ui/generated/design.json). Follow the [build instructions](../2-tools/UI-designer/README.md#generate-and-build) to select these screens on the device. The default firmware still uses the original M1 screen.

## Screen behavior

**Home** is screen 0. For live prices, enable the [market service](../components/service/market/README.md). See the [Wi-Fi guide](../components/service/wifi/README.md) for onboarding. The source folder retains the spelling `dianogstic` used in the project.

**Diagnostics** provides five numbered targets. Tap each three times to complete 15 taps. A short mark appears for every accepted tap. The screen displays color bars, memory, touch and codec status, raw and mapped coordinates, speaker volume, microphone level, tap total, elapsed minutes and touch errors. Minus and plus adjust persisted volume. Record captures two seconds, Play replays the clip, Tone starts a test and Clear cancels or discards the clip.

The [UI renderer](../components/service/ui/designed_ui.c) reads the [diagnostic snapshot](../components/service/param/include/param_diag.h). The [front end](../components/logic/front-user/designer_front.c) sends `CORE_EVENT_NAVIGATE` with the destination from the tapped button. The [core FSM](../components/logic/core-fsm/README.md#page-transitions) owns the active page and validates transitions. All five screens use DIAGNOSTICS_STATE. The preview PNGs are reference images, and saving a page updates its JSON only.

## Layout constraints

Keep the zero-based Home chart at widget 5. On Connection, placeholders 4, 6, 8 and 10 become SSID, password, OTA URL and OTA server fields. The Scan button uses `WIFI_SCAN`. Home and Connection each copy up to 16 widgets into runtime overlays. If you reorder widgets, update [designed_ui.c](../components/service/ui/designed_ui.c), [the browser simulator](../2-tools/UI-scenarios/static/sim.js) and [the touch tests](../tests/m1/wifi_settings_test.c) together.
