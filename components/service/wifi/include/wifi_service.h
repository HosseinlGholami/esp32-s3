#pragma once
#include "esp_err.h"
#include "param_wifi.h"
#include <stdbool.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    WIFI_SERVICE_IDLE,
    WIFI_SERVICE_CONNECTING,
    WIFI_SERVICE_CONNECTED,
    WIFI_SERVICE_FAILED,
} wifi_service_state_t;

typedef struct {
    wifi_service_state_t state;
    uint8_t reason; // last STA disconnect reason while failed, zero for local errors
    int8_t rssi;      // valid only when state == WIFI_SERVICE_CONNECTED
    uint32_t attempts; // lifetime connect attempts
} wifi_service_status_t;

// Call once from board_init(). Brings up esp_netif/the event loop/esp_wifi in STA mode.
// Loads saved parameters and requests a connection if an SSID is configured.
esp_err_t wifi_service_init(void);
// A repeat of the same active credentials is a no-op.
esp_err_t wifi_service_connect(const char *ssid, const char *password);
esp_err_t wifi_service_disconnect(void);
// Call from the same owner task as connect/disconnect, once per core tick.
void wifi_service_poll(void);
wifi_service_status_t wifi_service_status(void);

#ifdef __cplusplus
}
#endif

// Owner task only. The snapshot address remains stable across refreshes.
void wifi_service_scan(void);
const wifi_networks_t *wifi_service_networks(void);
