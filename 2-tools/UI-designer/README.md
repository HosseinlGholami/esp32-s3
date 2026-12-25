# UI Designer for ES3C28P

Design 240 × 320 portrait screens in a local Flask app and generate the C layout for the [UI service](../../components/service/ui/README.md). The editor uses the board's RGB565 color format and a bitmap font based on the [diagnostic UI](../../components/service/ui/ui.c). Its only runtime dependency outside Python is Flask and its dependencies.

![UI Designer with the example market dashboard](designer.png)

## Start on Windows

Run this from the project root using Python 3.12 and PowerShell.

```powershell
.\2-tools\UI-designer\start.ps1
```

The launcher prepares a local virtual environment, installs the pinned Flask version and opens [UI Designer](http://127.0.0.1:5055). If Flask is already installed, you can also run `python .\2-tools\UI-designer\app.py --open`. Use Ctrl+C in the server terminal to stop it. The server listens only on loopback. Keep the port and browser profile consistent to access autosaved work.

## Edit the device pages

With Flask running, open [Home](http://127.0.0.1:5055/?page=home) or [Diagnostics](http://127.0.0.1:5055/?page=dianogstic), or choose **Open device pages** in the project menu. The screen selector switches between these linked designs. Use **Save page** for each edited screen. Ctrl+S outside an input saves the current device page. **Generate C** reads all five saved files. See the [page guide](../../3-front-end/README.md) for the controls and source paths.

## First standalone design

1. Open **Market monitor** in the top bar. Choose **New project** for an empty canvas or explore the example. The example prices, time and chart are illustrative static data.
2. Drag a widget from the palette or click to add it in the middle. Drag the lower-right handle to resize. Use the arrow keys to nudge by one pixel or Shift and an arrow to move ten. The grid button enables four-pixel snapping while dragging.
3. Select a layer to edit its position, size, colors and content. Use the layer arrows to change stacking order. The topmost widget under a tap receives it, so an overlapping label can cover a button. Set the button's own caption when possible.
4. Click the dotted workspace to edit the screen name or background. Use the plus next to the screen list to create another screen. A button's **On tap** property can open a screen or dispatch one of the existing [core events](../../components/logic/core-fsm/include/core_fsm.h).
5. Choose **Preview** to try navigation and simulated actions. In the example, select **Audio**, then minus to change the simulated volume from 100 to 95. Press Escape to return. Preview never opens a serial port.
6. Use **Save JSON** or Ctrl+S for a portable file. Use **Open JSON** to reload it. Browser storage holds one autosaved project. Ctrl+Z and Ctrl+Y undo and redo changes. Ctrl+D duplicates and Delete removes a widget.

## Generate and build

1. Click **Generate C**. The local Flask server writes [layout.c](../../components/service/ui/generated/layout.c) and [design.json](../../components/service/ui/generated/design.json) into `components/service/ui/generated/`. Each successful generation replaces these two files. Keep them together in Git. For a separate copy, **Download ZIP** in the project menu downloads both files without changing the workspace.
2. Open **Open JSON** and select the generated design to resume editing on a different browser. The browser's autosave is independent of the last generated files. Changes reach firmware only after you generate and rebuild.
3. In an activated ESP-IDF shell at the repository root, run `idf.py menuconfig`. Under **ES3C28P**, keep **Run M1 peripheral diagnostics at boot** enabled and select **Use UI Designer screens** (`CONFIG_ES3C28P_DESIGNED_UI`). Enable Wi-Fi settings and live gold/silver prices for the connected dashboard. Save and run `idf.py build`. Clear the second option to return to the default M1 test screen.
4. Flash the resulting firmware when ready. The designer never builds or flashes the board automatically.

The [service renderer](../../components/service/ui/designed_ui.c) interprets the generated layout, reads parameters and reports button destinations. The [core FSM](../../components/logic/core-fsm/README.md#page-transitions) processes navigation events and selects the page. Browser preview simulates navigation locally. The [front-user adapter](../../components/logic/front-user/designer_front.c) maps touch actions to core events. Both screen modes use the existing main task and diagnostics state. No manual CMake or main.c edits are needed.

## Scope and verification

- The editor supports 16 screens, 80 widgets per screen and 512 KiB per JSON request. Text uses uppercase Latin letters, digits and the punctuation in [font.json](static/font.json). Labels are single-line and clip at the widget boundary.
- A parameter binding replaces the sample text with a typed registry value on the board. The renderer refreshes on settings revision changes. Thresholds appear in raw basis points. A bar can track speaker volume or microphone level. Charts use 2–64 fixed values from 0 to 100. Firmware replaces the Home chart and price bindings with live data when [market polling](../../components/service/market/README.md) is enabled. Use [UI Scenarios](../UI-scenarios/README.md) for simulated network and market states.
- Navigation changes the displayed page. The application remains in DIAGNOSTICS_STATE. Audio buttons use the existing core and its mute and readiness checks. The Diagnostics page uses explicit diagnostic bindings and touch events.
- Run `python -m unittest -v` in this directory to test validation, color conversion, bindings and export. The example was also exercised in Chrome and linked in a temporary ESP-IDF 6.1.1 project. Physical LCD and touch verification of the export is pending.
