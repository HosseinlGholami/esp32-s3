#pragma once
#include "lcd.h"
#include "touch.h"
#include "interaction.h"
void ui_volume(int volume);
void ui_title(const char *text);
void ui_init(const param_diag_t *status);
void ui_targets(const param_diag_t *g);
void ui_point(const touch_point_t *point);
void ui_audio(audio_view_t view);
void ui_stats(unsigned minutes, unsigned errors);
bool ui_ok(void);
