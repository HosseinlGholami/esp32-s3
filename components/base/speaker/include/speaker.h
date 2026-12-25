#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include "esp_err.h"
#include "audio_format.h"
#ifdef __cplusplus
extern "C" {
#endif

esp_err_t speaker_init(void);
esp_err_t speaker_set_volume(unsigned percent);
esp_err_t speaker_start(void);
// Queue exactly one mono block. count is measured in int16_t samples.
esp_err_t speaker_write(const int16_t *samples, size_t count);
// Mutes immediately. Allow queued audio to drain before a normal stop.
esp_err_t speaker_stop(void);

#ifdef __cplusplus
}
#endif
