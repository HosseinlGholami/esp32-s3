#include "designed_ui.h"
#include "layout.h"
#include "lcd.h"
#include "param.h"
#include "param_diag.h"
#include "touch.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static param_diag_t diag;
static touch_point_t point;
static bool muted;
static const page_t *shown;
static bool down = true, cancelled = true;
static uint32_t revision;
static uint16_t strip[LCD_W * 8];

static const char *diagnostic_text(int key, char *buf)
{
    static const char *const audio[] = {"NO AUDIO", "RECORD", "REC 2S", "PLAY",
                                        "PLAYING",  "ERROR",  "TESTING"};
    switch (key) {
    case DIAG_AUDIO:
        return muted ? "MUTED" : audio[diag.audio.state];
    case DIAG_MEMORY:
        snprintf(buf, PARAM_STRING_CAPACITY, "FLASH %uM RAM %uM", diag.flash_mb, diag.ram_mb);
        break;
    case DIAG_STATUS:
        snprintf(buf, PARAM_STRING_CAPACITY, "TOUCH %s CODEC %s", diag.touch_ok ? "OK" : "ERR",
                 diag.codec_ok ? "OK" : "ERR");
        break;
    case DIAG_RAW:
        snprintf(buf, PARAM_STRING_CAPACITY, "RAW %3d %3d", point.raw_x, point.raw_y);
        break;
    case DIAG_XY:
        snprintf(buf, PARAM_STRING_CAPACITY, "XY  %3d %3d", point.x, point.y);
        break;
    case DIAG_TAPS:
        snprintf(buf, PARAM_STRING_CAPACITY, "TAPS %u/15", param_diag_total(&diag));
        break;
    case DIAG_STATS:
        snprintf(buf, PARAM_STRING_CAPACITY, "%03uM ERR%03u", diag.uptime_s / 60 % 1000,
                 diag.touch_errors > 999 ? 999 : diag.touch_errors);
        break;
    case DIAG_LEVEL:
        snprintf(buf, PARAM_STRING_CAPACITY, "%u",
                 diag.audio.level >= 32768 ? 100 : diag.audio.level * 100 / 32768);
        break;
    default:
        snprintf(buf, PARAM_STRING_CAPACITY, "%d", key - DIAG_TARGET_1 + 1);
    }
    return buf;
}

static const char *content(const widget_t *w, char *buf)
{
    if (w->param < 0)
        return w->text;
    if (w->param >= PARAM_COUNT)
        return diagnostic_text(w->param, buf);
    ParamKey_e key = w->param;
    ParamValue_u v;
    switch (param_info(key)->type) {
    case PARAM_TYPE_STRING:
        if (param_get_string(key, buf, PARAM_STRING_CAPACITY) == ESP_OK)
            return buf;
        break;
    case PARAM_TYPE_INT8:
        if (param_get_int8(key, &v.i8) == ESP_OK) {
            snprintf(buf, PARAM_STRING_CAPACITY, "%d", v.i8);
            return buf;
        }
        break;
    case PARAM_TYPE_INT16:
        if (param_get_int16(key, &v.i16) == ESP_OK) {
            snprintf(buf, PARAM_STRING_CAPACITY, "%d", v.i16);
            return buf;
        }
        break;
    case PARAM_TYPE_INT32:
        if (param_get_int32(key, &v.i32) == ESP_OK) {
            snprintf(buf, PARAM_STRING_CAPACITY, "%ld", (long)v.i32);
            return buf;
        }
        break;
    }
    return w->text;
}

static int chart_y(const widget_t *w, int x)
{
    int span = w->w > 1 ? w->w - 1 : 1;
    int t = x * (w->count - 1), i = t / span, f = t % span;
    int n = w->points[i] * (span - f);
    if (f)
        n += w->points[i + 1] * f;
    return w->h - 1 - n * (w->h - 1) / (span * 100);
}

static esp_err_t draw_widget(const widget_t *w)
{
    char buf[PARAM_STRING_CAPACITY];
    const char *s = content(w, buf);
    int scale = w->scale;
    int len = strlen(s);
    if (len > w->w / (6 * scale))
        len = w->w / (6 * scale);
    int start = (w->w - len * 6 * scale) * w->align / 2;
    int top = (w->h - 7 * scale) / 2;
    int target = w->param - DIAG_TARGET_1;
    int value = (w->param == PARAM_SPEAKER_VOLUME || w->param == DIAG_LEVEL) ? atoi(s) : w->value;
    for (int row = 0; row < w->h; row += 8) {
        int rows = w->h - row < 8 ? w->h - row : 8;
        for (int x = 0; x < w->w; ++x) {
            int a = 0, b = 0;
            if (w->kind == W_CHART) {
                a = chart_y(w, x ? x - 1 : x);
                b = chart_y(w, x);
            }
            for (int j = 0; j < rows; ++j) {
                int y = row + j;
                bool ink = w->kind == W_LINE;
                if (w->kind == W_CHART)
                    ink = y >= (a < b ? a : b) - 1 && y <= (a > b ? a : b);
                if (w->kind == W_BAR)
                    ink = x < w->w * value / 100;
                if ((w->kind == W_LABEL || w->kind == W_BUTTON) && x >= start && y >= top &&
                    y < top + 7 * scale) {
                    int col = (x - start) / scale;
                    if (col / 6 < len && col % 6 < 5) {
                        int c = toupper((unsigned char)s[col / 6]);
                        ink = c < 128 && (designed_font[c][col % 6] & (1u << ((y - top) / scale)));
                    }
                }
                if (target >= 0 && target < DIAG_TARGETS && y >= w->h - 8 && y < w->h - 5) {
                    int offset = x - w->w / 2 + 13;
                    if (offset >= 0 && offset < 26 && offset % 10 < 6)
                        ink = offset / 10 < diag.taps[target];
                }
                strip[j * w->w + x] = ink ? w->fg : w->bg;
            }
        }
        esp_err_t err = lcd_draw_rect(w->x, w->y + row, w->w, rows, strip);
        if (err != ESP_OK)
            return err;
    }
    return ESP_OK;
}

static esp_err_t draw_page(const page_t *page)
{
    uint32_t version = param_revision();
    diag = param_diag_read();
    int8_t disabled = 1;
    muted = param_get_int8(PARAM_MIC_MUTED, &disabled) != ESP_OK || disabled;
    esp_err_t err = lcd_fill_rect(0, 0, LCD_W, LCD_H, page->bg);
    for (int i = 0; err == ESP_OK && i < page->count; ++i)
        err = draw_widget(&page->widgets[i]);
    if (err == ESP_OK)
        revision = version;
    return err;
}

unsigned designed_ui_page_count(void) { return designed_page_count; }

esp_err_t designed_ui_show(unsigned page)
{
    if (page >= designed_page_count)
        return ESP_ERR_INVALID_ARG;
    const page_t *requested = &designed_pages[page];
    if (requested == shown)
        return ESP_OK;
    // A held contact on the old page cannot activate the new one.
    if (down)
        cancelled = true;
    esp_err_t err = draw_page(requested);
    if (err == ESP_OK)
        shown = requested;
    return err;
}

// Redraw changed live fields without clearing the LCD on every audio block.
static esp_err_t update_live(bool contact)
{
    param_diag_t old = diag;
    diag = param_diag_read();
    const page_t *page = shown;
    bool dirty[80] = {0}; // same widget limit as UI Designer
    for (int i = 0; i < page->count; i++) {
        const widget_t *w = &page->widgets[i];
        switch (w->param) {
        case DIAG_RAW:
        case DIAG_XY:
            dirty[i] = contact;
            break;
        case DIAG_AUDIO:
            dirty[i] = old.audio.state != diag.audio.state;
            break;
        case DIAG_LEVEL:
            dirty[i] = old.audio.level != diag.audio.level;
            break;
        case DIAG_STATS:
            dirty[i] =
                old.uptime_s / 60 != diag.uptime_s / 60 || old.touch_errors != diag.touch_errors;
            break;
        case DIAG_TAPS:
            dirty[i] = param_diag_total(&old) != param_diag_total(&diag);
            break;
        default:
            if (w->param >= DIAG_TARGET_1 && w->param <= DIAG_TARGET_5) {
                int n = w->param - DIAG_TARGET_1;
                dirty[i] = old.taps[n] != diag.taps[n];
            }
        }
        // Restore any foreground widgets that overlap a refreshed field.
        for (int j = 0; j < i && !dirty[i]; j++) {
            if (!dirty[j])
                continue;
            const widget_t *a = &page->widgets[j];
            dirty[i] = a->x < w->x + w->w && w->x < a->x + a->w && a->y < w->y + w->h &&
                       w->y < a->y + a->h;
        }
        if (dirty[i] && draw_widget(w) != ESP_OK)
            return ESP_FAIL;
    }
    return ESP_OK;
}

static ui_action_t activate(int x, int y, unsigned *destination)
{
    const page_t *p = shown;
    for (int i = p->count - 1; i >= 0; --i) {
        const widget_t *w = &p->widgets[i];
        if (x < w->x || x >= w->x + w->w || y < w->y || y >= w->y + w->h)
            continue;
        if (w->target >= 0) {
            *destination = (unsigned)w->target;
            return UI_NAVIGATE;
        }
        if (w->event == UI_AUDIO) {
            if (muted)
                return UI_NONE;
            if (diag.audio.state == AUDIO_READY)
                return UI_PLAY;
            return diag.audio.state == AUDIO_IDLE ? UI_RECORD : UI_NONE;
        }
        if (w->event >= 0)
            return (ui_action_t)w->event;
        break;
    }
    return UI_NONE;
}

ui_action_t designed_ui_poll(unsigned *destination)
{
    if (!shown || !destination)
        return UI_NONE;
    static int x, y;
    if (revision != param_revision()) {
        esp_err_t err = draw_page(shown);
        if (err != ESP_OK)
            return UI_DISPLAY_ERROR;
    }
    int8_t input = 0, light = 0;
    if (param_get_int8(PARAM_TOUCH_ENABLED, &input) != ESP_OK ||
        param_get_int8(PARAM_LCD_BACKLIGHT, &light) != ESP_OK || !input || !light) {
        down = cancelled = true;
        return UI_NONE;
    }
    touch_point_t p = {0};
    esp_err_t err = touch_read(&p);
    if (err != ESP_OK || p.fingers > 1) {
        down = cancelled = true;
        return err == ESP_OK ? UI_NONE : UI_TOUCH_ERROR;
    }
    bool contact = p.fingers && !down;
    if (contact)
        point = p;
    audio_state_t previous = diag.audio.state;
    if (update_live(contact) != ESP_OK)
        return UI_DISPLAY_ERROR;
    // A held Play button cannot become a Record action as a clip expires.
    if (down && previous != diag.audio.state)
        cancelled = true;
    if (p.fingers) {
        if (!down) {
            down = true;
            x = p.x;
            y = p.y;
        }
        if (abs(x - p.x) > 12 || abs(y - p.y) > 12)
            cancelled = true;
    } else {
        bool tap = down && !cancelled;
        down = cancelled = false;
        if (tap)
            return activate(x, y, destination);
    }
    return UI_NONE;
}
