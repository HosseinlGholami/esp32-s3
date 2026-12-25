#pragma once
// Pure parsing helpers, no esp_http_client dependency, so these are host-testable.
#include "market_service.h"
#include <stddef.h>

// Parses {"gold18":{"price":N,...},"silver999":{"price":N,...}} (field order and
// extra fields don't matter). Returns false if either price is missing.
bool market_parse_prices(const char *json, size_t len, uint32_t *gold, uint32_t *silver);

// Parses {"buckets":[{"date_time":"...","price":N}, ...]} into up to `cap` normalized
// (0-100) points. Returns the number of points written.
uint8_t market_parse_chart(const char *json, size_t len, uint8_t *out, uint8_t cap);
