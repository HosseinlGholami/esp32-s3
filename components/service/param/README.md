# Parameter service

[Public API](include/param.h) · [Schema and validation](param.c) · [NVS adapter](param_nvs.c) · [Host tests](../../../tests/param/test.c)

Use `PRIV_REQUIRES param`. This service follows the typed keys, defaults, persistence flags and change callbacks in the supplied sample_param example. It defines the monitor's own keys and uses ESP-IDF error codes. The sample's generated equipment variables, reporting nodes and EEPROM offsets are outside this application.

## Registry

| C key | USB / storage name | Type and allowed values | Initial value | Stored |
|---|---|---|---|---|
| `PARAM_LCD_BACKLIGHT` | `lcd_on` | int8, 0 or 1 | 0 until first frame | RAM |
| `PARAM_TOUCH_ENABLED` | `touch_on` | int8, 0 or 1 | 1 | RAM |
| `PARAM_MIC_MUTED` | `mic_muted` | int8, 0 or 1 | 0 | NVS |
| `PARAM_SPEAKER_VOLUME` | `spk_volume` | int16, 0–100 percent | 100 | NVS |
| `PARAM_DEVICE_NAME` | `device_name` | string, 1–12 bytes | ES3C28P | NVS |
| `PARAM_TIME_ZONE` | `time_zone` | string, 1–63 bytes | Asia/Tehran | NVS |
| `PARAM_BTC_RISE_BPS` | `btc_rise` | int32, 10–5000 in steps of 10 | 300 | NVS |
| `PARAM_GOLD_RISE_BPS` | `gold_rise` | int32, 10–5000 in steps of 10 | 300 | NVS |
| `PARAM_WIFI_SSID` | `wifi_ssid` | string, 0–32 bytes | empty | NVS |
| `PARAM_WIFI_PASSWORD` | `wifi_pass` | string, 0–63 bytes, USB access blocked | empty | NVS |
| `PARAM_OTA_URL` | `ota_url` | string, 0–127 bytes | empty | NVS |
| `PARAM_OTA_SERVER` | `ota_server` | string, 0–63 bytes | empty | NVS |
| `PARAM_MARKET_POLL_S` | `poll_s` | int16, 15–600 seconds in steps of 15 | 60 | NVS |

300 basis points means 3.00%. Time zone and threshold preferences are stored for later milestones. No clock or alert evaluation runs in M1. The M1 title font supports uppercase English letters, digits, spaces, colon, slash and hyphen. The registry counts bytes and does not validate time zones or transliterate text.

## Calling from a task

```c
#include "param.h"

esp_err_t set_desk_profile(void)
{
    // board_init() calls param_init(). Standalone clients call it at startup.
    esp_err_t err = param_set_string(PARAM_DEVICE_NAME, "DESK 1");
    if (err != ESP_OK) return err;
    return param_set_int16(PARAM_SPEAKER_VOLUME, 65);
}

esp_err_t read_zone(char out[PARAM_STRING_CAPACITY])
{
    return param_get_string(PARAM_TIME_ZONE, out, PARAM_STRING_CAPACITY);
}
```

Setters copy their inputs. A getter writes into caller-owned memory only on success. String output capacity includes the final NUL. Insufficient capacity returns `ESP_ERR_INVALID_SIZE` without truncating or modifying the destination. A wrong type, null pointer, invalid key, range or step returns `ESP_ERR_INVALID_ARG`. The store must initialize before use.

`param_info(key)` provides immutable metadata. Iterate keys from 0 to `param_count() - 1`. `param_get_name()` returns the stable name. Register one callback per key using `param_set_callback(key, callback)`. Pass NULL to remove it. See [the callback test](../../../tests/param/test.c) for the function signature and a getter called from a callback.

Callbacks execute synchronously in the setter's task after unlocking. Snapshots are valid only during the call. A callback can read parameters. Avoid recursive writes and long work. When several tasks write concurrently, use the latest getter result for hardware control. `param_revision()` changes on successful updates and lets the owner skip unchanged polls.

## Persistence and reset

- Persistent data lives in the default ESP-IDF NVS flash partition, namespace `market_v1`. The [NVS API](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32s3/api-reference/storage/nvs_flash.html) stores each integer with its native width and strings with `nvs_set_str`.
- Startup loads validated values and supplies defaults for absent keys. A malformed stored value or NVS error is returned to the caller. The application does not erase the partition. Inspect the error and migrate the affected key deliberately.
- Setters serialize through a mutex. Changed persistent values are written and committed before updating RAM, advancing the revision or notifying the callback. Failures propagate. An unchanged value skips the write. Use setters on Save, outside interrupts and audio processing. Stage temporary edits in the UI.
- `param_reset(key)` restores that key's default. `param_reset_all()` walks the schema, stops on the first failure and leaves other namespaces alone. This is a per-key operation without multi-key rollback. Resetting the backlight restores its initial off state.
- The USB adapter rejects reads and writes for the Wi-Fi password. Other registry values can be printed over USB. Keep tokens out of OTA URLs. This component does not enable NVS encryption.

## Adding a parameter

Add the key before `PARAM_COUNT`, then add its designated entry to `schema`. Choose a unique stable name of at most 15 ASCII characters, the type, persistence flag, inclusive bounds, positive step and matching initial union member. Keep string payloads within the key limit and at most 127 bytes. Reordering keys does not move NVS data. A persisted type change needs a new storage name or explicit migration. Add the consumer in the relevant owner task and extend the tests.

## Live diagnostic data

Use [param_diag.h](include/param_diag.h) to read a coherent value copy with param_diag_read(). The [core](../../logic/core-fsm/README.md) is the sole publisher. Copies are protected by a short critical section. Publishing status, levels, counters and uptime leaves NVS, callbacks and the settings revision untouched. Read typed settings through the regular API.

[Wi-Fi scan results](include/param_wifi.h) live in a separate RAM snapshot owned by the Wi-Fi service. Read it on the core task. The regular diagnostic snapshot carries link state, RSSI, failure reason, market prices and chart data.
