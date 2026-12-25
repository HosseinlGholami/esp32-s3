#include "market_parse.h"
#include <stdlib.h>
#include <string.h>

// Finds the first occurrence of `key` (a quoted JSON key, e.g. "\"gold18\"") in the
// buffer and returns a pointer just past it, or NULL if not found.
static const char *find_key(const char *json, size_t len, const char *key)
{
    size_t key_len = strlen(key);
    for (size_t i = 0; i + key_len <= len; ++i)
        if (!strncmp(json + i, key, key_len))
            return json + i + key_len;
    return NULL;
}

// From `json` (length `len`), returns a pointer to the first digit of the number that
// follows `key` (skipping ':' and whitespace). NULL if the key or a digit isn't found.
static const char *find_number_after(const char *json, size_t len, const char *key)
{
    const char *p = find_key(json, len, key);
    if (!p)
        return NULL;
    size_t remaining = len - (size_t)(p - json);
    size_t i = 0;
    while (i < remaining && (p[i] == ':' || p[i] == ' '))
        ++i;
    if (i < remaining && (p[i] == '-' || (p[i] >= '0' && p[i] <= '9')))
        return p + i;
    return NULL;
}

bool market_parse_prices(const char *json, size_t len, uint32_t *gold, uint32_t *silver)
{
    const char *g = find_key(json, len, "\"gold18\"");
    const char *s = find_key(json, len, "\"silver999\"");
    if (!g || !s)
        return false;
    // Each value's own "price" key comes right after its object opens; search within
    // a window starting at its key so "gold18"'s price isn't matched against silver999's.
    const char *gp = find_number_after(g, len - (size_t)(g - json), "\"price\"");
    const char *sp = find_number_after(s, len - (size_t)(s - json), "\"price\"");
    if (!gp || !sp)
        return false;
    *gold = (uint32_t)strtoul(gp, NULL, 10);
    *silver = (uint32_t)strtoul(sp, NULL, 10);
    return true;
}

uint8_t market_parse_chart(const char *json, size_t len, uint8_t *out, uint8_t cap)
{
    const char *bucket_key = "\"buckets\"";
    size_t key_len = strlen(bucket_key);
    size_t start = 0;
    bool found = false;
    for (size_t i = 0; i + key_len < len; ++i) {
        if (!strncmp(json + i, bucket_key, key_len)) {
            start = i + key_len;
            found = true;
            break;
        }
    }
    if (!found)
        return 0;

    uint32_t raw[64];
    uint8_t count = 0;
    const char *cursor = json + start;
    size_t remaining = len - start;
    while (count < 64) {
        const char *p = find_number_after(cursor, remaining, "\"price\"");
        if (!p)
            break;
        raw[count++] = (uint32_t)strtoul(p, NULL, 10);
        size_t advance = (size_t)(p - cursor) + 1;
        if (advance >= remaining)
            break;
        cursor += advance;
        remaining -= advance;
    }
    if (!count)
        return 0;

    uint32_t lo = raw[0], hi = raw[0];
    for (uint8_t i = 1; i < count; ++i) {
        if (raw[i] < lo)
            lo = raw[i];
        if (raw[i] > hi)
            hi = raw[i];
    }
    uint32_t span = hi > lo ? hi - lo : 1;

    // Downsample evenly to `cap` points if there are more buckets than that.
    uint8_t take = count < cap ? count : cap;
    for (uint8_t i = 0; i < take; ++i) {
        uint32_t idx = (uint32_t)i * (count - 1) / (take > 1 ? take - 1 : 1);
        out[i] = (uint8_t)((raw[idx] - lo) * 100 / span);
    }
    return take;
}
