#pragma once
#include <stdbool.h>
#include <stdint.h>

#include "param_diag.h"
enum {
    VOL_Y = 138,
    VOL_MINUS_X = 6,
    VOL_PLUS_X = 190,
    VOL_SIZE = 44,
    BUTTON_Y = 224,
    BUTTON_H = 44
};
typedef struct {
    int x, y;
} position_t;
extern const position_t targets[DIAG_TARGETS];
typedef enum {
    TAP_NONE,
    TAP_TARGET,
    TAP_ACTION,
    TAP_CLEAR,
    TAP_TONE,
    TAP_VOLUME_DOWN,
    TAP_VOLUME_UP
} tap_t;
typedef struct {
    bool down, cancelled;
    int x, y;
    unsigned target;
} gesture_t;

tap_t interaction_update(gesture_t *g, int fingers, int x, int y);
