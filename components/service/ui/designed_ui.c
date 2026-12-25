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
static bool muted, picker_open;
static const page_t *shown;
static bool down = true, cancelled = true;
static uint32_t revision;
static uint16_t strip[LCD_W * 8];
// Set by the keyboard overlay while a W_TEXTFIELD is open, so its box shows a caret.
static const widget_t *editing;

// The Connection page's SSID/password/OTA-URL/OTA-server fields are spliced in at
// runtime rather than generated, because a runtime-editable text buffer cannot be
// expressed in the UI Designer's static widget_t[] model. These indices document a
// fragile but explicit convention with 3-front-end/connection/page.json: the
// generator lays out that page's widgets in source order, and the four placeholder
// panels marking where the real fields go are widgets[4] (SSID), [6] (password), [8]
// (OTA URL) and [10] (OTA server). Editing that page.json's widget order requires
// updating these indices to match.
// CONNECTION_PAGE must match CORE_PAGE_CONNECTION in core_fsm.h - kept as a plain
// local constant, not a #include, so this service component has no dependency on the
// logic layer (same reasoning as the plain wifi_state/market_state fields in param_diag.h).
enum {
    CONNECTION_PAGE = 2,
    CONNECTION_SSID_INDEX = 4,
    CONNECTION_PASSWORD_INDEX = 6,
    CONNECTION_OTA_URL_INDEX = 8,
    CONNECTION_OTA_SERVER_INDEX = 10,
};
static widget_t connection_overlay[16]; // mutable copy of designed_pages[CONNECTION_PAGE]
static page_t connection_page_overlay;
static bool connection_overlay_ready;
static char *wifi_ssid_buf;
static size_t wifi_ssid_cap;
static char *wifi_password_buf;
static size_t wifi_password_cap;
static char *ota_url_buf;
static size_t ota_url_cap;
static char *ota_server_buf;
static size_t ota_server_cap;

// Same splice technique for the Home page's gold price chart: widgets[5] in
// 3-front-end/home/page.json's source order is the W_CHART widget. Its .points/.count
// are copied from the live market snapshot each time the chart data changes.
enum { HOME_PAGE = 0, HOME_CHART_INDEX = 5 };
static widget_t home_overlay[16];
static page_t home_page_overlay;
static bool home_overlay_ready;
static uint8_t home_chart_count;

void designed_ui_bind_wifi_fields(char *ssid, size_t ssid_cap, char *password, size_t password_cap)
{
    wifi_ssid_buf = ssid;
    wifi_ssid_cap = ssid_cap;
    wifi_password_buf = password;
    wifi_password_cap = password_cap;
}

void designed_ui_bind_ota_fields(char *url, size_t url_cap, char *server, size_t server_cap)
{
    ota_url_buf = url;
    ota_url_cap = url_cap;
    ota_server_buf = server;
    ota_server_cap = server_cap;
}

static void splice_field(widget_t *overlay, int index, int count, int param, char *buf,
                          size_t cap, bool mask)
{
    if (index >= count || !buf)
        return;
    overlay[index].kind = W_TEXTFIELD;
    overlay[index].param = param;
    overlay[index].buffer = buf;
    overlay[index].buffer_cap = cap;
    overlay[index].mask = mask;
}

// Builds (once) a mutable copy of the generated Connection page with its four
// placeholder panels patched into real W_TEXTFIELD widgets bound to the Wi-Fi/OTA
// draft buffers. Only called with CONNECTION_PAGE already bounds-checked against
// designed_page_count by the caller (designed_ui_show).
static const page_t *connection_page(void)
{
    if (connection_overlay_ready)
        return &connection_page_overlay;
    const page_t *source = &designed_pages[CONNECTION_PAGE];
    int count = source->count < 16 ? source->count : 16;
    for (int i = 0; i < count; ++i)
        connection_overlay[i] = source->widgets[i];
    splice_field(connection_overlay, CONNECTION_SSID_INDEX, count, PARAM_WIFI_SSID,
                 wifi_ssid_buf, wifi_ssid_cap, false);
    splice_field(connection_overlay, CONNECTION_PASSWORD_INDEX, count, PARAM_WIFI_PASSWORD,
                 wifi_password_buf, wifi_password_cap, true);
    splice_field(connection_overlay, CONNECTION_OTA_URL_INDEX, count, PARAM_OTA_URL,
                 ota_url_buf, ota_url_cap, false);
    splice_field(connection_overlay, CONNECTION_OTA_SERVER_INDEX, count, PARAM_OTA_SERVER,
                 ota_server_buf, ota_server_cap, false);
    connection_page_overlay = (page_t){source->bg, count, connection_overlay};
    connection_overlay_ready = true;
    return &connection_page_overlay;
}

// Builds (once) a mutable copy of the generated Home page. Only called with HOME_PAGE
// already bounds-checked against designed_page_count by the caller (designed_ui_show).
static const page_t *home_page(void)
{
    if (home_overlay_ready)
        return &home_page_overlay;
    const page_t *source = &designed_pages[HOME_PAGE];
    int count = source->count < 16 ? source->count : 16;
    for (int i = 0; i < count; ++i)
        home_overlay[i] = source->widgets[i];
    home_page_overlay = (page_t){source->bg, count, home_overlay};
    home_overlay_ready = true;
    return &home_page_overlay;
}

// Copies the latest market chart snapshot into the Home page's chart widget. Returns
// true if the points actually changed, so the caller knows whether to redraw.
static bool refresh_home_chart(const param_diag_t *d)
{
    if (!home_overlay_ready || !d->chart_count || d->chart_count == home_chart_count)
        return false;
    widget_t *w = &home_overlay[HOME_CHART_INDEX];
    if (w->kind != W_CHART)
        return false;
    uint8_t n = d->chart_count < sizeof(w->points) ? d->chart_count : sizeof(w->points);
    memcpy(w->points, d->chart, n);
    w->count = n;
    home_chart_count = d->chart_count;
    return true;
}

// Formats a Toman price with thousand separators, e.g. 249364 -> "249,364 T".
static const char *toman(uint32_t price)
{
    static char out[24];
    char digits[16];
    int n = snprintf(digits, sizeof(digits), "%lu", (unsigned long)price);
    char *w = out;
    for (int i = 0; i < n; ++i) {
        if (i && (n - i) % 3 == 0)
            *w++ = ',';
        *w++ = digits[i];
    }
    *w++ = ' ';
    *w++ = 'T';
    *w = 0;
    return out;
}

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
    case DIAG_WIFI:
        // wifi_state mirrors wifi_service_state_t: 0 idle, 1 connecting, 2 connected, 3 failed.
        switch (diag.wifi_state) {
        case 1:
            return "WIFI CONNECTING";
        case 2:
            snprintf(buf, PARAM_STRING_CAPACITY, "WIFI OK %ddBM", diag.wifi_rssi);
            return buf;
        case 3:
            if (diag.wifi_reason == 201)
                return "WIFI NO AP 201";
            if (diag.wifi_reason) {
                snprintf(buf, PARAM_STRING_CAPACITY, "WIFI FAILED %u", diag.wifi_reason);
                return buf;
            }
            return "WIFI FAILED";
        default:
            return "WIFI OFF";
        }
    case DIAG_GOLD:
        if (!diag.market_state)
            return "GOLD -- T";
        snprintf(buf, PARAM_STRING_CAPACITY, "%s", toman(diag.gold_price));
        return buf;
    case DIAG_SILVER:
        if (!diag.market_state)
            return "SILVER -- T";
        snprintf(buf, PARAM_STRING_CAPACITY, "%s", toman(diag.silver_price));
        return buf;
    default:
        snprintf(buf, PARAM_STRING_CAPACITY, "%d", key - DIAG_TARGET_1 + 1);
    }
    return buf;
}

static const char *content(const widget_t *w, char *buf)
{
    if (w->kind == W_TEXTFIELD) {
        if (!w->buffer)
            return "";
        if (!w->mask)
            return w->buffer;
        size_t n = strlen(w->buffer);
        if (n >= PARAM_STRING_CAPACITY)
            n = PARAM_STRING_CAPACITY - 1;
        memset(buf, '-', n);
        buf[n] = 0;
        return buf;
    }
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

// Credentials and URLs are case-sensitive. Preserve the case of text fields and
// keyboard keys while keeping the generated uppercase font for static labels.
static const uint8_t *input_glyph(unsigned char c)
{
    static const uint8_t lower[26][5] = {
        {32,84,84,84,120}, {127,72,68,68,56}, {56,68,68,68,32},
        {56,68,68,72,127}, {56,84,84,84,24}, {8,126,9,1,2},
        {12,82,82,82,62}, {127,8,4,4,120}, {0,68,125,64,0},
        {32,64,68,61,0}, {127,16,40,68,0}, {0,65,127,64,0},
        {124,4,24,4,120}, {124,8,4,4,120}, {56,68,68,68,56},
        {126,18,18,18,12}, {12,18,18,20,126}, {124,8,4,4,8},
        {72,84,84,84,32}, {4,63,68,64,32}, {60,64,64,32,124},
        {28,32,64,32,28}, {60,64,48,64,60}, {68,40,16,40,68},
        {14,80,80,80,62}, {68,100,84,76,68}
    };
    if (c >= 'a' && c <= 'z')
        return lower[c - 'a'];
    return designed_font[c < 128 ? c : '?'];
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
                if ((w->kind == W_LABEL || w->kind == W_BUTTON || w->kind == W_TEXTFIELD) &&
                    x >= start && y >= top && y < top + 7 * scale) {
                    int col = (x - start) / scale;
                    if (col / 6 < len && col % 6 < 5) {
                        unsigned char c = s[col / 6];
                        if (w->kind != W_TEXTFIELD && !picker_open)
                            c = toupper(c);
                        ink = input_glyph(c)[col % 6] & (1u << ((y - top) / scale));
                    } else if (editing && w->x == editing->x && w->y == editing->y &&
                               col / 6 == len && col % 6 < 1) {
                        ink = true; // caret: one solid column right after the last character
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
    const page_t *requested = page == CONNECTION_PAGE ? connection_page()
                             : page == HOME_PAGE       ? home_page()
                                                        : &designed_pages[page];
    if (page == HOME_PAGE) {
        param_diag_t fresh = param_diag_read();
        if (refresh_home_chart(&fresh))
            diag = fresh; // keep draw_page()'s upcoming read consistent with the chart it paints
    }
    if (requested == shown)
        return ESP_OK;
    picker_open = false;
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
        case DIAG_WIFI:
            dirty[i] = old.wifi_state != diag.wifi_state || old.wifi_rssi != diag.wifi_rssi ||
                       old.wifi_reason != diag.wifi_reason;
            break;
        case DIAG_GOLD:
            dirty[i] = old.market_state != diag.market_state || old.gold_price != diag.gold_price;
            break;
        case DIAG_SILVER:
            dirty[i] = old.market_state != diag.market_state || old.silver_price != diag.silver_price;
            break;
        default:
            if (w->kind == W_CHART && page == &home_page_overlay && refresh_home_chart(&diag))
                dirty[i] = true;
            else if (w->param >= DIAG_TARGET_1 && w->param <= DIAG_TARGET_5) {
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

// Keyboard overlay: drawn over the current page's pixels, outside the page_t model, so
// core_fsm's page/navigation contract stays unaware of it. Key codes below DONE/CANCEL/
// SHIFT/BACKSPACE/SPACE are plain ASCII (lowercase when shift is off, matching the common
// un-shifted-lowercase convention). Key labels match the bytes that will be entered.
enum { KEY_DONE = -1, KEY_CANCEL = -2, KEY_SHIFT = -3, KEY_BACKSPACE = -4, KEY_SPACE = ' ' };
typedef struct { int x, y, w, h, code; const char *label; } key_t;
#define ROW_H 36
#define KEY_W 24
static const key_t keyboard_keys[] = {
    {0, 0, 24, 24, 'q', NULL}, {24, 0, 24, 24, 'w', NULL}, {48, 0, 24, 24, 'e', NULL}, {72, 0, 24, 24, 'r', NULL},
    {96, 0, 24, 24, 't', NULL}, {120, 0, 24, 24, 'y', NULL}, {144, 0, 24, 24, 'u', NULL}, {168, 0, 24, 24, 'i', NULL},
    {192, 0, 24, 24, 'o', NULL}, {216, 0, 24, 24, 'p', NULL},
    {0, 24, 24, 24, 'a', NULL}, {24, 24, 24, 24, 's', NULL}, {48, 24, 24, 24, 'd', NULL}, {72, 24, 24, 24, 'f', NULL},
    {96, 24, 24, 24, 'g', NULL}, {120, 24, 24, 24, 'h', NULL}, {144, 24, 24, 24, 'j', NULL}, {168, 24, 24, 24, 'k', NULL},
    {192, 24, 24, 24, 'l', NULL}, {216, 24, 24, 24, '-', NULL},
    {0, 48, 24, 24, 'z', NULL}, {24, 48, 24, 24, 'x', NULL}, {48, 48, 24, 24, 'c', NULL}, {72, 48, 24, 24, 'v', NULL},
    {96, 48, 24, 24, 'b', NULL}, {120, 48, 24, 24, 'n', NULL}, {144, 48, 24, 24, 'm', NULL}, {168, 48, 24, 24, '_', NULL},
    {192, 48, 24, 24, '.', NULL}, {216, 48, 24, 24, '!', NULL},
    {0, 72, 24, 24, '1', NULL}, {24, 72, 24, 24, '2', NULL}, {48, 72, 24, 24, '3', NULL}, {72, 72, 24, 24, '4', NULL},
    {96, 72, 24, 24, '5', NULL}, {120, 72, 24, 24, '6', NULL}, {144, 72, 24, 24, '7', NULL}, {168, 72, 24, 24, '8', NULL},
    {192, 72, 24, 24, '9', NULL}, {216, 72, 24, 24, '0', NULL},
    {0, 96, 48, 32, KEY_SHIFT, "SHIFT"}, {48, 96, 96, 32, KEY_SPACE, "SPACE"},
    {144, 96, 96, 32, KEY_BACKSPACE, "DEL"},
    {0, 128, 120, 28, KEY_CANCEL, "CANCEL"}, {120, 128, 120, 28, KEY_DONE, "DONE"},
};
// Bottom portion of the 240x320 display. Content above is exactly 156px tall
// (last row ends at y=128+28=156), so KEYBOARD_Y + KEYBOARD_H must equal LCD_H (320).
enum { KEYBOARD_Y = 164, KEYBOARD_H = 156 };

// Matches core-fsm's ota_draft.h OTA_DRAFT_URL_CAP, the largest of the Connection
// page's four field buffers. Kept as a plain local constant, not a #include, so this
// service component has no dependency on the logic layer.
enum { EDITING_BUF_CAP = 128 };
static bool keyboard_open;
static bool restore_page;
static bool keyboard_shift;
static const widget_t *keyboard_target;
static char editing_buf[EDITING_BUF_CAP];

static esp_err_t draw_key(const key_t *k, bool invert)
{
    char label[2] = {(char)(k->code > 0 ? (keyboard_shift ? toupper(k->code) : k->code) : 0), 0};
    const char *text = k->label ? k->label : label;
    uint16_t fg = invert ? 0x0000 : 0xffff, bg = invert ? 0xffff : 0x1948;
    int scale = 1;
    int len = strlen(text);
    int start = (k->w - len * 6 * scale) / 2;
    int top = (k->h - 7 * scale) / 2;
    for (int row = 0; row < k->h; row += 8) {
        int rows = k->h - row < 8 ? k->h - row : 8;
        for (int x = 0; x < k->w; ++x)
            for (int j = 0; j < rows; ++j) {
                int y = row + j;
                bool ink = false;
                if (x >= start && y >= top && y < top + 7 * scale) {
                    int col = (x - start) / scale;
                    if (col / 6 < len && col % 6 < 5) {
                        ink = input_glyph(text[col / 6])[col % 6] & (1u << ((y - top) / scale));
                    }
                }
                strip[j * k->w + x] = ink ? fg : bg;
            }
        esp_err_t err = lcd_draw_rect(k->x, KEYBOARD_Y + k->y + row, k->w, rows, strip);
        if (err != ESP_OK)
            return err;
    }
    return ESP_OK;
}

static esp_err_t draw_keyboard(void)
{
    esp_err_t err = lcd_fill_rect(0, KEYBOARD_Y, LCD_W, KEYBOARD_H, 0x1948);
    for (size_t i = 0; err == ESP_OK && i < sizeof(keyboard_keys) / sizeof(keyboard_keys[0]); ++i)
        err = draw_key(&keyboard_keys[i], keyboard_keys[i].code == KEY_SHIFT && keyboard_shift);
    return err;
}

// Redraws the field being edited so each keypress is visible immediately, without
// touching the real draft buffer (that only happens on Done, via designer_front.c).
static esp_err_t draw_editing_field(void)
{
    if (!keyboard_target)
        return ESP_OK;
    widget_t live = *keyboard_target;
    live.buffer = editing_buf;
    live.buffer_cap = sizeof(editing_buf);
    return draw_widget(&live);
}

static esp_err_t open_keyboard(const widget_t *w)
{
    keyboard_target = w;
    keyboard_shift = false;
    strncpy(editing_buf, w->buffer ? w->buffer : "", sizeof(editing_buf) - 1);
    editing_buf[sizeof(editing_buf) - 1] = 0;
    editing = w;
    esp_err_t err = draw_keyboard();
    return err == ESP_OK ? draw_editing_field() : err;
}

static ui_action_t close_keyboard(bool commit, unsigned *destination)
{
    keyboard_open = false;
    editing = NULL;
    const widget_t *w = keyboard_target;
    keyboard_target = NULL;
    restore_page = true; // Redraw after the core has applied the edited field.
    if (!commit || !w)
        return UI_NONE;
    *destination = (unsigned)w->param;
    return (w->param == PARAM_OTA_URL || w->param == PARAM_OTA_SERVER) ? UI_OTA_FIELD
                                                                        : UI_WIFI_FIELD;
}

const char *designed_ui_wifi_text(void) { return editing_buf; }

static ui_action_t keyboard_hit(int x, int y, unsigned *destination)
{
    int ky = y - KEYBOARD_Y;
    if (ky < 0)
        return UI_NONE;
    for (size_t i = 0; i < sizeof(keyboard_keys) / sizeof(keyboard_keys[0]); ++i) {
        const key_t *k = &keyboard_keys[i];
        if (x < k->x || x >= k->x + k->w || ky < k->y || ky >= k->y + k->h)
            continue;
        size_t n = strlen(editing_buf);
        switch (k->code) {
        case KEY_DONE:
            return close_keyboard(true, destination);
        case KEY_CANCEL:
            return close_keyboard(false, destination);
        case KEY_SHIFT:
            keyboard_shift = !keyboard_shift;
            draw_keyboard();
            break;
        case KEY_BACKSPACE:
            if (n)
                editing_buf[n - 1] = 0;
            draw_editing_field();
            break;
        default:
            if (n + 1 < sizeof(editing_buf) && n + 1 < keyboard_target->buffer_cap) {
                int c = k->code == KEY_SPACE ? ' ' : keyboard_shift ? toupper(k->code) : k->code;
                editing_buf[n] = (char)c;
                editing_buf[n + 1] = 0;
                draw_editing_field();
            }
        }
        return UI_NONE;
    }
    return UI_NONE;
}

enum { PICKER_ROWS = 5, PICKER_TOP = 40, PICKER_HEIGHT = 46, PICKER_BAR = 276 };
static const wifi_networks_t *networks;
static int painted_state;
static unsigned first_network;

void designed_ui_bind_networks(const wifi_networks_t *snapshot)
{
    networks = snapshot;
}

static esp_err_t picker_label(int x, int y, int width, int height, const char *label,
                              int scale, uint16_t fg, uint16_t bg)
{
    widget_t w = {.kind = W_LABEL, .text = label, .param = -1, .x = x, .y = y,
                  .w = width, .h = height, .scale = scale, .align = 1, .fg = fg, .bg = bg};
    return draw_widget(&w);
}

static esp_err_t draw_picker(void)
{
    const uint16_t bg = 0x10a4, card = 0x1948, mint = 0x4735;
    bool ready = networks->state == NETWORK_READY;
    unsigned count = ready ? networks->count : 0;
    if (first_network >= count)
        first_network = 0;
    char line[36];
    snprintf(line, sizeof(line), "WI-FI  %u/%u", first_network / PICKER_ROWS + 1,
             count ? (count + PICKER_ROWS - 1) / PICKER_ROWS : 1);
    esp_err_t err = lcd_fill_rect(0, 0, LCD_W, LCD_H, bg);
    if (!err)
        err = picker_label(0, 0, LCD_W, 38, line, 2, mint, bg);
    if (!err && !count) {
        const char *message = ready ? "NO NETWORKS" :
                              networks->state == NETWORK_BUSY ? "SCANNING..." : "SCAN FAILED";
        err = picker_label(0, 120, LCD_W, 44, message, 2, 0xffff, bg);
    }
    for (unsigned i = 0; !err && i < PICKER_ROWS && first_network + i < count; ++i) {
        const wifi_network_t *ap = &networks->entries[first_network + i];
        int y = PICKER_TOP + i * PICKER_HEIGHT;
        err = picker_label(6, y, 228, 25, ap->ssid, strlen(ap->ssid) <= 19 ? 2 : 1,
                           0xffff, card);
        snprintf(line, sizeof(line), "%s    %d dBm", ap->secured ? "SECURED" : "OPEN", ap->rssi);
        if (!err)
            err = picker_label(6, y + 25, 228, 17, line, 1, mint, card);
    }
    const char *buttons[] = {"BACK", "PREV", "NEXT", "SCAN"};
    for (int i = 0; !err && i < 4; ++i) {
        bool enabled = i == 0 || (i == 1 && first_network) ||
                       (i == 2 && first_network + PICKER_ROWS < count) ||
                       (i == 3 && networks->state != NETWORK_BUSY);
        err = picker_label(i * 60 + 1, PICKER_BAR, 58, 44, buttons[i], 2,
                           enabled ? 0xffff : 0x632c, card);
    }
    painted_state = networks->state;
    return err;
}

static ui_action_t picker_hit(int x, int y, unsigned *destination)
{
    if (y >= PICKER_BAR) {
        if (x < 60) {
            picker_open = false;
            restore_page = true;
        } else if (x < 120) {
            if (first_network)
                first_network -= PICKER_ROWS;
        } else if (x < 180) {
            if (first_network + PICKER_ROWS < networks->count)
                first_network += PICKER_ROWS;
        } else if (networks->state != NETWORK_BUSY) {
            first_network = 0;
            painted_state = -1;
            return UI_WIFI_SCAN;
        }
        painted_state = -1;
    } else if (networks->state == NETWORK_READY && y >= PICKER_TOP &&
               y < PICKER_TOP + PICKER_HEIGHT * PICKER_ROWS) {
        unsigned index = first_network + (y - PICKER_TOP) / PICKER_HEIGHT;
        if (index < networks->count) {
            *destination = index;
            picker_open = false;
            restore_page = true;
            return UI_WIFI_SELECT;
        }
    }
    return UI_NONE;
}

static ui_action_t activate(int x, int y, unsigned *destination)
{
    const page_t *p = shown;
    for (int i = p->count - 1; i >= 0; --i) {
        const widget_t *w = &p->widgets[i];
        if (x < w->x || x >= w->x + w->w || y < w->y || y >= w->y + w->h)
            continue;
        if (w->kind == W_TEXTFIELD) {
            keyboard_open = (open_keyboard(w) == ESP_OK);
            return UI_NONE;
        }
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
        if (w->event == UI_WIFI_SCAN && networks) {
            picker_open = true;
            first_network = 0;
            painted_state = -1;
        }
        if (w->event == UI_WIFI_CANCEL)
            restore_page = true;
        if (w->event >= 0)
            return (ui_action_t)w->event;
        break;
    }
    return UI_NONE;
}

// Minimum leftward drag (px) on the Home page that counts as "open Settings",
// rather than a cancelled tap. Mostly-horizontal motion only (see the dy check below).
// SETTINGS_MENU_PAGE must match CORE_PAGE_SETTINGS in core_fsm.h - kept local for the
// same layering reason as CONNECTION_PAGE/HOME_PAGE above.
enum { SWIPE_THRESHOLD = 60, SETTINGS_MENU_PAGE = 1 };

ui_action_t designed_ui_poll(unsigned *destination)
{
    if (!shown || !destination)
        return UI_NONE;
    static int x, y;
    static int swipe_dx;
    // The keyboard overlay owns the screen until it closes; the page beneath it is
    // restored on the next poll after Done/Cancel has reached the core.
    if (picker_open && painted_state != (int)networks->state) {
        if (down)
            cancelled = true;
        if (draw_picker() != ESP_OK)
            return UI_DISPLAY_ERROR;
    }
    if (!picker_open && !keyboard_open && (restore_page || revision != param_revision())) {
        restore_page = false;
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
    if (!picker_open && !keyboard_open) {
        audio_state_t previous = diag.audio.state;
        if (update_live(contact) != ESP_OK)
            return UI_DISPLAY_ERROR;
        // A held Play button cannot become a Record action as a clip expires.
        if (down && previous != diag.audio.state)
            cancelled = true;
    }
    if (p.fingers) {
        if (!down) {
            down = true;
            x = p.x;
            y = p.y;
            swipe_dx = 0;
        }
        int dx = p.x - x, dy = p.y - y;
        if (shown == &home_page_overlay && !keyboard_open && abs(dy) <= abs(dx))
            swipe_dx = dx; // mostly-horizontal motion on Home: track it as a candidate swipe
        if (abs(dx) > 12 || abs(dy) > 12)
            cancelled = true;
    } else {
        bool swiped = down && swipe_dx <= -SWIPE_THRESHOLD;
        bool tap = down && !cancelled && !swiped;
        down = cancelled = false;
        swipe_dx = 0;
        if (swiped) {
            *destination = SETTINGS_MENU_PAGE;
            return UI_NAVIGATE;
        }
        if (tap && picker_open)
            return picker_hit(x, y, destination);
        if (tap)
            return keyboard_open ? keyboard_hit(x, y, destination) : activate(x, y, destination);
    }
    return UI_NONE;
}
