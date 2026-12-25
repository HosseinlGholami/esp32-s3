#include "mic.h"
#include "board_hw.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include <stdatomic.h>
#include <string.h>

static SemaphoreHandle_t lock;
static bool running;
static atomic_bool muted;
static int16_t stereo[2 * AUDIO_BLOCK_FRAMES];

esp_err_t mic_init(void)
{
    if (lock)
        return ESP_OK;
    esp_err_t err = codec_init();
    if (err != ESP_OK)
        return err;
    lock = xSemaphoreCreateMutex();
    return lock ? ESP_OK : ESP_ERR_NO_MEM;
}

static esp_err_t stop_locked(void)
{
    if (!running)
        return ESP_OK;
    esp_err_t err = codec_capture(false);
    running = false;
    return err;
}

bool mic_is_muted(void) { return atomic_load(&muted); }

esp_err_t mic_set_muted(bool value)
{
    if (!lock)
        return ESP_ERR_INVALID_STATE;
    xSemaphoreTake(lock, portMAX_DELAY);
    muted = value;
    esp_err_t err = value ? stop_locked() : ESP_OK;
    xSemaphoreGive(lock);
    return err;
}

esp_err_t mic_start(void)
{
    if (!lock)
        return ESP_ERR_INVALID_STATE;
    xSemaphoreTake(lock, portMAX_DELAY);
    esp_err_t err = ESP_ERR_INVALID_STATE;
    if (!running && !muted) {
        err = codec_capture(true);
        running = err == ESP_OK;
    }
    xSemaphoreGive(lock);
    return err;
}

esp_err_t mic_read(int16_t *samples, size_t capacity)
{
    if (!samples || capacity < AUDIO_BLOCK_FRAMES)
        return ESP_ERR_INVALID_ARG;
    if (!lock)
        return ESP_ERR_INVALID_STATE;
    xSemaphoreTake(lock, portMAX_DELAY);
    esp_err_t err = running && !muted ? codec_read_stereo(stereo) : ESP_ERR_INVALID_STATE;
    if (err == ESP_OK) {
        for (size_t i = 0; i < AUDIO_BLOCK_FRAMES; ++i)
            samples[i] = stereo[2 * i];
    } else {
        memset(samples, 0, AUDIO_BLOCK_FRAMES * sizeof(*samples));
    }
    memset(stereo, 0, sizeof(stereo));
    xSemaphoreGive(lock);
    return err;
}

esp_err_t mic_stop(void)
{
    if (!lock)
        return ESP_ERR_INVALID_STATE;
    xSemaphoreTake(lock, portMAX_DELAY);
    esp_err_t err = stop_locked();
    xSemaphoreGive(lock);
    return err;
}
