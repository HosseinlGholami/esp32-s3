#include "front_user.h"
#include "core_fsm.h"
#include "designed_ui.h"
#include "esp_log.h"
#include "param_diag.h"

static bool online;

static void send(core_event_t event)
{
    esp_err_t err = core_fsm_dispatch(event);
    if (err != ESP_OK)
        ESP_LOGW("front", "event %d failed: %s", event.type, esp_err_to_name(err));
}

static bool sync_page(void)
{
    if (designed_ui_show(core_fsm_page()) == ESP_OK)
        return true;
    online = false;
    send((core_event_t){.type = CORE_EVENT_DISPLAY_ERROR});
    return false;
}

void front_user_init(void)
{
    if (!param_diag_read().display_ok)
        return;
    if (core_fsm_register_pages(designed_ui_page_count()) != ESP_OK) {
        ESP_LOGE("front", "Cannot register UI pages");
        return;
    }
    online = sync_page();
    if (online)
        send((core_event_t){.type = CORE_EVENT_SET_PARAM, .setting = {PARAM_LCD_BACKLIGHT, "1"}});
}

void front_user_poll(void)
{
    if (!online || !sync_page())
        return;

    core_event_type_t event;
    unsigned destination;
    ui_action_t action = designed_ui_poll(&destination);
    if (action >= UI_TARGET_1 && action <= UI_TARGET_5) {
        send((core_event_t){.type = CORE_EVENT_TARGET, .target = action - UI_TARGET_1});
        return;
    }
    switch (action) {
    case UI_NAVIGATE:
        send((core_event_t){.type = CORE_EVENT_NAVIGATE, .page = destination});
        sync_page();
        return;
    case UI_RECORD:
        event = CORE_EVENT_RECORD;
        break;
    case UI_PLAY:
        event = CORE_EVENT_PLAY;
        break;
    case UI_CLEAR:
        event = CORE_EVENT_CLEAR;
        break;
    case UI_TONE:
        event = CORE_EVENT_TONE;
        break;
    case UI_VOLUME_UP:
        event = CORE_EVENT_VOLUME_UP;
        break;
    case UI_VOLUME_DOWN:
        event = CORE_EVENT_VOLUME_DOWN;
        break;
    case UI_TOUCH_ERROR:
        event = CORE_EVENT_TOUCH_ERROR;
        break;
    case UI_DISPLAY_ERROR:
        online = false;
        event = CORE_EVENT_DISPLAY_ERROR;
        break;
    case UI_NONE:
        return;
    default:
        return;
    }
    send((core_event_t){.type = event});
}
