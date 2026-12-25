#include "settings.h"
#include <stdlib.h>
#include <errno.h>

esp_err_t core_setting_set(ParamKey_e key, const char *text)
{
    const param_info_t *info = param_info(key);
    if (!info || !text)
        return ESP_ERR_INVALID_ARG;
    if (info->type == PARAM_TYPE_STRING)
        return param_set_string(key, text);
    errno = 0;
    char *end;
    long n = strtol(text, &end, 10);
    if (errno || text == end || *end || n < info->min || n > info->max)
        return ESP_ERR_INVALID_ARG;
    switch (info->type) {
    case PARAM_TYPE_INT8:
        return param_set_int8(key, (int8_t)n);
    case PARAM_TYPE_INT16:
        return param_set_int16(key, (int16_t)n);
    case PARAM_TYPE_INT32:
        return param_set_int32(key, (int32_t)n);
    default:
        return ESP_ERR_INVALID_ARG;
    }
}

esp_err_t core_setting_step_volume(int delta)
{
    int16_t volume;
    esp_err_t err = param_get_int16(PARAM_SPEAKER_VOLUME, &volume);
    if (err != ESP_OK)
        return err;
    int next = volume + delta;
    return param_set_int16(PARAM_SPEAKER_VOLUME, next < 0 ? 0 : next > 100 ? 100 : next);
}

esp_err_t core_setting_step_poll_rate(int delta)
{
    const param_info_t *info = param_info(PARAM_MARKET_POLL_S);
    int16_t rate;
    esp_err_t err = param_get_int16(PARAM_MARKET_POLL_S, &rate);
    if (err != ESP_OK)
        return err;
    int next = rate + delta;
    if (next < info->min)
        next = (int)info->min;
    if (next > info->max)
        next = (int)info->max;
    return param_set_int16(PARAM_MARKET_POLL_S, (int16_t)next);
}
