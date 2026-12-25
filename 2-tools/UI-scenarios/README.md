# UI Scenarios

Run `.\2-tools\UI-scenarios\start.ps1` from the repository root in PowerShell. The launcher creates a virtual environment, installs Flask and opens [the simulator](http://127.0.0.1:5056). Stop it with Ctrl+C.

The Flask route `/pages` reads the five [device pages](../../3-front-end/README.md) and the bitmap font. The browser runs a JavaScript model of navigation and drafts. Reload after saving layout changes. Use fictional credentials only.

1. Toggle Wi-Fi through OFF, CONNECTING, CONNECTED and FAILED and check Home.
2. Try the OK, STALE and IDLE market states. Open Settings and change the update interval.
3. Open Connection, scan, select a simulated network and try Cancel. Repeat with Save. Check the event log and return to Home.

The simulator runs independently of [UI Designer](../UI-designer/README.md). It cannot verify the physical touch panel, NVS writes, real access points or HTTPS. Keep [sim.js](static/sim.js) and [render.js](static/render.js) aligned with firmware when changing page order, field indices or event names.
