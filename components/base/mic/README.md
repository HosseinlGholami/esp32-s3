# Microphone — ES8311

[API](include/mic.h) · [Implementation](mic.c) · [Transport](../board_hw/README.md)

Use `PRIV_REQUIRES mic`. For standalone setup call `mic_init()`. For saved microphone privacy settings use `board_init()`. The codec starts with ADC output muted. Unmuting permits a future capture without starting it.

```c
#include "mic.h"

esp_err_t sample_once(int16_t *out, size_t capacity)
{
    esp_err_t err = mic_start();
    if (err != ESP_OK) return err;
    err = mic_read(out, capacity);
    esp_err_t stop = mic_stop();
    return err == ESP_OK ? stop : err;
}
```

Each read supplies 320 signed 16-bit mono samples at 16 kHz, or 20 ms. Allocate at least `AUDIO_BLOCK_FRAMES` samples. The codec's left slot supplies the mono samples. The caller owns its buffer and clears it when finished.

One capture task owns start/read/stop. A mutex serializes these operations with mute requests. The driver rejects starting twice, starting while muted and reading before start. Stop is safe when already stopped. Stop and discard a partial clip after read failure.

Use `param_set_int8(PARAM_MIC_MUTED, 1)` to persist mute. The board owner applies it at synchronization, after any in-flight read. It stops active capture. Direct control via `mic_set_muted(true)` applies after acquiring the driver lock. Query actual state with `mic_is_muted()`.

The M1 worker clears a pending clip on mute. Tone measurement also requires microphone access. Check I²C discovery at 0x18 and the selected audio slot if the meter stays flat.
