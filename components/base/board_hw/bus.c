#include "board_hw.h"
#include "esp_log.h"

static i2c_master_bus_handle_t bus;

esp_err_t hw_bus_init(void)
{
    if (bus)
        return ESP_OK;
    const i2c_master_bus_config_t cfg = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = BUS_SDA,
        .scl_io_num = BUS_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    return i2c_new_master_bus(&cfg, &bus);
}

esp_err_t hw_attach(uint8_t address, i2c_master_dev_handle_t *dev)
{
    esp_err_t ready = hw_bus_init();
    if (ready != ESP_OK)
        return ready;
    const i2c_device_config_t cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = address,
        .scl_speed_hz = 100000,
    };
    esp_err_t err = i2c_master_probe(bus, address, 60);
    ESP_LOGI("board", "I2C 0x%02x: %s", address, esp_err_to_name(err));
    return err == ESP_OK ? i2c_master_bus_add_device(bus, &cfg, dev) : err;
}
