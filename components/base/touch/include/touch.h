#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int fingers, raw_x, raw_y, x, y;
} touch_point_t;

esp_err_t touch_init(void);
esp_err_t touch_set_enabled(bool enabled);
// Coordinates are valid for one finger. Disabled reads return no contact.
esp_err_t touch_read(touch_point_t *point);

#ifdef __cplusplus
}
#endif
