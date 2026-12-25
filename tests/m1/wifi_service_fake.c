// Host-test fake for the wifi component's public API. core_fsm.c always links against
// wifi_service.h; the real esp_wifi/esp_netif-backed wifi_radio.c cannot build outside
// the ESP-IDF toolchain, so this stands in for it in host tests, exactly like
// board_fixture.h fakes lcd_*/touch_*/diagnostics_* for the same reason.
#include "wifi_service.h"
#include <string.h>

unsigned wifi_connect_calls;
char wifi_last_ssid[33];
char wifi_last_password[64];
static wifi_service_status_t fake_status;

esp_err_t wifi_service_init(void) { return ESP_OK; }

esp_err_t wifi_service_connect(const char *ssid, const char *password)
{
    if (!ssid || !password)
        return ESP_ERR_INVALID_ARG;
    ++wifi_connect_calls;
    strncpy(wifi_last_ssid, ssid, sizeof(wifi_last_ssid) - 1);
    strncpy(wifi_last_password, password, sizeof(wifi_last_password) - 1);
    fake_status.state = WIFI_SERVICE_CONNECTING;
    ++fake_status.attempts;
    return ESP_OK;
}

esp_err_t wifi_service_disconnect(void)
{
    fake_status.state = WIFI_SERVICE_IDLE;
    return ESP_OK;
}

wifi_service_status_t wifi_service_status(void) { return fake_status; }

void wifi_service_poll(void) {}

static wifi_networks_t networks;
void wifi_service_scan(void)
{
    networks = (wifi_networks_t){.state = NETWORK_READY, .count = 6,
        .entries = {{"MiXeD", -46, true}, {"Guest", -50, false}, {"Net3", -55, true},
                    {"Net4", -58, true}, {"Net5", -60, true}, {"Guest-2", -70, false}}};
}
const wifi_networks_t *wifi_service_networks(void) { return &networks; }
