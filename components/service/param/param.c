#include "param.h"
#include "storage.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include <stdatomic.h>
#include <string.h>

// The schema is immutable. Use a new storage name when changing a persisted type.
static const param_info_t schema[PARAM_COUNT] = {
    [PARAM_LCD_BACKLIGHT] = {"lcd_on", PARAM_TYPE_INT8, false, 0, 1, 1, {.i8 = 0}},
    [PARAM_TOUCH_ENABLED] = {"touch_on", PARAM_TYPE_INT8, false, 0, 1, 1, {.i8 = 1}},
    [PARAM_MIC_MUTED] = {"mic_muted", PARAM_TYPE_INT8, true, 0, 1, 1, {.i8 = 0}},
    [PARAM_SPEAKER_VOLUME] = {"spk_volume", PARAM_TYPE_INT16, true, 0, 100, 1, {.i16 = 100}},
    [PARAM_DEVICE_NAME] = {"device_name", PARAM_TYPE_STRING, true, 1, 12, 1, {.str = "ES3C28P"}},
    [PARAM_TIME_ZONE] = {"time_zone", PARAM_TYPE_STRING, true, 1, 63, 1, {.str = "Asia/Tehran"}},
    [PARAM_BTC_RISE_BPS] = {"btc_rise", PARAM_TYPE_INT32, true, 10, 5000, 10, {.i32 = 300}},
    [PARAM_GOLD_RISE_BPS] = {"gold_rise", PARAM_TYPE_INT32, true, 10, 5000, 10, {.i32 = 300}},
    [PARAM_WIFI_SSID] = {"wifi_ssid", PARAM_TYPE_STRING, true, 0, 32, 1, {.str = ""}},
    [PARAM_WIFI_PASSWORD] = {"wifi_pass", PARAM_TYPE_STRING, true, 0, 63, 1, {.str = ""}},
    [PARAM_OTA_URL] = {"ota_url", PARAM_TYPE_STRING, true, 0, 127, 1, {.str = ""}},
    [PARAM_OTA_SERVER] = {"ota_server", PARAM_TYPE_STRING, true, 0, 63, 1, {.str = ""}},
    [PARAM_MARKET_POLL_S] = {"poll_s", PARAM_TYPE_INT16, true, 15, 600, 15, {.i16 = 60}},
};

static ParamValue_u values[PARAM_COUNT];
static ParamChangeCallback_t callbacks[PARAM_COUNT];
static SemaphoreHandle_t lock;
static atomic_uint revision;

const param_info_t *param_info(ParamKey_e key)
{
    return (unsigned)key < PARAM_COUNT ? &schema[key] : NULL;
}

const char *param_get_name(ParamKey_e key)
{
    const param_info_t *info = param_info(key);
    return info ? info->name : NULL;
}

size_t param_count(void) { return PARAM_COUNT; }
uint32_t param_revision(void) { return atomic_load(&revision); }

static bool valid(const param_info_t *info, const ParamValue_u *value)
{
    int64_t n;
    switch (info->type) {
    case PARAM_TYPE_INT8:
        n = value->i8;
        break;
    case PARAM_TYPE_INT16:
        n = value->i16;
        break;
    case PARAM_TYPE_INT32:
        n = value->i32;
        break;
    case PARAM_TYPE_STRING:
        n = strnlen(value->str, sizeof(value->str));
        if (n == sizeof(value->str))
            return false;
        break;
    default:
        return false;
    }
    return n >= info->min && n <= info->max && (n - info->min) % info->step == 0;
}

esp_err_t param_init(void)
{
    if (lock)
        return ESP_OK;
    esp_err_t err = storage_open();
    if (err != ESP_OK)
        return err;

    for (size_t i = 0; i < PARAM_COUNT; i++) {
        const param_info_t *info = &schema[i];
        values[i] = info->initial;
        if (info->persist)
            err = storage_load(info, &values[i]);
        if (err == ESP_OK && !valid(info, &values[i]))
            err = ESP_ERR_INVALID_ARG;
        if (err != ESP_OK) {
            storage_close();
            return err;
        }
    }
    lock = xSemaphoreCreateMutex();
    if (!lock) {
        storage_close();
        return ESP_ERR_NO_MEM;
    }
    revision = 1;
    return ESP_OK;
}

esp_err_t param_set_callback(ParamKey_e key, ParamChangeCallback_t callback)
{
    if (!param_info(key))
        return ESP_ERR_INVALID_ARG;
    if (!lock)
        return ESP_ERR_INVALID_STATE;
    xSemaphoreTake(lock, portMAX_DELAY);
    callbacks[key] = callback;
    xSemaphoreGive(lock);
    return ESP_OK;
}

static esp_err_t read_value(ParamKey_e key, ParamType_e type, ParamValue_u *out)
{
    const param_info_t *info = param_info(key);
    if (!info || info->type != type)
        return ESP_ERR_INVALID_ARG;
    if (!lock)
        return ESP_ERR_INVALID_STATE;
    xSemaphoreTake(lock, portMAX_DELAY);
    *out = values[key];
    xSemaphoreGive(lock);
    return ESP_OK;
}

static bool equal(ParamType_e type, const ParamValue_u *a, const ParamValue_u *b)
{
    switch (type) {
    case PARAM_TYPE_INT8:
        return a->i8 == b->i8;
    case PARAM_TYPE_INT16:
        return a->i16 == b->i16;
    case PARAM_TYPE_INT32:
        return a->i32 == b->i32;
    case PARAM_TYPE_STRING:
        return strcmp(a->str, b->str) == 0;
    default:
        return false;
    }
}

static esp_err_t write_value(ParamKey_e key, ParamType_e type, ParamValue_u next)
{
    const param_info_t *info = param_info(key);
    if (!info || info->type != type || !valid(info, &next))
        return ESP_ERR_INVALID_ARG;
    if (!lock)
        return ESP_ERR_INVALID_STATE;

    xSemaphoreTake(lock, portMAX_DELAY);
    ParamValue_u before = values[key];
    if (equal(type, &before, &next)) {
        xSemaphoreGive(lock);
        return ESP_OK;
    }
    esp_err_t err = info->persist ? storage_save(info, &next) : ESP_OK;
    ParamChangeCallback_t notify = callbacks[key];
    if (err == ESP_OK) {
        values[key] = next;
        ++revision;
    }
    xSemaphoreGive(lock);
    if (err == ESP_OK && notify)
        notify(key, &before, &next, type);
    return err;
}

esp_err_t param_get_int8(ParamKey_e key, int8_t *out)
{
    if (!out)
        return ESP_ERR_INVALID_ARG;
    ParamValue_u v;
    esp_err_t err = read_value(key, PARAM_TYPE_INT8, &v);
    if (err == ESP_OK)
        *out = v.i8;
    return err;
}

esp_err_t param_get_int16(ParamKey_e key, int16_t *out)
{
    if (!out)
        return ESP_ERR_INVALID_ARG;
    ParamValue_u v;
    esp_err_t err = read_value(key, PARAM_TYPE_INT16, &v);
    if (err == ESP_OK)
        *out = v.i16;
    return err;
}

esp_err_t param_get_int32(ParamKey_e key, int32_t *out)
{
    if (!out)
        return ESP_ERR_INVALID_ARG;
    ParamValue_u v;
    esp_err_t err = read_value(key, PARAM_TYPE_INT32, &v);
    if (err == ESP_OK)
        *out = v.i32;
    return err;
}

esp_err_t param_get_string(ParamKey_e key, char *out, size_t capacity)
{
    if (!out)
        return ESP_ERR_INVALID_ARG;
    ParamValue_u v;
    esp_err_t err = read_value(key, PARAM_TYPE_STRING, &v);
    if (err != ESP_OK)
        return err;
    size_t size = strlen(v.str) + 1;
    if (size > capacity)
        return ESP_ERR_INVALID_SIZE;
    memcpy(out, v.str, size);
    return ESP_OK;
}

esp_err_t param_set_int8(ParamKey_e key, int8_t v)
{
    return write_value(key, PARAM_TYPE_INT8, (ParamValue_u){.i8 = v});
}
esp_err_t param_set_int16(ParamKey_e key, int16_t v)
{
    return write_value(key, PARAM_TYPE_INT16, (ParamValue_u){.i16 = v});
}
esp_err_t param_set_int32(ParamKey_e key, int32_t v)
{
    return write_value(key, PARAM_TYPE_INT32, (ParamValue_u){.i32 = v});
}
esp_err_t param_set_string(ParamKey_e key, const char *value)
{
    if (!value)
        return ESP_ERR_INVALID_ARG;
    ParamValue_u v = {0};
    size_t n = strnlen(value, sizeof(v.str));
    if (n >= sizeof(v.str))
        return ESP_ERR_INVALID_SIZE;
    memcpy(v.str, value, n + 1);
    return write_value(key, PARAM_TYPE_STRING, v);
}

esp_err_t param_reset(ParamKey_e key)
{
    const param_info_t *info = param_info(key);
    if (!info)
        return ESP_ERR_INVALID_ARG;
    return write_value(key, info->type, info->initial);
}

esp_err_t param_reset_all(void)
{
    for (size_t i = 0; i < PARAM_COUNT; ++i) {
        esp_err_t err = param_reset((ParamKey_e)i);
        if (err != ESP_OK)
            return err;
    }
    return ESP_OK;
}
