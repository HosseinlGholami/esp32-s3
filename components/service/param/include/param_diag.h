#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

// A coherent, RAM-only snapshot. Neither NVS nor the settings revision is touched.
enum { DIAG_TARGETS = 5, DIAG_TAPS_PER_TARGET = 3 };
typedef enum {
    AUDIO_UNAVAILABLE, AUDIO_IDLE, AUDIO_RECORDING, AUDIO_READY,
    AUDIO_PLAYING, AUDIO_FAILED, AUDIO_TESTING
} audio_state_t;
typedef struct {
    audio_state_t state;
    unsigned level;
} audio_view_t;

typedef struct {
    unsigned flash_mb, ram_mb;
    bool display_ok, touch_ok, codec_ok, settings_ok;
    uint8_t taps[DIAG_TARGETS];
    unsigned touch_errors, uptime_s;
    audio_view_t audio;
    // Mirrors wifi_service_state_t's values. Kept as a plain type, not that enum, so this
    // header has no dependency on the wifi component (param must not depend on wifi, since
    // wifi already depends on param for credentials).
    uint8_t wifi_state;
    uint8_t wifi_reason;
    int8_t wifi_rssi; // valid only when wifi_state == WIFI_SERVICE_CONNECTED (2)
    // Mirrors market_state_t's values (0 idle, 1 ok, 2 stale), same decoupling reason.
    uint8_t market_state;
    uint32_t gold_price, silver_price; // Toman per gram; valid when market_state != 0
    uint8_t chart[40];
    uint8_t chart_count;
} param_diag_t;

// The core owns publication. Readers receive a value copy.
void param_diag_publish(const param_diag_t *snapshot);
param_diag_t param_diag_read(void);
unsigned param_diag_total(const param_diag_t *snapshot);

#ifdef __cplusplus
}
#endif
