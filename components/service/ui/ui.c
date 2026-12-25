#include "ui.h"
#include "esp_log.h"
#include <stdio.h>
#include <string.h>

enum { BG = 0x0883, WHITE = 0xffff, PANEL = 0x19a7, MINT = 0x6739, ORANGE = 0xfcc7, RED = 0xf800 };
static bool online;

bool ui_ok(void) { return online; }

static void rect(int x, int y, int w, int h, const uint16_t *pixels, uint16_t color)
{
    if (!online)
        return;
    esp_err_t err = pixels ? lcd_draw_rect(x, y, w, h, pixels) : lcd_fill_rect(x, y, w, h, color);
    if (err != ESP_OK) {
        ESP_LOGE("ui", "LCD transfer failed: %s", esp_err_to_name(err));
        online = false;
        lcd_set_backlight(false);
    }
}

static void fill(int x, int y, int w, int h, uint16_t color) { rect(x, y, w, h, NULL, color); }

// Five columns per glyph, top pixel in bit zero. Only diagnostic labels are needed.
static const char alphabet[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ:/-";
static const uint8_t font[][5] = {
    {62, 81, 73, 69, 62},   {0, 66, 127, 64, 0},   {98, 81, 73, 73, 70},  {34, 65, 73, 73, 54},
    {24, 20, 18, 127, 16},  {39, 69, 69, 69, 57},  {62, 73, 73, 73, 48},  {1, 113, 9, 5, 3},
    {54, 73, 73, 73, 54},   {6, 73, 73, 73, 62},   {126, 9, 9, 9, 126},   {127, 73, 73, 73, 54},
    {62, 65, 65, 65, 34},   {127, 65, 65, 34, 28}, {127, 73, 73, 73, 65}, {127, 9, 9, 9, 1},
    {62, 65, 73, 73, 122},  {127, 8, 8, 8, 127},   {0, 65, 127, 65, 0},   {32, 64, 65, 63, 1},
    {127, 8, 20, 34, 65},   {127, 64, 64, 64, 64}, {127, 2, 12, 2, 127},  {127, 4, 8, 16, 127},
    {62, 65, 65, 65, 62},   {127, 9, 9, 9, 6},     {62, 65, 81, 33, 94},  {127, 9, 25, 41, 70},
    {38, 73, 73, 73, 50},   {1, 1, 127, 1, 1},     {63, 64, 64, 64, 63},  {31, 32, 64, 32, 31},
    {127, 32, 24, 32, 127}, {99, 20, 8, 20, 99},   {3, 4, 120, 4, 3},     {97, 81, 73, 69, 67},
    {0, 0, 36, 0, 0},       {32, 16, 8, 4, 2},     {8, 8, 8, 8, 8}};
_Static_assert(sizeof(font) / sizeof(font[0]) == sizeof(alphabet) - 1, "glyph count");

static void label(int x, int y, int width, const char *s, uint16_t fg, uint16_t bg)
{
    static uint16_t line[LCD_W * 14];
    int n = strlen(s);
    if (n * 12 > width)
        n = width / 12;
    for (int i = 0; i < width * 14; ++i)
        line[i] = bg;
    int start = (width - n * 12) / 2;
    for (int i = 0; i < n; ++i) {
        const char *glyph = strchr(alphabet, s[i]);
        if (!glyph)
            continue;
        for (int col = 0; col < 10; ++col) {
            uint8_t bits = font[glyph - alphabet][col / 2];
            for (int r = 0; r < 14; ++r) {
                if (bits & (1u << (r / 2)))
                    line[r * width + start + 12 * i + col] = fg;
            }
        }
    }
    rect(x, y, width, 14, line, 0);
}

void ui_targets(const param_diag_t *g)
{
    for (int i = 0; i < DIAG_TARGETS; ++i) {
        int x = targets[i].x, y = targets[i].y;
        uint16_t color = g->taps[i] == DIAG_TAPS_PER_TARGET ? MINT : WHITE;
        fill(x - 20, y - 20, 40, 40, color);
        fill(x - 18, y - 18, 36, 36, PANEL);
        char s[] = {'1' + i, 0};
        label(x - 12, y - 10, 24, s, color, PANEL);
        for (int j = 0; j < DIAG_TAPS_PER_TARGET; ++j) {
            fill(x - 13 + 10 * j, y + 10, 6, 4, j < g->taps[i] ? MINT : BG);
        }
    }
    char text[24];
    snprintf(text, sizeof(text), "TAPS %u/15", param_diag_total(g));
    label(48, 283, 144, text, MINT, BG);
}

void ui_point(const touch_point_t *p)
{
    char s[32];
    snprintf(s, sizeof(s), "RAW %3d %3d", p->raw_x, p->raw_y);
    label(6, 115, 228, s, WHITE, BG);
    snprintf(s, sizeof(s), "XY  %3d %3d", p->x, p->y);
    label(6, 186, 228, s, MINT, BG);
}

void ui_stats(unsigned minutes, unsigned errors)
{
    char text[32];
    snprintf(text, sizeof(text), "%03uM ERR%03u", minutes % 1000, errors > 999 ? 999 : errors);
    label(48, 301, 144, text, errors ? ORANGE : WHITE, BG);
}

void ui_audio(audio_view_t view)
{
    static const char *names[] = {"NO AUDIO", "RECORD", "REC 2S", "PLAY",
                                  "PLAYING",  "ERROR",  "TESTING"};
    static int previous = -1;
    if (previous != (int)view.state) {
        previous = view.state;
        uint16_t c = view.state == AUDIO_RECORDING || view.state == AUDIO_FAILED ? ORANGE : MINT;
        if (view.state == AUDIO_UNAVAILABLE)
            c = WHITE;
        fill(4, BUTTON_Y, 102, BUTTON_H, c);
        label(4, BUTTON_Y + 15, 102, names[view.state], BG, c);
        fill(110, BUTTON_Y, 58, BUTTON_H, PANEL);
        label(110, BUTTON_Y + 15, 58, "TONE", view.state == AUDIO_IDLE ? MINT : WHITE, PANEL);
    }
    unsigned pixels = view.level > 32768 ? 224 : view.level * 224 / 32768;
    if (pixels)
        fill(8, 207, pixels, 9, MINT);
    if (pixels < 224)
        fill(8 + pixels, 207, 224 - pixels, 9, PANEL);
}

void ui_title(const char *text) { label(48, 8, 144, text, WHITE, BG); }

void ui_init(const param_diag_t *s)
{
    online = s->display_ok;
    fill(0, 0, LCD_W, LCD_H, WHITE);
    fill(1, 1, LCD_W - 2, LCD_H - 2, BG);
    ui_title("ES3C28P");
    label(48, 27, 144, "TAP EACH 3X", MINT, BG);
    const uint16_t bars[] = {RED, 0x07e0, 0x001f, WHITE, 0};
    for (int i = 0; i < 5; ++i)
        fill(5 + i * 46, 49, 46, 22, bars[i]);
    char text[48];
    snprintf(text, sizeof(text), "FLASH %uM RAM %uM", s->flash_mb, s->ram_mb);
    label(6, 76, 228, text, s->flash_mb == 16 && s->ram_mb == 8 ? WHITE : ORANGE, BG);
    snprintf(text, sizeof(text), "TOUCH %s CODEC %s", !s->touch_ok ? "ERR" : "OK",
             !s->codec_ok ? "ERR" : "OK");
    label(6, 95, 228, text, !s->touch_ok || !s->codec_ok ? ORANGE : MINT, BG);
    fill(172, BUTTON_Y, 64, BUTTON_H, PANEL);
    label(172, BUTTON_Y + 15, 64, "CLEAR", WHITE, PANEL);
    ui_targets(s);
    ui_stats(s->uptime_s / 60, s->touch_errors);
    ui_audio(s->audio);
    fill(VOL_MINUS_X, VOL_Y, VOL_SIZE, VOL_SIZE, PANEL);
    fill(VOL_PLUS_X, VOL_Y, VOL_SIZE, VOL_SIZE, PANEL);
    fill(VOL_MINUS_X + 12, VOL_Y + 20, 20, 4, MINT);
    fill(VOL_PLUS_X + 12, VOL_Y + 20, 20, 4, MINT);
    fill(VOL_PLUS_X + 20, VOL_Y + 12, 4, 20, MINT);
    label(52, 153, 42, "VOL", WHITE, BG);
}

void ui_volume(int volume)
{
    char text[16];
    snprintf(text, sizeof(text), "%d", volume);
    label(145, 153, 42, text, MINT, BG);
}
