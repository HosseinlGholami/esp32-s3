# Board initialization and controls

[API](include/board.h) · [Hardware reference](../../../0-docs/readme.md)

`board_init()` starts the settings store, shared bus, speaker, microphone, LCD and touch controller. With Wi-Fi and market options enabled it also initializes the [station](../wifi/README.md) and [market worker](../market/README.md). Startup success indicates service availability. Check the subsequent IP and HTTPS logs for network readiness. Inspect each status field separately. An unavailable peripheral does not prevent the others from initializing. Subsequent calls return the original status. Reboot after correcting a startup fault.

```c
#include "board.h"

esp_err_t start_screen(void)
{
    board_status_t s = board_init();
    if (s.params != ESP_OK) return s.params;
    if (s.display != ESP_OK) return s.display;
    esp_err_t err = lcd_fill_rect(0, 0, LCD_W, LCD_H, 0x0000);
    if (err != ESP_OK) return err;
    err = param_set_int8(PARAM_LCD_BACKLIGHT, 1);
    return err == ESP_OK ? board_sync_controls() : err;
}
```

Call `board_sync_controls()` periodically from the owner task. It skips work when the revision has not changed. It applies microphone mute, speaker level, touch enable and backlight. A failed apply is retried on the next call. A successful setter confirms the stored preference. The owner checks the hardware result separately. Multiple setters do not form a transaction.

If NVS fails to open or validate, capture is muted and diagnostics do not start an audio worker. Check the boot log before investigating the drivers. There is no automatic flash erase.

Use direct driver setters for a standalone driver test. In the integrated application use parameters for shared settings, since the next synchronization reapplies their values.
