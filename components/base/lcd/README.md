# LCD — ILI9341V

[API](include/lcd.h) · [Implementation](lcd.c)

Use `PRIV_REQUIRES lcd`. The board initializes the panel for you. Standalone code can call `lcd_init()` directly. One task owns all drawing. SPI2 runs at 20 MHz. The panel reset is shared with the CPU, so initialization uses software reset.

```c
#include "lcd.h"

esp_err_t show_red_patch(void)
{
    esp_err_t err = lcd_init();
    if (err == ESP_OK) err = lcd_fill_rect(0, 0, LCD_W, LCD_H, 0x0000);
    if (err == ESP_OK) err = lcd_fill_rect(8, 8, 48, 48, 0xf800);
    if (err == ESP_OK) err = lcd_set_backlight(true);
    return err;
}
```

Coordinates start at the upper left of the 240 × 320 portrait area. The last pixel is (239,319). Width and height are lengths. Invalid or partially off-screen rectangles return `ESP_ERR_INVALID_ARG`. Nothing is clipped.

`lcd_draw_rect(x, y, w, h, pixels)` reads exactly w × h contiguous host-order RGB565 values in row-major order. The driver swaps bytes internally. The caller can reuse the buffer on return. A DMA strip holds eight rows. Draw the first frame before enabling the backlight.

For the integrated application use `param_set_int8(PARAM_LCD_BACKLIGHT, 1)` and the board synchronization loop. SPI success does not confirm the panel shows an image. Verify border, colors and rotation visually.
