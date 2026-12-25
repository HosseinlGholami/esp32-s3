#include "storage.h"
#include "nvs_store.h"

static nvs_handle_t handle;

esp_err_t storage_open(void) { return nvs_store_open("market_v1", &handle); }

void storage_close(void) { nvs_store_close(handle); }

esp_err_t storage_load(const param_info_t *info, ParamValue_u *v)
{
    size_t capacity = sizeof(v->str);
    esp_err_t err;
    switch (info->type) {
    case PARAM_TYPE_INT8:
        err = nvs_store_read_i8(handle, info->name, &v->i8);
        break;
    case PARAM_TYPE_INT16:
        err = nvs_store_read_i16(handle, info->name, &v->i16);
        break;
    case PARAM_TYPE_INT32:
        err = nvs_store_read_i32(handle, info->name, &v->i32);
        break;
    case PARAM_TYPE_STRING:
        err = nvs_store_read_str(handle, info->name, v->str, capacity);
        break;
    default:
        return ESP_ERR_INVALID_ARG;
    }
    return err == ESP_ERR_NVS_NOT_FOUND ? ESP_OK : err;
}

esp_err_t storage_save(const param_info_t *info, const ParamValue_u *v)
{
    switch (info->type) {
    case PARAM_TYPE_INT8:
        return nvs_store_write_i8(handle, info->name, v->i8);
    case PARAM_TYPE_INT16:
        return nvs_store_write_i16(handle, info->name, v->i16);
    case PARAM_TYPE_INT32:
        return nvs_store_write_i32(handle, info->name, v->i32);
    case PARAM_TYPE_STRING:
        return nvs_store_write_str(handle, info->name, v->str);
    default:
        return ESP_ERR_INVALID_ARG;
    }
}
