#include "market_service.h"
#include "market_http.h"
#include "market_parse.h"
#include "wifi_service.h"
#include "param.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>
#include <time.h>
#include "esp_log.h"

enum {
    PRICE_URL_MAX = 96,
    CHART_URL_MAX = 128,
    BODY_CAP_PRICES = 256,
    BODY_CAP_CHART = 6144, // a day of 15-min buckets is a few KB of JSON
    CHART_POLL_S = 15 * 60, // refresh the chart roughly every 15 minutes
};
static const char PRICES_URL[] = "https://api.digikala.com/wealth/v1/prices/";
static const char CHART_URL[] = "https://api.digikala.com/wealth/v1/prices/chart/daily/?asset_type=gold18";

static portMUX_TYPE guard = portMUX_INITIALIZER_UNLOCKED;
static market_status_t status;
static bool initialized;

static void publish(market_state_t state, uint32_t gold, uint32_t silver, uint32_t uptime)
{
    portENTER_CRITICAL(&guard);
    status.state = state;
    if (state == MARKET_OK) {
        status.gold_price = gold;
        status.silver_price = silver;
        status.updated_s = uptime;
    }
    portEXIT_CRITICAL(&guard);
}

static void publish_chart(const uint8_t *points, uint8_t count)
{
    portENTER_CRITICAL(&guard);
    memcpy(status.chart, points, count);
    status.chart_count = count;
    portEXIT_CRITICAL(&guard);
}

static void fetch_prices(void)
{
    static char body[BODY_CAP_PRICES];
    uint32_t gold, silver;
    if (market_http_get(PRICES_URL, body, sizeof(body)) == ESP_OK &&
        market_parse_prices(body, strlen(body), &gold, &silver)) {
        ESP_LOGI("market", "HTTPS prices received and parsed");
        publish(MARKET_OK, gold, silver, (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS / 1000));
    } else {
        portENTER_CRITICAL(&guard);
        if (status.state == MARKET_OK)
            status.state = MARKET_STALE;
        portEXIT_CRITICAL(&guard);
    }
}

static void fetch_chart(void)
{
    static char body[BODY_CAP_CHART];
    uint8_t points[MARKET_CHART_POINTS];
    if (market_http_get(CHART_URL, body, sizeof(body)) == ESP_OK) {
        uint8_t n = market_parse_chart(body, strlen(body), points, MARKET_CHART_POINTS);
        if (n)
            publish_chart(points, n);
    }
}

static void market_task(void *arg)
{
    (void)arg;
    unsigned price_age = 0, chart_age = 0, waiting_s = 0;
    bool first = true;
    for (;;) {
        int16_t poll_s;
        if (param_get_int16(PARAM_MARKET_POLL_S, &poll_s) != ESP_OK || poll_s <= 0)
            poll_s = 60;
        if (wifi_service_status().state != WIFI_SERVICE_CONNECTED) {
            first = true;
            waiting_s = 0;
        } else if (time(NULL) < 1704067200) { // 2024-01-01. TLS needs a plausible clock.
            if (waiting_s++ % 30 == 0)
                ESP_LOGI("market", "Waiting for SNTP before HTTPS");
            first = true;
        } else {
            if (first || price_age >= (unsigned)poll_s) {
                fetch_prices();
                price_age = 0;
            }
            if (first || chart_age >= CHART_POLL_S) {
                fetch_chart();
                chart_age = 0;
            }
            first = false;
            price_age++;
            chart_age++;
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

esp_err_t market_service_init(void)
{
    if (initialized)
        return ESP_OK;
    if (xTaskCreate(market_task, "market", 6144, NULL, tskIDLE_PRIORITY + 2, NULL) != pdPASS)
        return ESP_ERR_NO_MEM;
    initialized = true;
    return ESP_OK;
}

market_status_t market_service_status(void)
{
    portENTER_CRITICAL(&guard);
    market_status_t copy = status;
    portEXIT_CRITICAL(&guard);
    return copy;
}
