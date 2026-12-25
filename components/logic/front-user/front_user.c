#include "front_user.h"
#include "core_fsm.h"
#include "ui.h"
#include "esp_log.h"

static gesture_t gesture = {.down = true, .cancelled = true};
static param_diag_t shown;
static uint32_t revision;
static bool enabled;
static bool muted;

static void send_event(core_event_t event)
{
    esp_err_t err = core_fsm_dispatch(event);
    if (err != ESP_OK)
        ESP_LOGW("front", "event %d failed: %s", event.type, esp_err_to_name(err));
}

static void refresh_settings(void)
{
    uint32_t next = param_revision();
    char name[PARAM_STRING_CAPACITY];
    int8_t input, light, mute;
    int16_t volume;
    if (param_get_int8(PARAM_TOUCH_ENABLED, &input) != ESP_OK ||
        param_get_int8(PARAM_LCD_BACKLIGHT, &light) != ESP_OK ||
        param_get_int8(PARAM_MIC_MUTED, &mute) != ESP_OK ||
        param_get_string(PARAM_DEVICE_NAME, name, sizeof(name)) != ESP_OK ||
        param_get_int16(PARAM_SPEAKER_VOLUME, &volume) != ESP_OK) {
        enabled = false;
        return;
    }
    bool active = input && light;
    if (enabled != active || muted != mute)
        gesture = (gesture_t){.down = true, .cancelled = true};
    enabled = active;
    muted = mute;
    ui_title(muted ? "MIC MUTED" : name);
    ui_volume(volume);
    revision = next;
}

void front_user_init(void)
{
    shown = param_diag_read();
    if (!shown.display_ok)
        return;
    ui_init(&shown);
    if (ui_ok() && shown.settings_ok) {
        send_event(
            (core_event_t){.type = CORE_EVENT_SET_PARAM, .setting = {PARAM_LCD_BACKLIGHT, "1"}});
        refresh_settings();
    } else if (ui_ok()) {
        ui_title("NVS ERROR");
        enabled = lcd_set_backlight(true) == ESP_OK;
    }
    if (!ui_ok())
        send_event((core_event_t){.type = CORE_EVENT_DISPLAY_ERROR});
}

static void handle_tap(tap_t tap)
{
    core_event_t event = {0};
    switch (tap) {
    case TAP_TARGET:
        event.type = CORE_EVENT_TARGET;
        event.target = gesture.target;
        break;
    case TAP_ACTION:
        if (muted)
            return;
        if (shown.audio.state == AUDIO_IDLE)
            event.type = CORE_EVENT_RECORD;
        else if (shown.audio.state == AUDIO_READY)
            event.type = CORE_EVENT_PLAY;
        else
            return;
        break;
    case TAP_TONE:
        if (muted || shown.audio.state != AUDIO_IDLE)
            return;
        event.type = CORE_EVENT_TONE;
        break;
    case TAP_CLEAR:
        event.type = CORE_EVENT_CLEAR;
        break;
    case TAP_VOLUME_DOWN:
        event.type = CORE_EVENT_VOLUME_DOWN;
        break;
    case TAP_VOLUME_UP:
        event.type = CORE_EVENT_VOLUME_UP;
        break;
    case TAP_NONE:
        return;
    }
    send_event(event);
}

static void read_touch(void)
{
    touch_point_t point = {0};
    if (touch_read(&point) != ESP_OK) {
        interaction_update(&gesture, -1, 0, 0);
        send_event((core_event_t){.type = CORE_EVENT_TOUCH_ERROR});
        return;
    }
    if (point.fingers == 1 && !gesture.down) {
        ui_point(&point);
        ESP_LOGI("front", "raw=(%d,%d) xy=(%d,%d)", point.raw_x, point.raw_y, point.x, point.y);
    }
    if (ui_ok())
        handle_tap(interaction_update(&gesture, point.fingers, point.x, point.y));
}

void front_user_poll(void)
{
    param_diag_t next = param_diag_read();
    if (!next.display_ok)
        return;
    if (next.settings_ok && revision != param_revision())
        refresh_settings();
    if (param_diag_total(&next) != param_diag_total(&shown))
        ui_targets(&next);
    if (next.uptime_s / 60 != shown.uptime_s / 60 || next.touch_errors != shown.touch_errors)
        ui_stats(next.uptime_s / 60, next.touch_errors);
    bool changed = next.audio.state != shown.audio.state;
    // The label may switch from PLAY to RECORD while a finger is down.
    if (changed && gesture.down && gesture.y >= BUTTON_Y && gesture.x < 168)
        gesture.cancelled = true;
    if (changed || next.audio.level != shown.audio.level)
        ui_audio(next.audio);
    shown = next;
    if (ui_ok() && enabled && shown.touch_ok)
        read_touch();
    if (!ui_ok())
        send_event((core_event_t){.type = CORE_EVENT_DISPLAY_ERROR});
}
