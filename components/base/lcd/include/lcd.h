#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include "esp_err.h"
#include "panel_geometry.h"

#ifdef __cplusplus
extern "C" {
#endif

enum { LCD_W = PANEL_WIDTH, LCD_H = PANEL_HEIGHT };
// Initialize once with the backlight off. Use one display owner task.
esp_err_t lcd_init(void);
esp_err_t lcd_set_backlight(bool on);
esp_err_t lcd_fill_rect(int x, int y, int width, int height, uint16_t rgb565);
// Synchronous. pixels must contain width * height host-order RGB565 values.
esp_err_t lcd_draw_rect(int x, int y, int width, int height, const uint16_t *pixels);

#ifdef __cplusplus
}
#endif
