#include "sdkconfig.h"
#include "console.h"
#include "core_fsm.h"
#include "front_user.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_ota_ops.h"

void app_main(void)
{
    // Two-OTA-slot partition table: a boot that reaches here is good, so cancel any
    // pending rollback. Without this, a successful boot after an OTA update would
    // still revert to the previous slot on the next reset.
    const esp_partition_t *running = esp_ota_get_running_partition();
    esp_ota_img_states_t state;
    if (esp_ota_get_state_partition(running, &state) == ESP_OK &&
        state == ESP_OTA_IMG_PENDING_VERIFY)
        esp_ota_mark_app_valid_cancel_rollback();
#ifdef CONFIG_ES3C28P_DIAGNOSTICS
    core_fsm_init();
    front_user_init();
    bool usb = console_init();
    ESP_LOGI("main", "DIAGNOSTICS_STATE, USB controls=%d", usb);
    for (;;) {
        if (usb)
            console_poll();
        core_fsm_tick();
        front_user_poll();
        vTaskDelay(pdMS_TO_TICKS(20));
    }
#endif
}
