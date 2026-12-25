#pragma once
#include "esp_err.h"
#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    UI_NONE,
    UI_NAVIGATE,
    UI_TARGET_1,
    UI_TARGET_2,
    UI_TARGET_3,
    UI_TARGET_4,
    UI_TARGET_5,
    UI_AUDIO,
    UI_RECORD,
    UI_PLAY,
    UI_CLEAR,
    UI_TONE,
    UI_VOLUME_DOWN,
    UI_VOLUME_UP,
    UI_DISPLAY_ERROR,
    UI_TOUCH_ERROR
} ui_action_t;

// The owner supplies the approved page. Poll only reports a requested destination.
unsigned designed_ui_page_count(void);
esp_err_t designed_ui_show(unsigned page);
ui_action_t designed_ui_poll(unsigned *destination);

#ifdef __cplusplus
}
#endif
