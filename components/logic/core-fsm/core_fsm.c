#include "core_fsm.h"
#include "board.h"
#include "diagnostics.h"
#include "settings.h"

static core_state_t current = DIAGNOSTICS_STATE;
static unsigned active_page = CORE_PAGE_DIAGNOSTICS;
static unsigned page_count;
static param_diag_t snapshot;
static bool initialized;
static bool muted;

void core_fsm_init(void)
{
    if (initialized)
        return;
    diagnostics_init(&snapshot);
    param_diag_publish(&snapshot);
    initialized = true;
}

core_state_t core_fsm_state(void) { return current; }

esp_err_t core_fsm_register_pages(unsigned count)
{
    if (!initialized || page_count)
        return ESP_ERR_INVALID_STATE;
    if (!count)
        return ESP_ERR_INVALID_ARG;
    page_count = count;
    active_page = CORE_PAGE_HOME;
    return ESP_OK;
}

unsigned core_fsm_page(void) { return active_page; }

static esp_err_t navigate(unsigned destination)
{
    if (!page_count || !snapshot.display_ok)
        return ESP_ERR_INVALID_STATE;
    if (destination >= page_count)
        return ESP_ERR_INVALID_ARG;
    active_page = destination;
    return ESP_OK;
}

void core_fsm_tick(void)
{
    if (!initialized)
        return;
    if (snapshot.settings_ok) {
        board_sync_controls();
        bool now = mic_is_muted();
        if (now && !muted)
            diagnostics_audio(DIAG_CLEAR);
        muted = now;
    }
    diagnostics_sample(&snapshot);
    param_diag_publish(&snapshot);
}

static esp_err_t start_audio(diag_command_t command)
{
    int8_t disabled;
    if (!snapshot.display_ok || !snapshot.settings_ok ||
        param_get_int8(PARAM_MIC_MUTED, &disabled) != ESP_OK || disabled)
        return ESP_ERR_INVALID_STATE;
    return diagnostics_audio(command);
}

static esp_err_t handle_diagnostics(core_event_t event)
{
    switch (event.type) {
    case CORE_EVENT_NAVIGATE:
        return navigate(event.page);
    case CORE_EVENT_TARGET:
        if (event.target >= DIAG_TARGETS)
            return ESP_ERR_INVALID_ARG;
        if (snapshot.taps[event.target] < DIAG_TAPS_PER_TARGET)
            ++snapshot.taps[event.target];
        break;
    case CORE_EVENT_TOUCH_ERROR:
        ++snapshot.touch_errors;
        break;
    case CORE_EVENT_DISPLAY_ERROR:
        snapshot.display_ok = false;
        diagnostics_audio(DIAG_CLEAR);
        break;
    case CORE_EVENT_RECORD:
        return start_audio(DIAG_RECORD);
    case CORE_EVENT_PLAY:
        return start_audio(DIAG_PLAY);
    case CORE_EVENT_TONE:
        return start_audio(DIAG_TONE);
    case CORE_EVENT_CLEAR:
        return diagnostics_audio(DIAG_CLEAR);
    case CORE_EVENT_VOLUME_DOWN:
        return core_setting_step_volume(-5);
    case CORE_EVENT_VOLUME_UP:
        return core_setting_step_volume(5);
    case CORE_EVENT_SET_PARAM:
        return core_setting_set(event.setting.key, event.setting.text);
    default:
        return ESP_ERR_INVALID_ARG;
    }
    param_diag_publish(&snapshot);
    return ESP_OK;
}

esp_err_t core_fsm_dispatch(core_event_t event)
{
    if (!initialized)
        return ESP_ERR_INVALID_STATE;
    switch (current) {
    case DIAGNOSTICS_STATE:
        return handle_diagnostics(event);
    default:
        return ESP_ERR_INVALID_STATE;
    }
}
