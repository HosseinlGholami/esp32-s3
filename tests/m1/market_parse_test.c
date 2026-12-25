#include "market_parse.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    // Real sample captured from api.digikala.com/wealth/v1/prices/.
    const char *prices = "{\"gold18\":{\"price\":249364,\"ttl\":60},\"silver999\":{\"price\":3944,\"ttl\":60}}";
    uint32_t gold = 0, silver = 0;
    assert(market_parse_prices(prices, strlen(prices), &gold, &silver));
    assert(gold == 249364);
    assert(silver == 3944);

    // Field order shouldn't matter.
    const char *reordered = "{\"silver999\":{\"ttl\":60,\"price\":3944},\"gold18\":{\"price\":249364}}";
    gold = silver = 0;
    assert(market_parse_prices(reordered, strlen(reordered), &gold, &silver));
    assert(gold == 249364 && silver == 3944);

    // Missing a field fails cleanly rather than reading garbage.
    const char *missing = "{\"gold18\":{\"price\":249364}}";
    assert(!market_parse_prices(missing, strlen(missing), &gold, &silver));

    const char *garbage = "<html>not json</html>";
    assert(!market_parse_prices(garbage, strlen(garbage), &gold, &silver));

    // Chart: a handful of buckets, values 100..400 should normalize to 0..100.
    const char *chart = "{\"buckets\":["
        "{\"date_time\":\"2026-12-24T18:00:00\",\"price\":100},"
        "{\"date_time\":\"2026-12-24T18:15:00\",\"price\":250},"
        "{\"date_time\":\"2026-12-24T18:30:00\",\"price\":400}"
        "]}";
    uint8_t points[MARKET_CHART_POINTS];
    uint8_t n = market_parse_chart(chart, strlen(chart), points, MARKET_CHART_POINTS);
    assert(n == 3);
    assert(points[0] == 0);
    assert(points[1] == 50);
    assert(points[2] == 100);

    // More buckets than the cap downsamples instead of overflowing.
    char big[4096] = "{\"buckets\":[";
    for (int i = 0; i < 96; ++i) {
        char entry[48];
        snprintf(entry, sizeof(entry), "%s{\"price\":%d}", i ? "," : "", 100 + i);
        strcat(big, entry);
    }
    strcat(big, "]}");
    n = market_parse_chart(big, strlen(big), points, 40);
    assert(n == 40);

    const char *no_buckets = "{\"other\":1}";
    assert(market_parse_chart(no_buckets, strlen(no_buckets), points, MARKET_CHART_POINTS) == 0);

    puts("PASS: market JSON parsing - prices, field order, missing fields, chart downsampling");
}
