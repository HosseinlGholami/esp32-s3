#include "nvs_store.h"
#include "nvs_flash.h"

esp_err_t nvs_store_open(const char *name, nvs_handle_t *handle)
{
    // Never erase a shared partition on startup errors.
    esp_err_t err = nvs_flash_init();
    return err == ESP_OK ? nvs_open(name, NVS_READWRITE, handle) : err;
}

void nvs_store_close(nvs_handle_t handle) { nvs_close(handle); }

esp_err_t nvs_store_read_i8(nvs_handle_t handle, const char *key, int8_t *value)
{
    return nvs_get_i8(handle, key, value);
}

esp_err_t nvs_store_write_i8(nvs_handle_t handle, const char *key, int8_t value)
{
    esp_err_t err = nvs_set_i8(handle, key, value);
    return err == ESP_OK ? nvs_commit(handle) : err;
}

esp_err_t nvs_store_read_i16(nvs_handle_t handle, const char *key, int16_t *value)
{
    return nvs_get_i16(handle, key, value);
}

esp_err_t nvs_store_write_i16(nvs_handle_t handle, const char *key, int16_t value)
{
    esp_err_t err = nvs_set_i16(handle, key, value);
    return err == ESP_OK ? nvs_commit(handle) : err;
}

esp_err_t nvs_store_read_i32(nvs_handle_t handle, const char *key, int32_t *value)
{
    return nvs_get_i32(handle, key, value);
}

esp_err_t nvs_store_write_i32(nvs_handle_t handle, const char *key, int32_t value)
{
    esp_err_t err = nvs_set_i32(handle, key, value);
    return err == ESP_OK ? nvs_commit(handle) : err;
}

esp_err_t nvs_store_read_str(nvs_handle_t handle, const char *key, char *value, size_t capacity)
{
    return nvs_get_str(handle, key, value, &capacity);
}

esp_err_t nvs_store_write_str(nvs_handle_t handle, const char *key, const char *value)
{
    esp_err_t err = nvs_set_str(handle, key, value);
    return err == ESP_OK ? nvs_commit(handle) : err;
}
