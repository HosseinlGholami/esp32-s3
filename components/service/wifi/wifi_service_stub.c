// Built only when CONFIG_ES3C28P_WIFI_SETTINGS is disabled, so the component still
// registers (matching the ui/front-user CMakeLists.txt pattern: always register, swap
// sources) without requiring esp_wifi/esp_netif/esp_event to be linked.
#include "wifi_service.h"

esp_err_t wifi_service_init(void) { return ESP_ERR_NOT_SUPPORTED; }
esp_err_t wifi_service_connect(const char *ssid, const char *password)
{
    (void)ssid;
    (void)password;
    return ESP_ERR_NOT_SUPPORTED;
}
esp_err_t wifi_service_disconnect(void) { return ESP_ERR_NOT_SUPPORTED; }
wifi_service_status_t wifi_service_status(void) { return (wifi_service_status_t){0}; }

void wifi_service_poll(void) {}

static wifi_networks_t networks = {.state = NETWORK_ERROR};
void wifi_service_scan(void) {}
const wifi_networks_t *wifi_service_networks(void) { return &networks; }
