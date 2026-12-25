// Drive the real worker synchronously. A blocking wait returns control to the test.
#include <assert.h>
#include <setjmp.h>
#include "loopback.c"

static jmp_buf suspended;
static uint32_t pending;
static bool expire, mic, speaker, fail_rx;
static int reads, writes, cancel_block;
static int16_t input = INT16_MIN;
static int16_t expected_output = -8192;

void fake_notify(uint32_t bits) { pending |= bits; }

int xTaskNotifyWait(uint32_t enter, uint32_t exit_mask, uint32_t *value, TickType_t ticks)
{
    assert(enter == 0 && exit_mask == UINT32_MAX);
    if (!pending && ticks >= 30000) {
        if (!expire)
            longjmp(suspended, 1);
        assert(ticks == 30000);
        expire = false;
    }
    *value = pending;
    pending = 0;
    return *value != 0;
}

static esp_err_t capture(bool enable)
{
    assert(!speaker);
    mic = enable;
    return ESP_OK;
}

static esp_err_t playback(bool enable)
{
    assert(!mic || state == AUDIO_TESTING);
    speaker = enable;
    return ESP_OK;
}

static bool muted;
bool mic_is_muted(void) { return muted; }
esp_err_t mic_start(void) { return capture(true); }
esp_err_t mic_stop(void) { return capture(false); }
esp_err_t speaker_start(void) { return playback(true); }
esp_err_t speaker_stop(void) { return playback(false); }

esp_err_t mic_read(int16_t *mono, size_t capacity)
{
    assert(capacity == AUDIO_BLOCK_FRAMES);
    assert(mic && (!speaker || state == AUDIO_TESTING));
    ++reads;
    for (int i = 0; i < AUDIO_BLOCK_FRAMES; ++i)
        mono[i] = input;
    if (reads == cancel_block)
        diagnostics_audio(DIAG_CLEAR);
    return fail_rx ? -1 : ESP_OK;
}

esp_err_t speaker_write(const int16_t *mono, size_t count)
{
    assert(count == AUDIO_BLOCK_FRAMES);
    assert((!mic || state == AUDIO_TESTING) && speaker);
    ++writes;
    if (state == AUDIO_TESTING) {
        assert(mono[4] == (((writes - 1) / 25) % 2 ? 3048 : 0));
    } else {
        for (int i = 0; i < AUDIO_BLOCK_FRAMES; ++i)
            assert(mono[i] == expected_output);
    }
    if (writes == cancel_block)
        diagnostics_audio(DIAG_CLEAR);
    return ESP_OK;
}

static void pump(audio_state_t expected)
{
    reads = writes = 0;
    if (!setjmp(suspended))
        worker(NULL);
    assert(loopback_view().state == expected);
    assert(!mic && !speaker);
    if (expected != AUDIO_READY) {
        assert(loopback_view().level == 0);
        for (int i = 0; i < FRAMES; ++i)
            assert(samples[i] == 0);
    }
}

int main(void)
{
    assert(loopback_init() == ESP_OK);
    muted = true;
    diagnostics_audio(DIAG_RECORD);
    diagnostics_audio(DIAG_TONE);
    pump(AUDIO_IDLE);
    assert(!reads && !writes);
    muted = false;
    pump(AUDIO_IDLE);
    diagnostics_audio(DIAG_RECORD);
    pump(AUDIO_READY);
    assert(reads == 100 && writes == 0 && loopback_view().level == 32768);
    diagnostics_audio(DIAG_PLAY);
    pump(AUDIO_IDLE);
    assert(writes == 100 && reads == 0);
    diagnostics_audio(DIAG_TONE);
    pump(AUDIO_IDLE);
    assert(writes == 100 && reads == 100);
    input = 185;
    expected_output = 4440;
    diagnostics_audio(DIAG_RECORD);
    pump(AUDIO_READY);
    diagnostics_audio(DIAG_PLAY);
    pump(AUDIO_IDLE);
    diagnostics_audio(DIAG_RECORD);
    pump(AUDIO_READY);
    expire = true;
    pump(AUDIO_IDLE);
    assert(diagnostics_audio(DIAG_PLAY) == ESP_ERR_INVALID_STATE);
    cancel_block = 7;
    diagnostics_audio(DIAG_RECORD);
    pump(AUDIO_IDLE);
    assert(reads == 7);
    cancel_block = 0;
    diagnostics_audio(DIAG_RECORD);
    pump(AUDIO_READY);
    cancel_block = 3;
    diagnostics_audio(DIAG_PLAY);
    pump(AUDIO_IDLE);
    assert(writes == 3);
    fail_rx = true;
    diagnostics_audio(DIAG_RECORD);
    pump(AUDIO_FAILED);
    free(samples);
    return 0;
}
