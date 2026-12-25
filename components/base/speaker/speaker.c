#include "speaker.h"
#include "board_hw.h"
#include "driver/gpio.h"
#include <stdatomic.h>
#include <string.h>

static bool ready, playing;
static atomic_uint volume = 100;
static int16_t stereo[2 * AUDIO_BLOCK_FRAMES];

esp_err_t speaker_init(void)
{
    if (ready)
        return ESP_OK;
    // Preload mute before enabling the active-low amplifier output.
    const gpio_config_t amp = {.pin_bit_mask = 1ULL << AMP_MUTE, .mode = GPIO_MODE_OUTPUT};
    esp_err_t err = gpio_set_level(AMP_MUTE, 1);
    if (err == ESP_OK)
        err = gpio_config(&amp);
    if (err == ESP_OK)
        err = codec_init();
    ready = err == ESP_OK;
    return err;
}

esp_err_t speaker_set_volume(unsigned percent)
{
    if (percent > 100)
        return ESP_ERR_INVALID_ARG;
    if (!ready)
        return ESP_ERR_INVALID_STATE;
    volume = percent;
    return ESP_OK;
}

esp_err_t speaker_start(void)
{
    if (!ready || playing)
        return ESP_ERR_INVALID_STATE;
    esp_err_t err = gpio_set_level(AMP_MUTE, 0);
    playing = err == ESP_OK;
    return err;
}

esp_err_t speaker_stop(void)
{
    if (!ready)
        return ESP_ERR_INVALID_STATE;
    playing = false;
    return gpio_set_level(AMP_MUTE, 1);
}

esp_err_t speaker_write(const int16_t *samples, size_t count)
{
    if (!samples || count != AUDIO_BLOCK_FRAMES)
        return ESP_ERR_INVALID_ARG;
    if (!playing)
        return ESP_ERR_INVALID_STATE;
    const int gain = atomic_load(&volume);
    for (size_t i = 0; i < count; ++i) {
        int16_t scaled = (int32_t)samples[i] * gain / 100;
        stereo[2 * i] = stereo[2 * i + 1] = scaled;
    }
    esp_err_t err = codec_write_stereo(stereo);
    memset(stereo, 0, sizeof(stereo));
    if (err != ESP_OK)
        speaker_stop();
    return err;
}
