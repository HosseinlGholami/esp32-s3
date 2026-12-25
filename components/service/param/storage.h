#pragma once
#include "param.h"

esp_err_t storage_open(void);
// Missing keys leave the supplied default intact.
esp_err_t storage_load(const param_info_t *info, ParamValue_u *value);
esp_err_t storage_save(const param_info_t *info, const ParamValue_u *value);
void storage_close(void);
