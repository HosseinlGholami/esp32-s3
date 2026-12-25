#include "board_hw.h"
#include "esp_check.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "touch.h"
#include "panel_geometry.h"
#include "driver/gpio.h"

static i2c_master_dev_handle_t panel;

static bool enabled = true;

esp_err_t touch_init(void)
{
    if (panel)
        return ESP_OK;
    const gpio_config_t reset = {.pin_bit_mask = 1ULL << TOUCH_RST, .mode = GPIO_MODE_OUTPUT};
    ESP_RETURN_ON_ERROR(gpio_config(&reset), "touch", "reset");
    ESP_RETURN_ON_ERROR(gpio_set_level(TOUCH_RST, 0), "touch", "assert");
    vTaskDelay(pdMS_TO_TICKS(20));
    ESP_RETURN_ON_ERROR(gpio_set_level(TOUCH_RST, 1), "touch", "release");
    vTaskDelay(pdMS_TO_TICKS(200));
    return hw_attach(0x38, &panel);
}

esp_err_t touch_set_enabled(bool on)
{
    if (!panel)
        return ESP_ERR_INVALID_STATE;
    enabled = on;
    return ESP_OK;
}

esp_err_t touch_read(touch_point_t *p)
{
    if (!p)
        return ESP_ERR_INVALID_ARG;
    if (!panel)
        return ESP_ERR_INVALID_STATE;
    *p = (touch_point_t){0};
    if (!enabled)
        return ESP_OK;
    // Poll TD_STATUS and P1 coordinates together. Ignore release events.
    const uint8_t reg = 0x02;
    uint8_t data[5];
    esp_err_t err = i2c_master_transmit_receive(panel, &reg, 1, data, sizeof(data), 30);
    if (err != ESP_OK)
        return err;
    *p = (touch_point_t){.fingers = data[0] & 15};
    if (p->fingers != 1)
        return ESP_OK;
    if ((data[1] >> 6) == 1) {
        p->fingers = 0;
        return ESP_OK;
    }
    p->raw_x = ((data[1] & 15) << 8) | data[2];
    p->raw_y = ((data[3] & 15) << 8) | data[4];
    p->x = p->raw_x;
    p->y = p->raw_y;
    return p->x < PANEL_WIDTH && p->y < PANEL_HEIGHT ? ESP_OK : ESP_ERR_INVALID_RESPONSE;
}
