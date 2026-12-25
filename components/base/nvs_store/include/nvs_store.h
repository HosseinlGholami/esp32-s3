#pragma once
#include "nvs.h"

#ifdef __cplusplus
extern "C" {
#endif

// The caller owns the namespace handle. Writes commit one key at a time.
esp_err_t nvs_store_open(const char *name, nvs_handle_t *handle);
void nvs_store_close(nvs_handle_t handle);
esp_err_t nvs_store_read_i8(nvs_handle_t handle, const char *key, int8_t *value);
esp_err_t nvs_store_write_i8(nvs_handle_t handle, const char *key, int8_t value);
esp_err_t nvs_store_read_i16(nvs_handle_t handle, const char *key, int16_t *value);
esp_err_t nvs_store_write_i16(nvs_handle_t handle, const char *key, int16_t value);
esp_err_t nvs_store_read_i32(nvs_handle_t handle, const char *key, int32_t *value);
esp_err_t nvs_store_write_i32(nvs_handle_t handle, const char *key, int32_t value);
esp_err_t nvs_store_read_str(nvs_handle_t handle, const char *key, char *value, size_t capacity);
esp_err_t nvs_store_write_str(nvs_handle_t handle, const char *key, const char *value);

#ifdef __cplusplus
}
#endif
