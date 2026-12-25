#pragma once
#include "esp_err.h"
#include "param_wifi.h"
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    UI_NONE,
    UI_NAVIGATE,
    UI_TARGET_1,
    UI_TARGET_2,
    UI_TARGET_3,
    UI_TARGET_4,
    UI_TARGET_5,
    UI_AUDIO,
    UI_RECORD,
    UI_PLAY,
    UI_CLEAR,
    UI_TONE,
    UI_VOLUME_DOWN,
    UI_VOLUME_UP,
    UI_DISPLAY_ERROR,
    UI_TOUCH_ERROR,
    UI_WIFI_SCAN,
    UI_WIFI_SELECT,
    UI_WIFI_FIELD,  // a text field finished editing; *destination carries which ParamKey_e
    UI_WIFI_SAVE,   // Save tapped on the Connection page
    UI_WIFI_CANCEL, // Cancel tapped on the Connection page
    UI_OTA_FIELD,   // an OTA text field finished editing; *destination carries which ParamKey_e
    UI_RATE_DOWN,   // decrease the price poll interval, tapped on the Update Rate page
    UI_RATE_UP,     // increase the price poll interval, tapped on the Update Rate page
} ui_action_t;

// The owner supplies the approved page. Poll only reports a requested destination.
unsigned designed_ui_page_count(void);
esp_err_t designed_ui_show(unsigned page);
ui_action_t designed_ui_poll(unsigned *destination);
// Valid only after designed_ui_poll returns UI_WIFI_FIELD or UI_OTA_FIELD, until the
// next poll.
const char *designed_ui_wifi_text(void);
// Binds the Connection page's SSID/password placeholder widgets to live, caller-owned
// buffers (the Wi-Fi draft), so this service has no direct dependency on the logic-layer
// draft module. Call once after init; safe to call before the Connection page exists.
void designed_ui_bind_networks(const wifi_networks_t *snapshot);
void designed_ui_bind_wifi_fields(char *ssid, size_t ssid_cap, char *password, size_t password_cap);
// Same as above, for the Connection page's OTA URL/server fields (the OTA draft).
void designed_ui_bind_ota_fields(char *url, size_t url_cap, char *server, size_t server_cap);

#ifdef __cplusplus
}
#endif
