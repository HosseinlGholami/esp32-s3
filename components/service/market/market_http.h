#pragma once
// Internal seam between market_service.c's task/state and the real esp_http_client
// call, mirroring wifi_radio.h. A host test links a fake implementation instead.
#include "esp_err.h"
#include <stddef.h>

// Performs a blocking HTTPS GET of `url`, writing up to cap-1 bytes of the response
// body into `out` (NUL-terminated) and returning ESP_OK, or a failure code. Safe to
// call from a dedicated task (blocks that task only).
esp_err_t market_http_get(const char *url, char *out, size_t cap);
