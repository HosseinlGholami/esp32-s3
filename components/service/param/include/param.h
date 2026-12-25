#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

// IDs are process-local. NVS names in the schema are the storage contract.
typedef enum {
    PARAM_LCD_BACKLIGHT,
    PARAM_TOUCH_ENABLED,
    PARAM_MIC_MUTED,
    PARAM_SPEAKER_VOLUME,
    PARAM_DEVICE_NAME,
    PARAM_TIME_ZONE,
    PARAM_BTC_RISE_BPS,
    PARAM_GOLD_RISE_BPS,
    PARAM_WIFI_SSID,
    PARAM_WIFI_PASSWORD,
    PARAM_OTA_URL,
    PARAM_OTA_SERVER,
    PARAM_MARKET_POLL_S,
    PARAM_COUNT
} ParamKey_e;

typedef enum { PARAM_TYPE_INT8, PARAM_TYPE_INT16, PARAM_TYPE_INT32, PARAM_TYPE_STRING } ParamType_e;

enum { PARAM_STRING_CAPACITY = 128 }; // includes the terminating NUL

typedef union {
    int8_t i8;
    int16_t i16;
    int32_t i32;
    char str[PARAM_STRING_CAPACITY];
} ParamValue_u;

typedef struct {
    const char *name;
    ParamType_e type;
    bool persist;
    int32_t min, max, step; // byte lengths for strings
    ParamValue_u initial;
} param_info_t;

// Snapshots expire when the function returns. No registry lock is held.
typedef void (*ParamChangeCallback_t)(ParamKey_e key, const ParamValue_u *before,
                                      const ParamValue_u *after, ParamType_e type);

// Initialize once during startup, before other tasks access this component.
esp_err_t param_init(void);
const param_info_t *param_info(ParamKey_e key);
const char *param_get_name(ParamKey_e key);
size_t param_count(void);
uint32_t param_revision(void);
esp_err_t param_set_callback(ParamKey_e key, ParamChangeCallback_t callback);

esp_err_t param_get_int8(ParamKey_e key, int8_t *out);
esp_err_t param_get_int16(ParamKey_e key, int16_t *out);
esp_err_t param_get_int32(ParamKey_e key, int32_t *out);
esp_err_t param_get_string(ParamKey_e key, char *out, size_t capacity);
esp_err_t param_set_int8(ParamKey_e key, int8_t value);
esp_err_t param_set_int16(ParamKey_e key, int16_t value);
esp_err_t param_set_int32(ParamKey_e key, int32_t value);
esp_err_t param_set_string(ParamKey_e key, const char *value);
esp_err_t param_reset(ParamKey_e key);
// Per-key commits. Stops at the first failed reset.
esp_err_t param_reset_all(void);

#ifdef __cplusplus
}
#endif
