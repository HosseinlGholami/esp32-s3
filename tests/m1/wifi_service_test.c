// Real Wi-Fi service, deterministic clock, parameter store and station events.
#include "wifi_service.h"
#include "wifi_radio.h"
#include "param.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static int64_t now;
static wifi_radio_event_cb_t report;
static unsigned starts, stops, restarts, checks;
static char last[33];

int64_t esp_timer_get_time(void) { return now; }
esp_err_t param_get_string(ParamKey_e key, char *out, size_t cap)
{
    const char *s = key == PARAM_WIFI_SSID ? "MiXeD" : "test-only";
    assert(cap > strlen(s));
    strcpy(out, s);
    return ESP_OK;
}
esp_err_t wifi_radio_init(wifi_radio_event_cb_t cb)
{
    report = cb;
    return ESP_OK;
}
esp_err_t wifi_radio_start_connect(const char *ssid, const char *password)
{
    assert(stops == restarts);
    assert(!strcmp(password, "test-only"));
    strcpy(last, ssid);
    starts++;
    return ESP_OK;
}
static bool finish_scan = true;
esp_err_t wifi_radio_scan_start(void)
{
    ++checks;
    return ESP_OK;
}
void wifi_radio_scan_poll(wifi_networks_t *out, bool timed_out)
{
    if (finish_scan || timed_out)
        out->state = timed_out ? NETWORK_ERROR : NETWORK_READY;
}
esp_err_t wifi_radio_stop(void)
{
    stops++;
    return ESP_OK;
}
esp_err_t wifi_radio_restart(void)
{
    restarts++;
    return ESP_OK;
}
static void emit(radio_event_t event, uint8_t reason)
{
    report(event, -58, reason);
    wifi_service_poll();
}

int main(void)
{
    assert(wifi_service_init() == ESP_OK);
    assert(starts == 1 && !strcmp(last, "MiXeD"));
    assert(wifi_service_connect("MiXeD", "test-only") == ESP_OK);
    assert(starts == 1 && !stops);
    assert(wifi_service_connect("network2", "test-only") == ESP_OK);
    assert(wifi_service_connect("network3", "test-only") == ESP_OK);
    emit(RADIO_DISCONNECTED, 8);
    assert(starts == 1 && stops == 1);
    emit(RADIO_STOPPED, 0);
    assert(starts == 2 && !strcmp(last, "network3"));
    emit(RADIO_GOT_IP, 0);
    assert(wifi_service_status().state == WIFI_SERVICE_CONNECTED);
    assert(wifi_service_status().rssi == -58);
    assert(wifi_service_connect("network3", "test-only") == ESP_OK && starts == 2);
    emit(RADIO_DISCONNECTED, 201);
    assert(wifi_service_status().reason == 201 && checks == 1);
    now = 4999999;
    wifi_service_poll();
    assert(starts == 2);
    now++;
    wifi_service_poll();
    assert(starts == 3);
    emit(RADIO_DISCONNECTED, 201);
    assert(checks == 1);
    now += 10000000;
    wifi_service_poll();
    assert(starts == 4);
    now += 15000000;
    wifi_service_poll();
    assert(stops == 2 && wifi_service_status().state == WIFI_SERVICE_FAILED);
    emit(RADIO_STOPPED, 0);
    assert(starts == 4);
    now += 20000000;
    wifi_service_poll();
    assert(starts == 5);
    assert(wifi_service_disconnect() == ESP_OK);
    emit(RADIO_STOPPED, 0);
    now += 60000000;
    wifi_service_poll();
    assert(starts == 5 && wifi_service_status().state == WIFI_SERVICE_IDLE);
    wifi_service_scan();
    wifi_service_poll();
    assert(checks == 2 && wifi_service_networks()->state == NETWORK_READY);
    assert(wifi_service_connect("network3", "test-only") == ESP_OK);
    wifi_service_scan();
    wifi_service_poll();
    assert(checks == 2);
    finish_scan = false;
    emit(RADIO_GOT_IP, 0);
    assert(checks == 3 && wifi_service_status().state == WIFI_SERVICE_CONNECTED);
    now += 16000000;
    wifi_service_poll();
    assert(wifi_service_networks()->state == NETWORK_ERROR && stops == 3);
    puts("PASS: saved Wi-Fi boot, repeat Save, reconfigure, IP, retry, timeout and disconnect");
}
