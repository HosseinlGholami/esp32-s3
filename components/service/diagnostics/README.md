# M1 diagnostics

[Hardware procedure](../../../0-docs/trd/m1-test.md) · [Entrypoint](../../../main/main.c) · [Hardware sampling](diagnostics.c) · [USB handler](../../../main/console.c) · [Touch logic](../ui/interaction.c) · [Audio worker](loopback.c)

The main task initializes [board](../board/README.md), renders the first frame and polls touch, USB and settings every 20 ms plus processing time. A separate worker handles capture, bounded gain, playback and tone measurement. The firmware option `CONFIG_ES3C28P_DIAGNOSTICS` selects this application.

The [front end](../../logic/front-user/README.md) and USB handler send actions to the [core FSM](../../logic/core-fsm/README.md). Only the core calls the diagnostic services.

## USB commands

Open the ESP-IDF monitor on the connected board. Type a line and press Enter. These commands read a value or change it. The registry rejects invalid changes and echoes a successful value.

```text
p device_name
p device_name=DESK 1
p spk_volume=65
p mic_muted=1
p mic_muted=0
p touch_on=1
p lcd_on=1
p btc_rise=350
```

Use the [parameter table](../param/README.md) for all keys and defaults. Names are case sensitive. Strings can include spaces. The diagnostic parser accepts up to 95 bytes per line. A single lowercase `t` at the beginning of a line immediately starts the tone test when idle and unmuted.

A saved device name appears on the LCD. Mute replaces the title with MIC MUTED, cancels capture, clears pending audio and blocks tone measurement. Setting `mic_muted=0` does not start recording. Backlight and touch enable are volatile. Reboot to regain access if both are disabled.

The console is for bench diagnostics. Keep it out of production builds that handle confidential data.
