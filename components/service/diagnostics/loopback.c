#include "mic.h"
#include "speaker.h"
#include "loopback.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdatomic.h>
#include <string.h>
#include <stdlib.h>

enum { FRAMES = AUDIO_SAMPLE_RATE * 2, CAPTURE = 1, PLAY = 2, CLEAR = 4, TONE = 8 };
_Static_assert(FRAMES % AUDIO_BLOCK_FRAMES == 0, "whole audio blocks");
static TaskHandle_t worker;
static int16_t *samples;
static atomic_int state = AUDIO_UNAVAILABLE;
static atomic_uint level;

audio_view_t loopback_view(void)
{
    return (audio_view_t){.state = atomic_load(&state), .level = atomic_load(&level)};
}

esp_err_t diagnostics_audio(diag_command_t command)
{
    if (!worker)
        return ESP_ERR_INVALID_STATE;
    int current = atomic_load(&state);
    uint32_t bits;
    switch (command) {
    case DIAG_CLEAR:
        bits = CLEAR;
        break;
    case DIAG_RECORD:
    case DIAG_TONE:
        if (current != AUDIO_IDLE || mic_is_muted())
            return ESP_ERR_INVALID_STATE;
        bits = command == DIAG_RECORD ? CAPTURE : TONE;
        break;
    case DIAG_PLAY:
        if (current != AUDIO_READY || mic_is_muted())
            return ESP_ERR_INVALID_STATE;
        bits = PLAY;
        break;
    default:
        return ESP_ERR_INVALID_ARG;
    }
    xTaskNotify(worker, bits, eSetBits);
    return ESP_OK;
}

static bool cancelled(TickType_t ticks)
{
    uint32_t bits = 0;
    xTaskNotifyWait(0, UINT32_MAX, &bits, ticks);
    return (bits & CLEAR) != 0;
}

static void erase_sample(void)
{
    memset(samples, 0, FRAMES * sizeof(*samples));
    atomic_store(&level, 0);
}

// Two 1 kHz bursts. Compare the microphone response in quiet and driven windows.
// Ignore transitions to allow for the TX/RX DMA delay. Retain only scalar levels.
static esp_err_t tone_test(void)
{
    static const int8_t sine[16] = {0, 49,  90,  117,  127,  117,  90,  49,
                                    0, -49, -90, -117, -127, -117, -90, -49};
    int16_t block[AUDIO_BLOCK_FRAMES];
    unsigned sum[4] = {0};
    esp_err_t start = mic_start();
    if (start != ESP_OK)
        return start;
    esp_err_t err = speaker_start();
    for (int n = 0; err == ESP_OK && n < 100; ++n) {
        int phase = n / 25;
        if (cancelled(0))
            break;
        for (int i = 0; i < AUDIO_BLOCK_FRAMES; ++i)
            block[i] = (phase & 1) ? sine[i & 15] * 24 : 0;
        err = speaker_write(block, AUDIO_BLOCK_FRAMES);
        if (err == ESP_OK)
            err = mic_read(block, AUDIO_BLOCK_FRAMES);
        if (err != ESP_OK)
            break;
        int32_t x = 0, y = 0;
        for (int i = 0; i < AUDIO_BLOCK_FRAMES; ++i) {
            x += block[i] * sine[i & 15];
            y += block[i] * sine[(i + 4) & 15];
        }
        unsigned amplitude = (abs(x) + abs(y)) / (AUDIO_BLOCK_FRAMES * 64);
        if (n % 25 >= 10)
            sum[phase] += amplitude;
        level = amplitude > 2048 ? 32768 : amplitude * 16;
    }
    memset(block, 0, sizeof(block));
    esp_err_t mute = speaker_stop();
    esp_err_t rx_off = mic_stop();
    ESP_LOGI("tone", "1kHz mic quiet/drive/quiet/drive: %u/%u/%u/%u, status=%d", sum[0] / 15,
             sum[1] / 15, sum[2] / 15, sum[3] / 15, err);
    if (err != ESP_OK)
        return err;
    return mute != ESP_OK ? mute : rx_off;
}

static void run(void *unused)
{
    (void)unused;
    for (;;) {
        uint32_t bits = 0;
        // A forgotten clip expires automatically after 30 seconds.
        TickType_t wait = state == AUDIO_READY ? pdMS_TO_TICKS(30000) : portMAX_DELAY;
        if (!xTaskNotifyWait(0, UINT32_MAX, &bits, wait) || (bits & CLEAR)) {
            erase_sample();
            if (state != AUDIO_FAILED)
                state = AUDIO_IDLE;
            continue;
        }
        if ((bits & TONE) && state == AUDIO_IDLE) {
            state = AUDIO_TESTING;
            esp_err_t result = tone_test();
            level = 0;
            state = result == ESP_OK || mic_is_muted() ? AUDIO_IDLE : AUDIO_FAILED;
            continue;
        }
        bool record = (bits & CAPTURE) && state == AUDIO_IDLE;
        if (!record && (!(bits & PLAY) || state != AUDIO_READY))
            continue;

        state = record ? AUDIO_RECORDING : AUDIO_PLAYING;
        esp_err_t err = record ? mic_start() : speaker_start();
        bool stopped = false;
        unsigned peak = 0;
        if (err == ESP_OK) {
            for (int i = 0; i < FRAMES; i += AUDIO_BLOCK_FRAMES) {
                stopped = cancelled(0);
                if (stopped)
                    break;
                err = record ? mic_read(samples + i, AUDIO_BLOCK_FRAMES)
                             : speaker_write(samples + i, AUDIO_BLOCK_FRAMES);
                if (err != ESP_OK)
                    break;
                unsigned block_peak = 0;
                for (int j = 0; j < AUDIO_BLOCK_FRAMES; ++j) {
                    int value = samples[i + j];
                    unsigned magnitude = value < 0 ? -value : value;
                    if (magnitude > block_peak)
                        block_peak = magnitude;
                }
                level = block_peak;
                if (block_peak > peak)
                    peak = block_peak;
            }
            // Let the four 20 ms TX buffers finish before muting.
            if (!record && !stopped && err == ESP_OK)
                stopped = cancelled(pdMS_TO_TICKS(100));
            esp_err_t end = record ? mic_stop() : speaker_stop();
            if (err == ESP_OK)
                err = end;
        }
        speaker_stop();
        ESP_LOGI("loopback", "%s: %s, peak %u, cancelled %d", record ? "RX" : "TX",
                 esp_err_to_name(err), peak, stopped);
        if (err == ESP_OK && record && !stopped) {
            // Bound quiet-clip gain to 24x and limit loud clips to 25% full scale.
            unsigned gain_q8 = peak ? (8192u * 256u) / peak : 256u;
            if (gain_q8 > 24u * 256u)
                gain_q8 = 24u * 256u;
            for (int i = 0; i < FRAMES; ++i)
                samples[i] = (int32_t)samples[i] * (int32_t)gain_q8 / 256;
            ESP_LOGI("loopback", "playback gain x%u/256", gain_q8);
            level = peak;
            state = AUDIO_READY;
        } else {
            erase_sample();
            state = err == ESP_OK || mic_is_muted() ? AUDIO_IDLE : AUDIO_FAILED;
        }
    }
}

esp_err_t loopback_init(void)
{
    samples = heap_caps_calloc(FRAMES, sizeof(*samples), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!samples)
        return ESP_ERR_NO_MEM;
    if (xTaskCreate(run, "loopback", 4096, NULL, 5, &worker) != pdPASS) {
        heap_caps_free(samples);
        samples = NULL;
        worker = NULL;
        return ESP_ERR_NO_MEM;
    }
    state = AUDIO_IDLE;
    return ESP_OK;
}
