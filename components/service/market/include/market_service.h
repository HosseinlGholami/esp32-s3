#pragma once
#include "esp_err.h"
#include <stdbool.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

enum { MARKET_CHART_POINTS = 40 };

typedef enum {
    MARKET_IDLE,      // never fetched, e.g. Wi-Fi not connected yet
    MARKET_OK,        // last fetch succeeded, price/chart below are valid
    MARKET_STALE,     // a previous fetch succeeded but the latest attempt failed
} market_state_t;

typedef struct {
    market_state_t state;
    uint32_t gold_price;   // Toman per gram, 18k
    uint32_t silver_price; // Toman per gram, 999
    uint8_t chart[MARKET_CHART_POINTS]; // gold price, normalized 0-100 for the chart widget
    uint8_t chart_count;
    uint32_t updated_s;    // uptime seconds at last successful fetch
} market_status_t;

// Call once from board_init(); starts the periodic fetch task. The task waits for
// Wi-Fi to report connected (via wifi_service_status()) before making any request.
esp_err_t market_service_init(void);
market_status_t market_service_status(void);

#ifdef __cplusplus
}
#endif
