#include "wifi_service.h"
#include "wifi_radio.h"
#include "param.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include <string.h>

#define TAG "wifi_link"
enum { SECOND_US = 1000000, TIMEOUT_S = 15, MAX_RETRY_S = 60 };

// Only the core task drives the radio. The event task reports the latest link state.
// Wait for STA_STOP before applying changed credentials or retrying a timed-out scan.
static enum { READY, JOINING, ONLINE, STOPPING, STOPPED } phase;
static bool initialized, visibility_checked;
static wifi_networks_t networks;
static int64_t scan_deadline;
static char ssid[33], password[64];
static int64_t deadline, retry_at;
static unsigned retry_s = 5;

static portMUX_TYPE guard = portMUX_INITIALIZER_UNLOCKED;
static wifi_service_status_t status;
static radio_event_t pending;
static int8_t pending_rssi;
static uint8_t pending_reason;

static void publish(wifi_service_state_t state, int8_t rssi, uint8_t reason)
{
    portENTER_CRITICAL(&guard);
    status.state = state;
    status.rssi = rssi;
    status.reason = reason;
    portEXIT_CRITICAL(&guard);
}

static void on_radio_event(radio_event_t event, int8_t rssi, uint8_t reason)
{
    portENTER_CRITICAL(&guard);
    if (pending != RADIO_STOPPED) {
        pending = event;
        pending_rssi = rssi;
        pending_reason = reason;
    }
    portEXIT_CRITICAL(&guard);
}

static void backoff(uint8_t reason)
{
    publish(WIFI_SERVICE_FAILED, 0, reason);
    retry_at = esp_timer_get_time() + retry_s * SECOND_US;
    ESP_LOGW(TAG, "Retry in %u s", retry_s);
    retry_s = retry_s * 2 > MAX_RETRY_S ? MAX_RETRY_S : retry_s * 2;
}

static esp_err_t stop_active(void)
{
    if (phase != JOINING && phase != ONLINE)
        return ESP_OK;
    esp_err_t err = wifi_radio_stop();
    if (err == ESP_OK)
        phase = STOPPING;
    return err;
}

static esp_err_t start_attempt(void)
{
    esp_err_t err = ESP_OK;
    if (phase == STOPPED) {
        err = wifi_radio_restart();
        if (err == ESP_OK)
            phase = READY;
    }
    if (err == ESP_OK) {
        portENTER_CRITICAL(&guard);
        unsigned attempt = ++status.attempts;
        portEXIT_CRITICAL(&guard);
        ESP_LOGI(TAG, "Starting STA attempt %u", attempt);
        (void)attempt;
        err = wifi_radio_start_connect(ssid, password);
    }
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "STA start failed: %s", esp_err_to_name(err));
        backoff(0);
        return err;
    }
    phase = JOINING;
    deadline = esp_timer_get_time() + TIMEOUT_S * SECOND_US;
    publish(WIFI_SERVICE_CONNECTING, 0, 0);
    return ESP_OK;
}

esp_err_t wifi_service_init(void)
{
    if (initialized)
        return ESP_OK;
    esp_err_t err = wifi_radio_init(on_radio_event);
    if (err != ESP_OK)
        return err;
    initialized = true;
    char network[sizeof(ssid)], key[sizeof(password)];
    err = param_get_string(PARAM_WIFI_SSID, network, sizeof(network));
    if (err == ESP_OK)
        err = param_get_string(PARAM_WIFI_PASSWORD, key, sizeof(key));
    if (err != ESP_OK)
        return err;
    if (!network[0]) {
        ESP_LOGI(TAG, "No SSID configured; waiting for Connection / Save");
        return ESP_OK;
    }
    return wifi_service_connect(network, key);
}

esp_err_t wifi_service_connect(const char *network, const char *key)
{
    if (!initialized)
        return ESP_ERR_INVALID_STATE;
    if (!network || !key || !network[0])
        return ESP_ERR_INVALID_ARG;
    if (strlen(network) >= sizeof(ssid) || strlen(key) >= sizeof(password))
        return ESP_ERR_INVALID_SIZE;
    if ((phase == JOINING || phase == ONLINE) && !strcmp(ssid, network) && !strcmp(password, key))
        return ESP_OK;
    esp_err_t err = stop_active();
    if (err != ESP_OK)
        return err;
    if (strcmp(ssid, network))
        visibility_checked = false;
    strcpy(ssid, network);
    strcpy(password, key);
    retry_at = 0;
    retry_s = 5;
    if (phase != STOPPING && !scan_deadline)
        return start_attempt();
    publish(WIFI_SERVICE_CONNECTING, 0, 0);
    return ESP_OK;
}

esp_err_t wifi_service_disconnect(void)
{
    if (!initialized)
        return ESP_ERR_INVALID_STATE;
    esp_err_t err = stop_active();
    if (err != ESP_OK)
        return err;
    memset(ssid, 0, sizeof(ssid));
    memset(password, 0, sizeof(password));
    publish(WIFI_SERVICE_IDLE, 0, 0);
    return ESP_OK;
}

const wifi_networks_t *wifi_service_networks(void) { return &networks; }

void wifi_service_scan(void)
{
    if (networks.state != NETWORK_BUSY) {
        networks.count = 0;
        networks.state = initialized ? NETWORK_BUSY : NETWORK_ERROR;
    }
}

// Scans may run on an established link. A pending join must finish first.
static void poll_scan(void)
{
    if (!scan_deadline) {
        if (phase == STOPPED) {
            if (wifi_radio_restart() != ESP_OK) {
                networks.state = NETWORK_ERROR;
                return;
            }
            phase = READY;
        }
        if (wifi_radio_scan_start() != ESP_OK) {
            networks.state = NETWORK_ERROR;
            return;
        }
        scan_deadline = esp_timer_get_time() + TIMEOUT_S * SECOND_US;
    }
    wifi_radio_scan_poll(&networks, esp_timer_get_time() >= scan_deadline);
    if (networks.state != NETWORK_BUSY) {
        scan_deadline = 0;
        if (networks.state == NETWORK_READY && ssid[0]) {
            unsigned i = 0;
            while (i < networks.count && strcmp(networks.entries[i].ssid, ssid))
                ++i;
            ESP_LOGI(TAG, "Configured SSID in scan results: %s", i < networks.count ? "yes" : "no");
        }
    }
}

void wifi_service_poll(void)
{
    if (!initialized)
        return;
    portENTER_CRITICAL(&guard);
    radio_event_t event = pending;
    int8_t rssi = pending_rssi;
    uint8_t reason = pending_reason;
    pending = RADIO_NONE;
    portEXIT_CRITICAL(&guard);

    if (event == RADIO_STOPPED)
        phase = STOPPED;
    if (phase == STOPPING)
        return;
    if (phase == JOINING || phase == ONLINE) {
        if (event == RADIO_GOT_IP) {
            phase = ONLINE;
            retry_s = 5;
            publish(WIFI_SERVICE_CONNECTED, rssi, 0);
        } else if (event == RADIO_DISCONNECTED) {
            phase = READY;
            backoff(reason);
            if (reason == 201 && !visibility_checked) {
                visibility_checked = true;
                wifi_service_scan();
            }
        } else if (phase == JOINING && esp_timer_get_time() >= deadline) {
            ESP_LOGW(TAG, "No IPv4 address after %d s", TIMEOUT_S);
            if (stop_active() != ESP_OK)
                deadline = esp_timer_get_time() + TIMEOUT_S * SECOND_US;
            backoff(0);
        }
    }
    if (phase == JOINING || phase == STOPPING)
        return;
    if (networks.state == NETWORK_BUSY) {
        poll_scan();
        return;
    }
    if (ssid[0] && phase != ONLINE && esp_timer_get_time() >= retry_at)
        start_attempt();
}

wifi_service_status_t wifi_service_status(void)
{
    portENTER_CRITICAL(&guard);
    wifi_service_status_t copy = status;
    portEXIT_CRITICAL(&guard);
    return copy;
}
