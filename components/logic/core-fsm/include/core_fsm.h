#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include "esp_err.h"
#include "param.h"
#ifdef __cplusplus
extern "C" {
#endif

typedef enum { DIAGNOSTICS_STATE } core_state_t;

// Page IDs match the device project. Other designs may declare more pages.
enum {
    CORE_PAGE_HOME = 0,
    CORE_PAGE_SETTINGS = 1,     // menu: Connection / Update Rate / Diagnostics
    CORE_PAGE_CONNECTION = 2,   // Wi-Fi SSID/password + OTA URL/server
    CORE_PAGE_UPDATE_RATE = 3,  // price polling interval
    CORE_PAGE_DIAGNOSTICS = 4,
};

typedef enum {
    CORE_EVENT_TARGET,
    CORE_EVENT_RECORD,
    CORE_EVENT_PLAY,
    CORE_EVENT_TONE,
    CORE_EVENT_CLEAR,
    CORE_EVENT_VOLUME_DOWN,
    CORE_EVENT_VOLUME_UP,
    CORE_EVENT_SET_PARAM,
    CORE_EVENT_TOUCH_ERROR,
    CORE_EVENT_DISPLAY_ERROR,
    CORE_EVENT_NAVIGATE,
    CORE_EVENT_WIFI_SCAN,
    CORE_EVENT_WIFI_SELECT,
    CORE_EVENT_WIFI_FIELD,  // stage one field's text into the draft; .setting selects ssid/password
    CORE_EVENT_WIFI_SAVE,   // validate + commit the draft, then start a connect attempt
    CORE_EVENT_WIFI_CANCEL, // discard draft edits
    CORE_EVENT_OTA_FIELD,   // stage one field's text into the OTA draft; .setting selects url/server
    CORE_EVENT_RATE_DOWN,   // decrease PARAM_MARKET_POLL_S by one step
    CORE_EVENT_RATE_UP,     // increase PARAM_MARKET_POLL_S by one step
} core_event_type_t;

typedef struct {
    core_event_type_t type;
    union {
        unsigned network_index;
        unsigned page;   // requested destination for CORE_EVENT_NAVIGATE
        unsigned target; // zero based
        struct {
            ParamKey_e key;
            const char *text; // borrowed until dispatch returns
        } setting;
    };
} core_event_t;

// Single owner task. Dispatch is synchronous. Audio work runs separately.
void core_fsm_init(void);
core_state_t core_fsm_state(void);
// Register the generated layout once after initialization. The M1 screen skips this.
esp_err_t core_fsm_register_pages(unsigned count);
unsigned core_fsm_page(void);
esp_err_t core_fsm_dispatch(core_event_t event);
void core_fsm_tick(void);

#ifdef __cplusplus
}
#endif
