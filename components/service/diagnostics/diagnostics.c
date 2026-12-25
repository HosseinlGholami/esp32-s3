#include "diagnostics.h"
#include "loopback.h"
#include "esp_flash.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_psram.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "board.h"

static const char *TAG = "m1";

static void report(unsigned seconds, unsigned errors, const param_diag_t *g)
{
    ESP_LOGI(TAG,
             "uptime=%us taps=%u/15 touch_errors=%u audio_state=%d "
             "min_internal=%u min_psram=%u stack_margin=%u",
             seconds, param_diag_total(g), errors, loopback_view().state,
             (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT),
             (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_SPIRAM),
             (unsigned)uxTaskGetStackHighWaterMark(NULL));
}

void diagnostics_init(param_diag_t *snapshot)
{
    uint32_t flash = 0;
    esp_err_t flash_status = esp_flash_get_physical_size(NULL, &flash);
    unsigned ram = esp_psram_is_initialized() ? esp_psram_get_size() : 0;
    ESP_LOGI(TAG, "reset=%d flash=%u (%s) psram=%u free_internal=%u", esp_reset_reason(),
             (unsigned)flash, esp_err_to_name(flash_status), ram,
             (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
    if (flash != 16 * 1024 * 1024 || ram != 8 * 1024 * 1024)
        ESP_LOGW(TAG, "Expected 16 MiB flash and 8 MiB PSRAM");

    board_status_t s = board_init();
    ESP_LOGI(TAG, "Wi-Fi init=%s market init=%s", esp_err_to_name(s.wifi), esp_err_to_name(s.market));
    ESP_LOGI(TAG, "NVS=%s LCD=%s bus=%s touch=%s mic=%s speaker=%s", esp_err_to_name(s.params),
             esp_err_to_name(s.display), esp_err_to_name(s.bus), esp_err_to_name(s.touch),
             esp_err_to_name(s.mic), esp_err_to_name(s.speaker));
    if (s.params == ESP_OK && s.mic == ESP_OK && s.speaker == ESP_OK && s.display == ESP_OK &&
        s.touch == ESP_OK) {
        esp_err_t err = loopback_init();
        if (err != ESP_OK)
            ESP_LOGE(TAG, "Loopback unavailable: %s", esp_err_to_name(err));
    }
    *snapshot = (param_diag_t){.flash_mb = flash >> 20,
                               .ram_mb = ram >> 20,
                               .display_ok = s.display == ESP_OK,
                               .touch_ok = s.touch == ESP_OK,
                               .codec_ok = s.mic == ESP_OK && s.speaker == ESP_OK,
                               .settings_ok = s.params == ESP_OK,
                               .audio = loopback_view()};
}

void diagnostics_sample(param_diag_t *snapshot)
{
    static unsigned next_report;
    snapshot->audio = loopback_view();
    snapshot->uptime_s = esp_timer_get_time() / 1000000;
    if (snapshot->uptime_s >= next_report) {
        report(snapshot->uptime_s, snapshot->touch_errors, snapshot);
        next_report = snapshot->uptime_s + 10;
    }
}
