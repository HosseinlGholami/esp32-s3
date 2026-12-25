#include "ota_draft.h"
#include "param.h"
#include <string.h>

static ota_draft_t draft;

esp_err_t ota_draft_begin(void)
{
    esp_err_t err = param_get_string(PARAM_OTA_URL, draft.url, sizeof(draft.url));
    if (err == ESP_OK)
        err = param_get_string(PARAM_OTA_SERVER, draft.server, sizeof(draft.server));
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

esp_err_t ota_draft_set_url(const char *text)
{
    return set_field(draft.url, sizeof(draft.url), text);
}

esp_err_t ota_draft_set_server(const char *text)
{
    return set_field(draft.server, sizeof(draft.server), text);
}

const ota_draft_t *ota_draft_get(void) { return &draft; }
ota_draft_t *ota_draft_mutable(void) { return &draft; }

void ota_draft_cancel(void)
{
    draft.dirty = false;
}

esp_err_t ota_draft_save(void)
{
    esp_err_t err = param_set_string(PARAM_OTA_URL, draft.url);
    if (err == ESP_OK)
        err = param_set_string(PARAM_OTA_SERVER, draft.server);
    if (err == ESP_OK)
        draft.dirty = false;
    return err;
}
