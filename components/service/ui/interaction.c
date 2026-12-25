#include "interaction.h"
#include <stdlib.h>

const position_t targets[DIAG_TARGETS] = {{22, 22}, {217, 22}, {120, 160}, {22, 297}, {217, 297}};

tap_t interaction_update(gesture_t *g, int fingers, int x, int y)
{
    if (fingers != 0) {
        if (!g->down) {
            g->x = x;
            g->y = y;
            g->down = true;
        }
        if (fingers != 1 || abs(g->x - x) > 12 || abs(g->y - y) > 12) {
            g->cancelled = true;
        }
        return TAP_NONE;
    }
    if (!g->down)
        return TAP_NONE;
    g->down = false;
    bool cancelled = g->cancelled;
    g->cancelled = false;
    if (cancelled)
        return TAP_NONE;
    for (int i = 0; i < DIAG_TARGETS; ++i) {
        int left = targets[i].x == 217 ? 196 : targets[i].x - 22;
        int top = targets[i].y == 297 ? 276 : targets[i].y - 22;
        if (g->x >= left && g->x < left + 44 && g->y >= top && g->y < top + 44) {
            g->target = i;
            return TAP_TARGET;
        }
    }
    if (g->y >= VOL_Y && g->y < VOL_Y + VOL_SIZE) {
        if (g->x >= VOL_MINUS_X && g->x < VOL_MINUS_X + VOL_SIZE)
            return TAP_VOLUME_DOWN;
        if (g->x >= VOL_PLUS_X && g->x < VOL_PLUS_X + VOL_SIZE)
            return TAP_VOLUME_UP;
    }
    if (g->y >= BUTTON_Y && g->y < BUTTON_Y + BUTTON_H) {
        if (g->x >= 4 && g->x < 106)
            return TAP_ACTION;
        if (g->x >= 110 && g->x < 168)
            return TAP_TONE;
        if (g->x >= 172 && g->x < 236)
            return TAP_CLEAR;
    }
    return TAP_NONE;
}
