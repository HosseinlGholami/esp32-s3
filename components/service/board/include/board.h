#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include "esp_err.h"
#include "lcd.h"
#include "touch.h"
#include "mic.h"
#include "speaker.h"
#include "param.h"
#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    esp_err_t params, bus, display, touch, mic, speaker, wifi, market;
} board_status_t;

// Call once on the peripheral owner task. Each field reports an independent result.
board_status_t board_init(void);
// Call from the same task after settings changes or periodically in the UI loop.
esp_err_t board_sync_controls(void);

#ifdef __cplusplus
}
#endif
