#include "wifi_radio.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_netif_sntp.h"
#include "esp_log.h"
#include "esp_check.h"
#include "esp_wifi.h"
#include <string.h>
#include <stdatomic.h>

static const char *TAG = "wifi_link";

static wifi_radio_event_cb_t on_event;
static esp_netif_t *sta_netif;
static bool sntp_started;
// Keep scan completions independent of the station event mailbox.
static atomic_int scan_done;

esp_err_t wifi_radio_scan_start(void)
{
    atomic_store(&scan_done, 0);
    return esp_wifi_scan_start(NULL, false);
}

void wifi_radio_scan_poll(wifi_networks_t *out, bool timed_out)
{
    int done = atomic_exchange(&scan_done, 0);
    if (!done && !timed_out)
        return;
    if (!done)
        esp_wifi_scan_stop();

    uint16_t remaining = 0;
    bool ok = done > 0 && esp_wifi_scan_get_ap_num(&remaining) == ESP_OK;
    // IDF returns strongest first. Consume one record at a time to bound stack use.
    while (ok && remaining && out->count < sizeof(out->entries) / sizeof(out->entries[0])) {
        wifi_ap_record_t ap;
        ok = esp_wifi_scan_get_ap_record(&ap) == ESP_OK;
        if (!ok)
            break;
        --remaining;
        ap.ssid[32] = 0;
        if (!ap.ssid[0])
            continue;
        unsigned i = 0;
        while (i < out->count && strcmp(out->entries[i].ssid, (char *)ap.ssid))
            ++i;
        if (i == out->count) {
            wifi_network_t *entry = &out->entries[out->count++];
            strcpy(entry->ssid, (char *)ap.ssid);
            entry->rssi = ap.rssi;
            entry->secured = ap.authmode != WIFI_AUTH_OPEN;
        }
    }
    esp_wifi_clear_ap_list();
    out->state = ok ? NETWORK_READY : NETWORK_ERROR;
    ESP_LOGI(TAG, "Scan %s, %u unique networks", ok ? "complete" : "failed", out->count);
}

// Starts once, the first time any connection succeeds. esp_netif_sntp with
// wait_for_sync=false returns immediately; the clock updates in the background as
// servers respond, which is all certificate-time-validity and quote-timestamping need.
static void start_sntp_once(void)
{
    if (sntp_started)
        return;
    esp_sntp_config_t config = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
    config.wait_for_sync = false;
    config.renew_servers_after_new_IP = true;
    config.ip_event_to_renew = IP_EVENT_STA_GOT_IP;
    if (esp_netif_sntp_init(&config) == ESP_OK)
        sntp_started = true;
}

static void wifi_event_handler(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg;
    (void)base;
    switch (id) {
    case WIFI_EVENT_SCAN_DONE: {
        const wifi_event_sta_scan_done_t *scan = data;
        atomic_store(&scan_done, scan->status ? -1 : 1);
        break;
    }
    case WIFI_EVENT_STA_CONNECTED:
        ESP_LOGI(TAG, "Associated, waiting for DHCP");
        break;
    case WIFI_EVENT_STA_DISCONNECTED: {
        const wifi_event_sta_disconnected_t *event = data;
        if (event->reason == WIFI_REASON_NO_AP_FOUND)
            ESP_LOGW(TAG, "No matching AP (201). Check SSID case, 2.4 GHz and security mode");
        else
            ESP_LOGW(TAG, "STA disconnected, reason=%u", (unsigned)event->reason);
        on_event(RADIO_DISCONNECTED, 0, event->reason);
        break;
    }
    case WIFI_EVENT_STA_STOP:
        on_event(RADIO_STOPPED, 0, 0);
        break;
    default:
        break;
    }
}

static void ip_event_handler(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg;
    (void)base;
    (void)id;
    const ip_event_got_ip_t *ip = data;
    if (ip->esp_netif != sta_netif)
        return;
    start_sntp_once();
    wifi_ap_record_t info;
    int8_t rssi = esp_wifi_sta_get_ap_info(&info) == ESP_OK ? info.rssi : 0;
    ESP_LOGI(TAG, "Got IPv4 address, RSSI=%d dBm", rssi);
    on_event(RADIO_GOT_IP, rssi, 0);
}

esp_err_t wifi_radio_init(wifi_radio_event_cb_t callback)
{
    on_event = callback;
    ESP_RETURN_ON_ERROR(esp_netif_init(), TAG, "netif init");
    esp_err_t err = esp_event_loop_create_default();
    if (err != ESP_OK && err != ESP_ERR_INVALID_STATE)
        return err;
    sta_netif = esp_netif_create_default_wifi_sta();
    if (!sta_netif)
        return ESP_ERR_NO_MEM;
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_RETURN_ON_ERROR(esp_wifi_init(&cfg), TAG, "driver init");
    // The parameter service is the single source of saved credentials.
    ESP_RETURN_ON_ERROR(esp_wifi_set_storage(WIFI_STORAGE_RAM), TAG, "storage");
    ESP_RETURN_ON_ERROR(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID,
                                                   wifi_event_handler, NULL), TAG, "STA handler");
    ESP_RETURN_ON_ERROR(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP,
                                                   ip_event_handler, NULL), TAG, "IP handler");
    ESP_RETURN_ON_ERROR(esp_wifi_set_mode(WIFI_MODE_STA), TAG, "STA mode");
    return esp_wifi_start();
}

esp_err_t wifi_radio_start_connect(const char *ssid, const char *password)
{
    wifi_config_t config = {0};
    // A 32-byte SSID fills the entire driver field without a trailing NUL.
    if (strlen(ssid) > sizeof(config.sta.ssid) || strlen(password) >= sizeof(config.sta.password))
        return ESP_ERR_INVALID_SIZE;
    memcpy(config.sta.ssid, ssid, strlen(ssid));
    memcpy(config.sta.password, password, strlen(password));
    config.sta.threshold.authmode = password[0] ? WIFI_AUTH_WPA2_PSK : WIFI_AUTH_OPEN;
    ESP_RETURN_ON_ERROR(esp_wifi_set_config(WIFI_IF_STA, &config), TAG, "set STA config");
    return esp_wifi_connect();
}

esp_err_t wifi_radio_stop(void) { return esp_wifi_stop(); }
esp_err_t wifi_radio_restart(void) { return esp_wifi_start(); }
