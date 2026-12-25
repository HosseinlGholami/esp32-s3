#include "board.h"
#include "board_hw.h"
#include "esp_check.h"
#include "wifi_service.h"
#include "market_service.h"

static board_status_t status;
static bool initialized;
static uint32_t applied_revision;

esp_err_t board_sync_controls(void)
{
    if (!initialized || status.params != ESP_OK)
        return ESP_ERR_INVALID_STATE;
    uint32_t current = param_revision();
    if (current == applied_revision)
        return ESP_OK;

    int8_t muted, backlight, enabled;
    int16_t volume;
    ESP_RETURN_ON_ERROR(param_get_int8(PARAM_MIC_MUTED, &muted), "board", "mic setting");
    ESP_RETURN_ON_ERROR(param_get_int16(PARAM_SPEAKER_VOLUME, &volume), "board", "volume");
    ESP_RETURN_ON_ERROR(param_get_int8(PARAM_LCD_BACKLIGHT, &backlight), "board", "backlight");
    ESP_RETURN_ON_ERROR(param_get_int8(PARAM_TOUCH_ENABLED, &enabled), "board", "touch");

    if (status.mic == ESP_OK)
        ESP_RETURN_ON_ERROR(mic_set_muted(muted), "board", "mic mute");
    if (status.speaker == ESP_OK)
        ESP_RETURN_ON_ERROR(speaker_set_volume(volume), "board", "volume");
    if (status.touch == ESP_OK)
        ESP_RETURN_ON_ERROR(touch_set_enabled(enabled), "board", "touch enable");
    if (status.display == ESP_OK)
        ESP_RETURN_ON_ERROR(lcd_set_backlight(backlight), "board", "LCD backlight");
    applied_revision = current;
    return ESP_OK;
}

board_status_t board_init(void)
{
    if (initialized)
        return status;
    status.params = param_init();
    status.bus = hw_bus_init();
    status.speaker = speaker_init();
    status.mic = mic_init();
    status.display = lcd_init();
    status.touch = touch_init();
    status.wifi = wifi_service_init();
    status.market = market_service_init();
    initialized = true;
    if (board_sync_controls() != ESP_OK && status.mic == ESP_OK) {
        // Never start recording with unknown privacy preferences.
        mic_set_muted(true);
    }
    return status;
}
