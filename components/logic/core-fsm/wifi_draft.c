#include "wifi_draft.h"
#include "param.h"
#include <string.h>

static wifi_draft_t draft;

static esp_err_t load_field(ParamKey_e key, char *out, size_t cap)
{
    return param_get_string(key, out, cap);
}

esp_err_t wifi_draft_begin(void)
{
    esp_err_t err = load_field(PARAM_WIFI_SSID, draft.ssid, sizeof(draft.ssid));
    if (err == ESP_OK)
        err = load_field(PARAM_WIFI_PASSWORD, draft.password, sizeof(draft.password));
    if (err == ESP_OK)
        draft.dirty = false;
    return err;
}

static esp_err_t set_field(char *field, size_t cap, const char *text)
{
    if (!text)
        return ESP_ERR_INVALID_ARG;
    size_t n = strnlen(text, cap);
    if (n >= cap)
        return ESP_ERR_INVALID_SIZE;
    memcpy(field, text, n + 1);
    draft.dirty = true;
    return ESP_OK;
}

esp_err_t wifi_draft_set_ssid(const char *text)
{
    return set_field(draft.ssid, sizeof(draft.ssid), text);
}

esp_err_t wifi_draft_set_password(const char *text)
{
    return set_field(draft.password, sizeof(draft.password), text);
}

const wifi_draft_t *wifi_draft_get(void) { return &draft; }
wifi_draft_t *wifi_draft_mutable(void) { return &draft; }

void wifi_draft_cancel(void)
{
    draft.dirty = false;
}

esp_err_t wifi_draft_save(void)
{
    esp_err_t err = param_set_string(PARAM_WIFI_SSID, draft.ssid);
    if (err == ESP_OK)
        err = param_set_string(PARAM_WIFI_PASSWORD, draft.password);
    if (err == ESP_OK)
        draft.dirty = false;
    return err;
}
