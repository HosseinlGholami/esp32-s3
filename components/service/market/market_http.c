#include "market_http.h"
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include <string.h>
#include "esp_log.h"

typedef struct { char *out; size_t cap; size_t used; } capture_t;

static esp_err_t on_event(esp_http_client_event_t *evt)
{
    if (evt->event_id != HTTP_EVENT_ON_DATA)
        return ESP_OK;
    capture_t *cap = evt->user_data;
    size_t room = cap->cap - 1 - cap->used;
    size_t n = (size_t)evt->data_len < room ? (size_t)evt->data_len : room;
    if (n) {
        memcpy(cap->out + cap->used, evt->data, n);
        cap->used += n;
    }
    return ESP_OK;
}

esp_err_t market_http_get(const char *url, char *out, size_t cap)
{
    if (!url || !out || !cap)
        return ESP_ERR_INVALID_ARG;
    capture_t capture = {.out = out, .cap = cap, .used = 0};
    out[0] = 0;
    esp_http_client_config_t config = {
        .url = url,
        .method = HTTP_METHOD_GET,
        .timeout_ms = 8000,
        .crt_bundle_attach = esp_crt_bundle_attach,
        .event_handler = on_event,
        .user_data = &capture,
    };
    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (!client)
        return ESP_FAIL;
    esp_err_t err = esp_http_client_perform(client);
    if (err == ESP_OK) {
        int status = esp_http_client_get_status_code(client);
        ESP_LOGI("market", "HTTPS response status=%d, captured=%u bytes", status, (unsigned)capture.used);
        if (status < 200 || status >= 300)
            err = ESP_FAIL;
    } else {
        ESP_LOGW("market", "HTTPS request failed: %s", esp_err_to_name(err));
    }
    esp_http_client_cleanup(client);
    out[capture.used] = 0;
    return err;
}
