// Built only when CONFIG_ES3C28P_MARKET_DATA is disabled, matching wifi_service_stub.c's
// pattern: always register the component, swap the implementation.
#include "market_service.h"

esp_err_t market_service_init(void) { return ESP_ERR_NOT_SUPPORTED; }
market_status_t market_service_status(void) { return (market_status_t){0}; }
