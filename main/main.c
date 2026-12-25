#include "sdkconfig.h"
#include "console.h"
#include "core_fsm.h"
#include "front_user.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

void app_main(void)
{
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
