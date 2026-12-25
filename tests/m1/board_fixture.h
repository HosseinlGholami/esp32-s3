#pragma once
// Host-only checks. No serial port or ESP-IDF environment required.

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
