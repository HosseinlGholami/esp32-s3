#include "console.h"
#include "core_fsm.h"
#include "driver/usb_serial_jtag.h"
#include "esp_log.h"
#include <inttypes.h>
#include <string.h>

static const char *TAG = "controls";

static esp_err_t print_value(ParamKey_e key)
{
    const param_info_t *info = param_info(key);
    ParamValue_u v;
    esp_err_t err;
    switch (info->type) {
    case PARAM_TYPE_INT8:
        err = param_get_int8(key, &v.i8);
        if (!err)
            ESP_LOGI(TAG, "%s=%d", info->name, v.i8);
        break;
    case PARAM_TYPE_INT16:
        err = param_get_int16(key, &v.i16);
        if (!err)
            ESP_LOGI(TAG, "%s=%d", info->name, v.i16);
        break;
    case PARAM_TYPE_INT32:
        err = param_get_int32(key, &v.i32);
        if (!err)
            ESP_LOGI(TAG, "%s=%" PRId32, info->name, v.i32);
        break;
    case PARAM_TYPE_STRING:
        err = param_get_string(key, v.str, sizeof(v.str));
        if (!err)
            ESP_LOGI(TAG, "%s=%s", info->name, v.str);
        break;
    default:
        return ESP_ERR_INVALID_ARG;
    }
    return err;
}

// Diagnostic builds expose only this project's non-secret registry.
static esp_err_t execute(char *line)
{
    if (!strcmp(line, "wifi scan"))
        return core_fsm_dispatch((core_event_t){.type = CORE_EVENT_WIFI_SCAN});
    if (strncmp(line, "p ", 2))
        return ESP_ERR_INVALID_ARG;
    char *name = line + 2;
    char *value = strchr(name, '=');
    if (value)
        *value++ = 0;
    for (size_t i = 0; i < param_count(); i++) {
        ParamKey_e key = (ParamKey_e)i;
        if (strcmp(param_get_name(key), name))
            continue;
        if (key == PARAM_WIFI_PASSWORD)
            return ESP_ERR_NOT_FOUND;
        esp_err_t err = value ? core_fsm_dispatch((core_event_t){.type = CORE_EVENT_SET_PARAM,
                                                                 .setting = {key, value}})
                              : ESP_OK;
        return err == ESP_OK ? print_value(key) : err;
    }
    return ESP_ERR_NOT_FOUND;
}

bool console_init(void)
{
    usb_serial_jtag_driver_config_t usb = USB_SERIAL_JTAG_DRIVER_CONFIG_DEFAULT();
    return usb_serial_jtag_is_driver_installed() || usb_serial_jtag_driver_install(&usb) == ESP_OK;
}

void console_poll(void)
{
    static char line[96];
    static size_t used;
    static bool invalid;
    char data[32];
    int count = usb_serial_jtag_read_bytes(data, sizeof(data), 0);
    for (int i = 0; i < count; ++i) {
        char c = data[i];
        if (c == '\r' || c == '\n') {
            if (used || invalid) {
                line[used] = 0;
                esp_err_t err = invalid ? ESP_ERR_INVALID_ARG : execute(line);
                if (err != ESP_OK)
                    ESP_LOGW(TAG, "Command failed: %s", esp_err_to_name(err));
            }
            used = 0;
            invalid = false;
        } else if (c == 't' && used == 0 && !invalid) {
            core_fsm_dispatch((core_event_t){.type = CORE_EVENT_TONE});
        } else if ((unsigned char)c < 32 || c == 127 || used >= sizeof(line) - 1) {
            invalid = true;
        } else {
            line[used++] = c;
        }
    }
}
