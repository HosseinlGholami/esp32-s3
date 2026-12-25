#pragma once
// Internal seam between wifi_service.c's state machine and the real esp_wifi/esp_netif
// calls. A host test links a fake implementation of this header instead, the same way
// tests/m1/board_fixture.h fakes lcd_*/touch_*/diagnostics_* today.
#include "esp_err.h"
#include "param_wifi.h"
#include <stdbool.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef enum { RADIO_NONE, RADIO_GOT_IP, RADIO_DISCONNECTED, RADIO_STOPPED } radio_event_t;
typedef void (*wifi_radio_event_cb_t)(radio_event_t event, int8_t rssi, uint8_t reason);

esp_err_t wifi_radio_init(wifi_radio_event_cb_t callback);
esp_err_t wifi_radio_start_connect(const char *ssid, const char *password);
esp_err_t wifi_radio_scan_start(void);
void wifi_radio_scan_poll(wifi_networks_t *out, bool timed_out);
esp_err_t wifi_radio_stop(void);
esp_err_t wifi_radio_restart(void);

#ifdef __cplusplus
}
#endif
