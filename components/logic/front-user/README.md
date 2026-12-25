# Front user interface

[Public API](include/front_user.h) · [Polling](front_user.c) · [Hit testing](../../service/ui/interaction.c) · [Drawing](../../service/ui/ui.c) · [Events](../core-fsm/README.md)

![240 by 320 diagnostic screen with simulated readings](../../../0-docs/trd/m1-screen.png)

Use `PRIV_REQUIRES front-user`. The [main task](../../../main/main.c) calls `front_user_init()` after core initialization and `front_user_poll()` after each core tick. Keep all LCD transfers and touch reads on that task.

## Generated screens

Enable **Use UI Designer screens** to build [designer_front.c](designer_front.c) in place of the default front end. It registers the layout's page count with the core and requests the backlight through a settings event. A navigation tap from the [UI service](../../service/ui/README.md) becomes `CORE_EVENT_NAVIGATE` with the requested page. The front end calls `designed_ui_show(core_fsm_page())` to display the core's selection. See [UI Designer](../../../2-tools/UI-designer/README.md) for generation and build instructions. The following sections describe the default M1 screen.

## What appears on the LCD

The UI reads device name, microphone mute, speaker volume, backlight and touch enable from [param](../../service/param/README.md) when the settings revision changes. The [live snapshot](../../service/param/include/param_diag.h) supplies memory sizes, peripheral status, taps, uptime, errors, audio phase and meter level. Raw and mapped coordinates are local feedback from the touch controller. Drawing uses RGB565 rectangles and a limited uppercase font.

## Touch actions

| Control | Event sent to the core |
|---|---|
| Targets 1–5 | TARGET with a zero-based index |
| Minus and plus | VOLUME_DOWN or VOLUME_UP |
| RECORD or PLAY | RECORD when idle or PLAY when a clip is ready |
| TONE | TONE when idle and unmuted |
| CLEAR | CLEAR to discard or cancel audio |

A single finger selects a control on contact and activates it on release. Motion over 12 pixels on either axis, extra fingers and read errors cancel a tap. A finger held at boot or across an input policy change must lift before the next tap. An audio phase change cancels a held audio selection so that an expired clip cannot turn Play into Record.

A failed LCD transfer shuts off the backlight and sends DISPLAY_ERROR. A failed touch read sends TOUCH_ERROR. If settings fail to initialize, the screen shows NVS ERROR and hardware audio tests remain unavailable.

Run [host tests](../../../tests/m1/run.ps1) to exercise the screen and input path. Physical checks are in the [M1 procedure](../../../0-docs/trd/m1-test.md).

## Generated interface

[designer_front.c](designer_front.c) registers page count and binds the Wi-Fi scan snapshot and editable Wi-Fi and OTA buffers. Each poll synchronizes the displayed page with the core and dispatches navigation, field, scan, selection and rate events. The picker supplies a row index. The [core](../core-fsm/README.md) validates selections and owns persistence and connection requests.
