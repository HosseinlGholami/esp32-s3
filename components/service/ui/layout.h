#pragma once
#include "designed_ui.h"
#include "param.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Diagnostic bindings share the widget source field with parameter keys.
enum {
    DIAG_MEMORY = PARAM_COUNT,
    DIAG_STATUS,
    DIAG_RAW,
    DIAG_XY,
    DIAG_TAPS,
    DIAG_STATS,
    DIAG_LEVEL,
    DIAG_AUDIO,
    DIAG_TARGET_1,
    DIAG_TARGET_2,
    DIAG_TARGET_3,
    DIAG_TARGET_4,
    DIAG_TARGET_5,
    DIAG_WIFI,
    DIAG_GOLD,
    DIAG_SILVER
};
enum { W_LABEL, W_BUTTON, W_PANEL, W_BAR, W_CHART, W_LINE, W_TEXTFIELD };
typedef struct {
    int kind, x, y, w, h, scale, align;
    uint16_t fg, bg;
    const char *text;
    int param, event, target, value, count;
    uint8_t points[64];
    char *buffer;      // NULL for static widgets; a runtime-editable buffer for W_TEXTFIELD
    size_t buffer_cap; // capacity of buffer, including the terminating NUL; 0 when buffer is NULL
    bool mask;         // true => render buffer contents as a run of bullet characters
} widget_t;
typedef struct {
    uint16_t bg;
    int count;
    const widget_t *widgets;
} page_t;

extern const uint8_t designed_font[128][5];
extern const page_t designed_pages[];
extern const unsigned designed_page_count;
