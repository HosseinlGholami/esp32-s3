#include "core_fsm.h"
#include "wifi_draft.h"
#include "param.h"
#include "diagnostics.h"
#include "storage.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// Host-only checks for the Wi-Fi draft/staging layer. No display, touch or
// esp_wifi dependency: this exercises core_fsm's dispatch of the WIFI_FIELD/
// WIFI_SAVE/WIFI_CANCEL events and wifi_draft's own commit/discard behavior.

static unsigned commits;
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
void diagnostics_sample(param_diag_t *s) { (void)s; }
esp_err_t diagnostics_audio(diag_command_t command) { (void)command; return ESP_OK; }
bool mic_is_muted(void) { return false; }
esp_err_t board_sync_controls(void) { return ESP_OK; }

static esp_err_t field(ParamKey_e key, const char *text)
{
    return core_fsm_dispatch((core_event_t){.type = CORE_EVENT_WIFI_FIELD, .setting = {key, text}});
}

int main(void)
{
    core_fsm_init();

    // 1. A fresh draft reflects the persisted (factory default) values, not dirty.
    assert(wifi_draft_begin() == ESP_OK);
    assert(strcmp(wifi_draft_get()->ssid, "") == 0);
    assert(strcmp(wifi_draft_get()->password, "") == 0);
    assert(!wifi_draft_get()->dirty);

    // 2. Editing stages in RAM only; param/NVS are untouched until Save.
    assert(field(PARAM_WIFI_SSID, "MyNetwork") == ESP_OK);
    assert(field(PARAM_WIFI_PASSWORD, "hunter2Secret") == ESP_OK);
    assert(wifi_draft_get()->dirty);
    assert(strcmp(wifi_draft_get()->ssid, "MyNetwork") == 0);
    assert(strcmp(wifi_draft_get()->password, "hunter2Secret") == 0);
    char persisted[PARAM_STRING_CAPACITY];
    assert(param_get_string(PARAM_WIFI_SSID, persisted, sizeof(persisted)) == ESP_OK);
    assert(strcmp(persisted, "") == 0);
    assert(commits == 0);

    // 3. Cancel discards the edit; a later begin reloads the still-unsaved persisted value.
    assert(core_fsm_dispatch((core_event_t){.type = CORE_EVENT_WIFI_CANCEL}) == ESP_OK);
    assert(wifi_draft_begin() == ESP_OK);
    assert(strcmp(wifi_draft_get()->ssid, "") == 0);
    assert(commits == 0);

    // 4. Save commits both fields exactly once each.
    assert(field(PARAM_WIFI_SSID, "MyNetwork") == ESP_OK);
    assert(field(PARAM_WIFI_PASSWORD, "hunter2Secret") == ESP_OK);
    assert(core_fsm_dispatch((core_event_t){.type = CORE_EVENT_WIFI_SAVE}) == ESP_OK);
    assert(commits == 2);
    assert(!wifi_draft_get()->dirty);
    assert(param_get_string(PARAM_WIFI_SSID, persisted, sizeof(persisted)) == ESP_OK);
    assert(strcmp(persisted, "MyNetwork") == 0);
    assert(param_get_string(PARAM_WIFI_PASSWORD, persisted, sizeof(persisted)) == ESP_OK);
    assert(strcmp(persisted, "hunter2Secret") == 0);

    // 5. An over-length password is rejected before any commit; the draft is unchanged.
    char oversize[WIFI_DRAFT_PASSWORD_CAP + 8];
    memset(oversize, 'x', sizeof(oversize) - 1);
    oversize[sizeof(oversize) - 1] = 0;
    unsigned commits_before = commits;
    assert(field(PARAM_WIFI_PASSWORD, oversize) == ESP_ERR_INVALID_SIZE);
    assert(strcmp(wifi_draft_get()->password, "hunter2Secret") == 0);
    assert(commits == commits_before);

    // Mixed case must round-trip exactly: the password is stored byte-correct.
    assert(field(PARAM_WIFI_PASSWORD, "MixedCase123") == ESP_OK);
    assert(strcmp(wifi_draft_get()->password, "MixedCase123") == 0);

    puts("PASS: wifi draft staging, cancel discards, save commits, oversize rejected, case preserved");
}
