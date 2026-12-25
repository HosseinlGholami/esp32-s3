// Host-test fake for the market component's public API, mirroring wifi_service_fake.c:
// core_fsm.c always links against market_service.h, but the real HTTPS-backed
// market_http.c/market_service.c cannot build outside the ESP-IDF toolchain.
#include "market_service.h"

esp_err_t market_service_init(void) { return ESP_OK; }
market_status_t market_service_status(void) { return (market_status_t){0}; }
