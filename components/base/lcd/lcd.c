#include "board_pins.h"
#include "esp_check.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lcd.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_attr.h"

static spi_device_handle_t spi;
static DMA_ATTR uint16_t strip[LCD_W * 8];

static bool ready;

esp_err_t lcd_set_backlight(bool on)
{
    if (!ready)
        return ESP_ERR_INVALID_STATE;
    return gpio_set_level(LCD_BL, on);
}

static esp_err_t send(bool data, const void *buf, size_t length)
{
    esp_err_t err = gpio_set_level(LCD_DC, data);
    if (err != ESP_OK)
        return err;
    spi_transaction_t t = {.length = length * 8, .tx_buffer = buf};
    return spi_device_polling_transmit(spi, &t);
}

static esp_err_t command(uint8_t cmd, const uint8_t *args, size_t n)
{
    esp_err_t err = send(false, &cmd, 1);
    return err == ESP_OK && n ? send(true, args, n) : err;
}

esp_err_t lcd_init(void)
{
    if (ready)
        return ESP_OK;
    if (spi)
        return ESP_ERR_INVALID_STATE;
    const gpio_config_t outputs = {
        .pin_bit_mask = (1ULL << LCD_BL) | (1ULL << LCD_DC),
        .mode = GPIO_MODE_OUTPUT,
    };
    ESP_RETURN_ON_ERROR(gpio_config(&outputs), "lcd", "control pins");
    ESP_RETURN_ON_ERROR(gpio_set_level(LCD_BL, 0), "lcd", "backlight");
    const spi_bus_config_t bus = {
        .mosi_io_num = LCD_MOSI,
        .miso_io_num = LCD_MISO,
        .sclk_io_num = LCD_SCK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = sizeof(strip),
    };
    const spi_device_interface_config_t dev = {
        .clock_speed_hz = 20000000,
        .spics_io_num = LCD_CS,
        .queue_size = 1,
    };
    ESP_RETURN_ON_ERROR(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO), "lcd", "bus");
    ESP_RETURN_ON_ERROR(spi_bus_add_device(SPI2_HOST, &dev, &spi), "lcd", "device");

    // ILI9341V software reset, power, portrait MX+BGR, RGB565, IPS inversion.
    static const struct {
        uint8_t cmd, n, data[3], delay_ms;
    } init[] = {
        {0x01, 0, {0}, 150},        {0xc0, 1, {0x23}, 0},    {0xc1, 1, {0x10}, 0},
        {0xc5, 2, {0x3e, 0x28}, 0}, {0xc7, 1, {0x86}, 0},    {0x36, 1, {0x48}, 0},
        {0x3a, 1, {0x55}, 0},       {0xb1, 2, {0, 0x18}, 0}, {0xb6, 3, {0x08, 0x82, 0x27}, 0},
        {0x21, 0, {0}, 0},          {0x11, 0, {0}, 150},     {0x29, 0, {0}, 30},
    };
    for (size_t i = 0; i < sizeof(init) / sizeof(init[0]); ++i) {
        ESP_RETURN_ON_ERROR(command(init[i].cmd, init[i].data, init[i].n), "lcd", "init");
        if (init[i].delay_ms)
            vTaskDelay(pdMS_TO_TICKS(init[i].delay_ms));
    }
    ready = true;
    return ESP_OK;
}

static esp_err_t rect(int x, int y, int w, int h, const uint16_t *pixels, uint16_t fill)
{
    if (!ready)
        return ESP_ERR_INVALID_STATE;
    if (x < 0 || y < 0 || w <= 0 || h <= 0 || w > LCD_W || h > LCD_H || x > LCD_W - w ||
        y > LCD_H - h)
        return ESP_ERR_INVALID_ARG;
    int right = x + w - 1, bottom = y + h - 1;
    uint8_t cols[] = {x >> 8, x, right >> 8, right};
    uint8_t rows[] = {y >> 8, y, bottom >> 8, bottom};
    ESP_RETURN_ON_ERROR(command(0x2a, cols, 4), "lcd", "column");
    ESP_RETURN_ON_ERROR(command(0x2b, rows, 4), "lcd", "row");
    ESP_RETURN_ON_ERROR(command(0x2c, NULL, 0), "lcd", "write");
    for (int left = w * h; left > 0;) {
        int n = left < LCD_W * 8 ? left : LCD_W * 8;
        for (int i = 0; i < n; ++i) {
            strip[i] = __builtin_bswap16(pixels ? *pixels++ : fill);
        }
        ESP_RETURN_ON_ERROR(send(true, strip, n * 2), "lcd", "pixels");
        left -= n;
    }
    return ESP_OK;
}

esp_err_t lcd_fill_rect(int x, int y, int w, int h, uint16_t color)
{
    return rect(x, y, w, h, NULL, color);
}

esp_err_t lcd_draw_rect(int x, int y, int w, int h, const uint16_t *pixels)
{
    if (!pixels)
        return ESP_ERR_INVALID_ARG;
    return rect(x, y, w, h, pixels, 0);
}
