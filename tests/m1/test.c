// Host-only checks. No serial port or ESP-IDF environment required.
#include "ui.h"
#include "board.h"
#include "core_fsm.h"
#include "front_user.h"
#include "diagnostics.h"
#include "storage.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint16_t screen[LCD_H][LCD_W];
static bool backlight;
static bool fail_spi;

esp_err_t lcd_set_backlight(bool on)
{
    backlight = on;
    return ESP_OK;
}

static esp_err_t render_rect(int x, int y, int w, int h, const uint16_t *pixels, uint16_t fill)
{
    assert(x >= 0 && y >= 0 && w > 0 && h > 0 && x + w <= LCD_W && y + h <= LCD_H);
    if (fail_spi)
        return -1;
    for (int j = y; j < y + h; j++)
        for (int i = x; i < x + w; i++)
            screen[j][i] = pixels ? *pixels++ : fill;
    return ESP_OK;
}

esp_err_t lcd_fill_rect(int x, int y, int w, int h, uint16_t color)
{
    return render_rect(x, y, w, h, NULL, color);
}

esp_err_t lcd_draw_rect(int x, int y, int w, int h, const uint16_t *pixels)
{
    return render_rect(x, y, w, h, pixels, 0);
}

static touch_point_t point;
static audio_state_t phase = AUDIO_IDLE;
static diag_command_t last_command;
static unsigned commands, commits;
esp_err_t storage_open(void) { return ESP_OK; }
void storage_close(void) {}
esp_err_t storage_load(const param_info_t *info, ParamValue_u *out)
{
    *out = info->initial;
    return ESP_OK;
}
esp_err_t storage_save(const param_info_t *info, const ParamValue_u *value)
{
    assert(info->persist && value);
    commits++;
    return ESP_OK;
}
void diagnostics_init(param_diag_t *s)
{
    assert(param_init() == ESP_OK);
    *s = (param_diag_t){.flash_mb = 16,
                        .ram_mb = 8,
                        .display_ok = true,
                        .touch_ok = true,
                        .settings_ok = true,
                        .codec_ok = true,
                        .audio = {AUDIO_IDLE, 0}};
}
void diagnostics_sample(param_diag_t *s) { s->audio.state = phase; }
esp_err_t diagnostics_audio(diag_command_t command)
{
    last_command = command;
    commands++;
    return ESP_OK;
}
bool mic_is_muted(void)
{
    int8_t value;
    assert(param_get_int8(PARAM_MIC_MUTED, &value) == ESP_OK);
    return value;
}
esp_err_t board_sync_controls(void)
{
    int8_t value;
    assert(param_get_int8(PARAM_LCD_BACKLIGHT, &value) == ESP_OK);
    return lcd_set_backlight(value);
}
esp_err_t touch_read(touch_point_t *out)
{
    *out = point;
    return point.fingers < 0 ? ESP_FAIL : ESP_OK;
}
static void poll(int fingers, int x, int y)
{
    point = (touch_point_t){fingers, x, y, x, y};
    core_fsm_tick();
    front_user_poll();
}
static void press(int x, int y)
{
    poll(1, x, y);
    poll(0, 0, 0);
}
static tap_t tap(gesture_t *g, int x, int y)
{
    assert(interaction_update(g, 1, x, y) == TAP_NONE);
    assert(interaction_update(g, 1, x, y) == TAP_NONE);
    return interaction_update(g, 0, 0, 0);
}

int main(int argc, char **argv)
{
    gesture_t g = {0};
    core_fsm_init();
    assert(core_fsm_state() == DIAGNOSTICS_STATE);
    front_user_init();
    press(40, 240);
    assert(!commands);
    assert(ui_ok() && backlight);
    assert(screen[0][0] == 0xffff && screen[319][239] == 0xffff);
    const uint16_t colors[] = {0xf800, 0x07e0, 0x001f, 0xffff, 0};
    for (int i = 0; i < 5; i++)
        assert(screen[56][10 + 46 * i] == colors[i]);
    for (int i = 0; i < DIAG_TARGETS; i++) {
        for (int n = 0; n < 4; n++)
            press(targets[i].x, targets[i].y);
        param_diag_t snapshot = param_diag_read();
        assert(param_diag_total(&snapshot) == (unsigned)(i + 1) * 3);
    }
    assert(tap(&g, 239, 319) == TAP_TARGET);
    assert(tap(&g, 4, 224) == TAP_ACTION);
    assert(tap(&g, 105, 267) == TAP_ACTION);
    assert(tap(&g, 108, 250) == TAP_NONE);
    assert(tap(&g, 140, 250) == TAP_TONE);
    assert(tap(&g, 172, 224) == TAP_CLEAR);
    assert(tap(&g, 236, 268) == TAP_NONE);
    for (int i = -1; i <= 2; i++) {
        if (!i)
            continue;
        interaction_update(&g, 1, 80, 240);
        interaction_update(&g, i, i == 1 ? 130 : 80, 240);
        assert(interaction_update(&g, 0, 0, 0) == TAP_NONE);
    }
    assert(tap(&g, 80, 240) == TAP_ACTION);
    assert(!commits);
    assert(core_fsm_dispatch((core_event_t){.type = CORE_EVENT_TARGET, .target = 5}) ==
           ESP_ERR_INVALID_ARG);
    int16_t volume;
    press(20, 160);
    assert(param_get_int16(PARAM_SPEAKER_VOLUME, &volume) == ESP_OK && volume == 95);
    press(210, 160);
    press(210, 160);
    assert(param_get_int16(PARAM_SPEAKER_VOLUME, &volume) == ESP_OK && volume == 100 &&
           commits == 2);
    press(40, 240);
    assert(commands == 1 && last_command == DIAG_RECORD);
    phase = AUDIO_READY;
    poll(0, 0, 0);
    press(40, 240);
    assert(commands == 2 && last_command == DIAG_PLAY);
    poll(1, 40, 240);
    phase = AUDIO_IDLE;
    poll(0, 0, 0);
    assert(commands == 2);
    press(140, 240);
    assert(last_command == DIAG_TONE);
    press(190, 240);
    assert(last_command == DIAG_CLEAR);
    poll(1, 40, 240);
    poll(-1, 0, 0);
    poll(0, 0, 0);
    assert(param_diag_read().touch_errors == 1 && commands == 4);
    assert(core_fsm_dispatch((core_event_t){.type = CORE_EVENT_SET_PARAM,
                                            .setting = {PARAM_MIC_MUTED, "1"}}) == ESP_OK);
    poll(0, 0, 0);
    press(40, 240);
    assert(commands == 5 && last_command == DIAG_CLEAR);
    assert(core_fsm_dispatch((core_event_t){.type = CORE_EVENT_RECORD}) == ESP_ERR_INVALID_STATE);
    param_set_int8(PARAM_MIC_MUTED, 0);
    poll(0, 0, 0);
    ui_point(&(touch_point_t){.raw_x = 217, .raw_y = 297, .x = 217, .y = 297});
    ui_stats(10, 0);
    for (int s = AUDIO_UNAVAILABLE; s <= AUDIO_TESTING; s++)
        ui_audio((audio_view_t){s, 32768});
    ui_audio((audio_view_t){AUDIO_READY, 18400});
    if (argc > 1) {
        FILE *out = fopen(argv[1], "wb");
        assert(out);
        assert(fwrite(screen, 1, sizeof(screen), out) == sizeof(screen));
        fclose(out);
    }
    assert(core_fsm_dispatch((core_event_t){.type = CORE_EVENT_SET_PARAM,
                                            .setting = {PARAM_SPEAKER_VOLUME, "3"}}) == ESP_OK);
    press(20, 160);
    assert(param_get_int16(PARAM_SPEAKER_VOLUME, &volume) == ESP_OK && volume == 0);
    poll(1, 40, 240);
    param_set_int8(PARAM_TOUCH_ENABLED, 0);
    poll(0, 0, 0);
    param_set_int8(PARAM_TOUCH_ENABLED, 1);
    press(40, 240);
    assert(commands == 5);
    fail_spi = true;
    poll(1, 40, 240);
    assert(!param_diag_read().display_ok && commands == 6);
    assert(!ui_ok() && !backlight);
    puts("PASS: FSM events, volume, mute, stale Play, input disable, hit boxes, taps, "
         "drag/multitouch/error cancellation, layout, bars, LCD failure");
}
