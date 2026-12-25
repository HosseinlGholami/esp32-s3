#pragma once
#include "esp_err.h"
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif

enum { WIFI_DRAFT_SSID_CAP = 33, WIFI_DRAFT_PASSWORD_CAP = 64 }; // includes the terminating NUL

typedef struct {
    char ssid[WIFI_DRAFT_SSID_CAP];
    char password[WIFI_DRAFT_PASSWORD_CAP];
    bool dirty;
} wifi_draft_t;

// Reloads the draft from the persisted params and clears dirty. Call on settings-page entry.
esp_err_t wifi_draft_begin(void);
esp_err_t wifi_draft_set_ssid(const char *text);
esp_err_t wifi_draft_set_password(const char *text);
const wifi_draft_t *wifi_draft_get(void);
// For the UI layer to bind a widget buffer directly to the draft's fields.
wifi_draft_t *wifi_draft_mutable(void);
// Discards in-RAM edits. Does not touch param or NVS.
void wifi_draft_cancel(void);
// Validates both fields, then commits them through param_set_string. Unchanged on any failure.
esp_err_t wifi_draft_save(void);

#ifdef __cplusplus
}
#endif
