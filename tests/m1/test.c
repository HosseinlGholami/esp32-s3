#include "ui.h"
#include "board_fixture.h"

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
