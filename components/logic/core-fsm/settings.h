#pragma once
#include "param.h"
esp_err_t core_setting_set(ParamKey_e key, const char *text);
esp_err_t core_setting_step_volume(int delta);
esp_err_t core_setting_step_poll_rate(int delta);
