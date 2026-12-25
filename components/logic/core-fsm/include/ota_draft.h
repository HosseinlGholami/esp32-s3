#pragma once
#include "esp_err.h"
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif

enum { OTA_DRAFT_URL_CAP = 128, OTA_DRAFT_SERVER_CAP = 64 }; // includes the terminating NUL

typedef struct {
    char url[OTA_DRAFT_URL_CAP];
    char server[OTA_DRAFT_SERVER_CAP];
    bool dirty;
} ota_draft_t;

// Reloads the draft from the persisted params and clears dirty. Call on page entry.
esp_err_t ota_draft_begin(void);
esp_err_t ota_draft_set_url(const char *text);
esp_err_t ota_draft_set_server(const char *text);
const ota_draft_t *ota_draft_get(void);
// For the UI layer to bind a widget buffer directly to the draft's fields.
ota_draft_t *ota_draft_mutable(void);
// Discards in-RAM edits. Does not touch param or NVS.
void ota_draft_cancel(void);
// Validates both fields, then commits them through param_set_string. Unchanged on any
// failure. Has no connect/download side effect - persisting these fields doesn't
// trigger an update check.
esp_err_t ota_draft_save(void);

#ifdef __cplusplus
}
#endif
