// Exercise production validation, locking and callbacks with a replaceable storage port.
#include <assert.h>
#include <stdio.h>
#include "param.c"

static ParamValue_u disk[PARAM_COUNT];
static bool present[PARAM_COUNT], fail_save;
static unsigned commits, notifications;

esp_err_t storage_open(void) { return ESP_OK; }
void storage_close(void) {}

esp_err_t storage_load(const param_info_t *info, ParamValue_u *out)
{
    unsigned i = info - schema;
    assert(info->persist);
    if (present[i])
        *out = disk[i];
    return ESP_OK;
}

esp_err_t storage_save(const param_info_t *info, const ParamValue_u *v)
{
    unsigned i = info - schema;
    assert(info->persist);
    if (fail_save)
        return ESP_FAIL;
    present[i] = true;
    disk[i] = *v;
    ++commits;
    return ESP_OK;
}

static void changed(ParamKey_e key, const ParamValue_u *before, const ParamValue_u *after,
                    ParamType_e type)
{
    char out[PARAM_STRING_CAPACITY];
    assert(key == PARAM_DEVICE_NAME && type == PARAM_TYPE_STRING);
    assert(param_get_string(key, out, sizeof(out)) == ESP_OK);
    assert(strcmp(out, after->str) == 0 && strcmp(before->str, "ES3C28P") == 0);
    notifications++;
}

int main(void)
{
    int8_t flag;
    int16_t volume;
    int32_t threshold;
    char name[] = "DESK 1", dst[PARAM_STRING_CAPACITY] = "keep";
    assert(param_get_int8(PARAM_MIC_MUTED, &flag) == ESP_ERR_INVALID_STATE);
    assert(param_init() == ESP_OK && param_revision() == 1);
    assert(param_count() == PARAM_COUNT && !param_info((ParamKey_e)-1));
    for (unsigned i = 0; i < param_count(); ++i) {
        assert(strlen(param_get_name(i)) <= 15);
        for (unsigned j = 0; j < i; ++j)
            assert(strcmp(param_get_name(i), param_get_name(j)));
    }
    assert(param_set_int8(PARAM_TOUCH_ENABLED, 0) == ESP_OK && commits == 0);
    assert(param_get_int8(PARAM_TOUCH_ENABLED, &flag) == ESP_OK && flag == 0);
    assert(param_set_int16(PARAM_MIC_MUTED, 1) == ESP_ERR_INVALID_ARG);
    assert(param_set_int8(PARAM_MIC_MUTED, 2) == ESP_ERR_INVALID_ARG);
    assert(param_set_int16(PARAM_SPEAKER_VOLUME, -1) == ESP_ERR_INVALID_ARG);
    assert(param_set_int16(PARAM_SPEAKER_VOLUME, 101) == ESP_ERR_INVALID_ARG);
    assert(param_set_int32(PARAM_BTC_RISE_BPS, 301) == ESP_ERR_INVALID_ARG);
    assert(param_set_int32(PARAM_GOLD_RISE_BPS, 5000) == ESP_OK);
    assert(param_set_int16(PARAM_SPEAKER_VOLUME, 60) == ESP_OK);
    assert(param_set_int8(PARAM_MIC_MUTED, 1) == ESP_OK);
    assert(param_set_string(PARAM_TIME_ZONE, NULL) == ESP_ERR_INVALID_ARG);
    assert(param_set_string(PARAM_DEVICE_NAME, "") == ESP_ERR_INVALID_ARG);
    assert(param_set_string(PARAM_DEVICE_NAME, "1234567890123") == ESP_ERR_INVALID_ARG);
    char longest[PARAM_STRING_CAPACITY + 1];
    memset(longest, 'x', sizeof(longest));
    longest[PARAM_STRING_CAPACITY] = 0;
    assert(param_set_string(PARAM_TIME_ZONE, longest) == ESP_ERR_INVALID_SIZE);
    // The OTA URL expanded the shared buffer. Time zones still have a 63-byte limit.
    longest[64] = 0;
    assert(param_set_string(PARAM_TIME_ZONE, longest) == ESP_ERR_INVALID_ARG);
    longest[63] = 0;
    assert(param_set_string(PARAM_TIME_ZONE, longest) == ESP_OK);
    assert(param_set_callback(PARAM_DEVICE_NAME, changed) == ESP_OK);
    unsigned old_revision = param_revision();
    fail_save = true;
    assert(param_set_string(PARAM_DEVICE_NAME, name) == ESP_FAIL);
    assert(param_revision() == old_revision && notifications == 0);
    fail_save = false;
    assert(param_set_string(PARAM_DEVICE_NAME, name) == ESP_OK);
    name[0] = 'X';
    assert(param_set_string(PARAM_DEVICE_NAME, "DESK 1") == ESP_OK);
    assert(commits == 5 && notifications == 1 && param_revision() == old_revision + 1);
    assert(param_get_string(PARAM_DEVICE_NAME, dst, 6) == ESP_ERR_INVALID_SIZE);
    assert(!strcmp(dst, "keep"));
    assert(param_get_string(PARAM_DEVICE_NAME, dst, 7) == ESP_OK && !strcmp(dst, "DESK 1"));
    assert(param_set_callback(PARAM_DEVICE_NAME, NULL) == ESP_OK);

    // Simulate cold-start RAM while retaining the storage double.
    lock = NULL;
    memset(values, 0, sizeof(values));
    assert(param_init() == ESP_OK);
    assert(param_get_int8(PARAM_TOUCH_ENABLED, &flag) == ESP_OK && flag == 1);
    assert(param_get_int8(PARAM_MIC_MUTED, &flag) == ESP_OK && flag == 1);
    assert(param_get_string(PARAM_TIME_ZONE, dst, sizeof(dst)) == ESP_OK && !strcmp(dst, longest));
    assert(param_get_int16(PARAM_SPEAKER_VOLUME, &volume) == ESP_OK && volume == 60);
    assert(param_get_int32(PARAM_GOLD_RISE_BPS, &threshold) == ESP_OK && threshold == 5000);
    assert(param_reset_all() == ESP_OK && commits == 10);
    assert(param_get_int32(PARAM_GOLD_RISE_BPS, &threshold) == ESP_OK && threshold == 300);
    assert(param_get_string(PARAM_DEVICE_NAME, dst, sizeof(dst)) == ESP_OK &&
           !strcmp(dst, "ES3C28P"));
    lock = NULL;
    disk[PARAM_MIC_MUTED].i8 = 9;
    assert(param_init() == ESP_ERR_INVALID_ARG);
    assert(param_get_int8(PARAM_MIC_MUTED, &flag) == ESP_ERR_INVALID_STATE);
    puts("PASS: schema, typed I/O, strings, callbacks, persistence faults, restart, defaults");
}
