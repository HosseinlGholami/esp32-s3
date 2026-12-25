# Touch — FT6336G

[API](include/touch.h) · [Implementation](touch.c)

Use `PRIV_REQUIRES touch`. Call `touch_init()` once or use board initialization. The driver pulses reset on GPIO18 and attaches the touch device at I²C address 0x38. It polls the controller in a single transaction per sample.

```c
#include "touch.h"

esp_err_t poll_position(touch_point_t *point)
{
    return touch_read(point);
}
```

Inspect the result before using the point. Zero fingers indicates release or disabled input. One finger supplies `raw_x`, `raw_y`, `x` and `y`. Native portrait mapping is currently one-to-one. More than one finger invalidates a single-tap gesture. An out-of-panel coordinate returns `ESP_ERR_INVALID_RESPONSE`.

Keep polling and `touch_set_enabled()` in the UI task. Disable via `param_set_int8(PARAM_TOUCH_ENABLED, 0)` in integrated mode. Cancel any gesture in progress when changing input policy. Disabling input is volatile so reboot restores access. See the [M1 gesture implementation](../../service/ui/interaction.c) for release detection and drag rejection.
