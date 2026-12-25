#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include "esp_err.h"
#include "audio_format.h"
#ifdef __cplusplus
extern "C" {
#endif

esp_err_t mic_init(void);
esp_err_t mic_set_muted(bool muted);
bool mic_is_muted(void);
esp_err_t mic_start(void);
// Capture one 20 ms mono block. capacity is measured in int16_t samples.
esp_err_t mic_read(int16_t *samples, size_t capacity);
esp_err_t mic_stop(void);

#ifdef __cplusplus
}
#endif
