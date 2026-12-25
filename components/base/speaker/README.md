# Speaker — ES8311

[API](include/speaker.h) · [Implementation](speaker.c) · [Transport](../board_hw/README.md)

Use `PRIV_REQUIRES speaker`. The board initializes the speaker with the amplifier muted. A standalone application calls `speaker_init()` first. GPIO1 is active low. The driver duplicates mono samples into both I²S slots.

```c
#include "speaker.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

esp_err_t play_block(const int16_t *pcm)
{
    esp_err_t err = speaker_start();
    if (err != ESP_OK) return err;
    err = speaker_write(pcm, AUDIO_BLOCK_FRAMES);
    if (err == ESP_OK) vTaskDelay(pdMS_TO_TICKS(100));
    esp_err_t stop = speaker_stop();
    return err == ESP_OK ? stop : err;
}
```

Queue 320 signed 16-bit mono samples per write at 16 kHz. A playback task calls start once per clip and writes consecutive blocks. Pad a partial final block with zeros. Keep start/write/stop under one owner. A write copies its input. `speaker_stop()` mutes immediately, including on cancellation. Allow the four 20 ms DMA buffers to drain at normal completion. A failed transfer also requests mute.

`speaker_set_volume(0..100)` adjusts linear PCM amplitude on the next block. In integrated mode use `param_set_int16(PARAM_SPEAKER_VOLUME, 65)` to persist a 65% level. Zero yields silence. The 100% diagnostic default maintains the previous unity-gain path. The diagnostic worker separately limits voice peaks to 8,192 and generates lower-level test tones. This is a master setting. Per-alert and speech levels are future application controls.

Compare TONE and a recorded clip when troubleshooting. Check amplifier wiring, playback volume and codec status independently. A completed I²S transfer only proves data transfer.
