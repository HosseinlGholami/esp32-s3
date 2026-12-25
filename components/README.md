# ES3C28P firmware components

[Project CMake](../CMakeLists.txt) registers three component directories. Put new components under the layer that owns their responsibilities. Use the component name in ESP-IDF dependencies, for example PRIV_REQUIRES param.

## base

Hardware drivers and storage. Keep this layer independent of services and application logic.

| Component | Purpose | Public header |
|---|---|---|
| [lcd](base/lcd/README.md) | RGB565 rectangles and backlight | [lcd.h](base/lcd/include/lcd.h) |
| [touch](base/touch/README.md) | Read the FT6336G and enable or disable input | [touch.h](base/touch/include/touch.h) |
| [mic](base/mic/README.md) | Start, read, stop and mute capture | [mic.h](base/mic/include/mic.h) |
| [speaker](base/speaker/README.md) | Playback, scaling and amplifier control | [speaker.h](base/speaker/include/speaker.h) |
| [board_hw](base/board_hw/README.md) | Shared I²C, codec, I²S and pin assignments | Internal driver dependency |
| [nvs_store](base/nvs_store/README.md) | Typed flash reads and committed writes | [nvs_store.h](base/nvs_store/include/nvs_store.h) |

## service

Reusable functionality built on the drivers. Board startup applies settings, param manages configuration and live snapshots, and ui draws controls and recognizes gestures.

| Component | Purpose | Public header |
|---|---|---|
| [board](service/board/README.md) | Initialization, per-device status and applying settings | [board.h](service/board/include/board.h) |
| [param](service/param/README.md) | Validated settings, callbacks and NVS | [param.h](service/param/include/param.h) |
| [diagnostics](service/diagnostics/README.md) | Hardware reports, loopback and tone measurement | [diagnostics.h](service/diagnostics/include/diagnostics.h) |
| [ui](service/ui/README.md) | Drawing, hit testing and gestures | [ui.h](service/ui/include/ui.h), [interaction.h](service/ui/include/interaction.h) |
| [wifi](service/wifi/README.md) | Station lifecycle, scan results, retries and time sync | [wifi_service.h](service/wifi/include/wifi_service.h) |
| [market](service/market/README.md) | HTTPS price and chart polling | [market_service.h](service/market/include/market_service.h) |

## logic

Application decisions and event routing. The [main task](../main/main.c) starts the FSM and front end and polls the USB adapter.

| Component | Purpose | Public header |
|---|---|---|
| [front-user](logic/front-user/README.md) | Screen updates and user action events | [front_user.h](logic/front-user/include/front_user.h) |
| [core-fsm](logic/core-fsm/README.md) | Application state, action handling and snapshot publication | [core_fsm.h](logic/core-fsm/include/core_fsm.h) |

## Conventions

- Declare dependencies in each component's CMakeLists.txt. For example, a consumer of the complete board adds `PRIV_REQUIRES board`. A parameter-only consumer needs `PRIV_REQUIRES param`.
- Startup is single-threaded. Devices are singletons for the lifetime of the firmware. Initialize before starting workers. Call APIs from task context. Check `esp_err_t` before using outputs.
- The display task owns LCD transfers and touch reads. The audio worker owns microphone and speaker sessions. The board owner calls `board_sync_controls()` on each UI iteration. Other tasks can request configuration changes via the typed setters.
- Drivers do not call the parameter store. The board layer translates settings into driver controls. Changes to PCM, pixels and touch events never write flash.

Run [M1 tests](../tests/m1/run.ps1) and [parameter tests](../tests/param/run.ps1) with host GCC, then build with Ctrl+Shift+B. The [hardware procedure](../0-docs/trd/m1-test.md) covers testing the assembled device.
