#include "board_hw.h"
#include "esp_check.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2s_std.h"
#include <string.h>

static i2s_chan_handle_t tx, rx;
static i2c_master_dev_handle_t codec;
static esp_err_t reg_write(uint8_t addr, uint8_t value)
{
    const uint8_t pair[] = {addr, value};
    return i2c_master_transmit(codec, pair, sizeof(pair), 50);
}

static esp_err_t configure_codec(void)
{
    ESP_RETURN_ON_ERROR(hw_attach(0x18, &codec), "audio", "ES8311 probe");
    i2s_chan_config_t chan = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    chan.dma_desc_num = 4;
    chan.dma_frame_num = AUDIO_BLOCK_FRAMES;
    chan.auto_clear_after_cb = true;
    const i2s_std_config_t fmt = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(AUDIO_SAMPLE_RATE),
        .slot_cfg =
            I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg = {.mclk = AUDIO_MCLK,
                     .bclk = AUDIO_BCLK,
                     .ws = AUDIO_WS,
                     .dout = AUDIO_DOUT,
                     .din = AUDIO_DIN},
    };
    ESP_RETURN_ON_ERROR(i2s_new_channel(&chan, &tx, &rx), "audio", "channels");
    ESP_RETURN_ON_ERROR(i2s_channel_init_std_mode(tx, &fmt), "audio", "TX");
    ESP_RETURN_ON_ERROR(i2s_channel_init_std_mode(rx, &fmt), "audio", "RX");
    // TX supplies clocks even during capture. Empty DMA buffers play silence.
    ESP_RETURN_ON_ERROR(i2s_channel_enable(tx), "audio", "clocks");
    ESP_RETURN_ON_ERROR(reg_write(0, 0x1f), "audio", "reset");
    vTaskDelay(pdMS_TO_TICKS(20));
    static const uint8_t init[][2] = {
        // ES8311 slave, MCLK 4.096 MHz (256 fs), 16-bit Philips I2S.
        {0x45, 0},
        {0x01, 0x3f},
        {0x02, 0},
        {0x03, 0x10},
        {0x04, 0x10},
        {0x05, 0},
        {0x06, 3},
        {0x07, 0},
        {0x08, 0xff},
        {0x09, 0x0c},
        {0x0a, 0x4c}, // mute ADC output until a deliberate Record tap
        {0x10, 0x1f},
        {0x11, 0x7f},
        {0x0d, 1},
        {0x0e, 2},
        {0x12, 0},
        {0x13, 0x10},
        // Analog MIC1, PGA, ADC level and high-pass filter.
        {0x14, 0x1a},
        {0x15, 0x40},
        {0x16, 0x24},
        {0x17, 0xc8},
        {0x1b, 0x0a},
        {0x1c, 0x6a},
        // Unity DAC gain. The diagnostic mixer limits playback peaks in software.
        {0x31, 0},
        {0x32, 0xbf},
        {0x37, 0x08},
        {0x44, 0x50},
        {0x00, 0x80},
    };
    for (size_t i = 0; i < sizeof(init) / sizeof(init[0]); ++i) {
        ESP_RETURN_ON_ERROR(reg_write(init[i][0], init[i][1]), "audio", "codec register 0x%02x",
                            init[i][0]);
    }
    uint8_t addr = 0x32, value = 0;
    ESP_RETURN_ON_ERROR(i2c_master_transmit_receive(codec, &addr, 1, &value, 1, 50), "audio",
                        "DAC readback");
    ESP_LOGI("audio", "DAC volume reg=0x%02x, amplifier active low", value);
    return value == 0xbf ? ESP_OK : ESP_ERR_INVALID_RESPONSE;
}

esp_err_t codec_capture(bool enable)
{
    if (!enable) {
        esp_err_t err = i2s_channel_disable(rx);
        esp_err_t mute = reg_write(0x0a, 0x4c);
        return err == ESP_OK ? mute : err;
    }
    ESP_RETURN_ON_ERROR(i2s_channel_enable(rx), "audio", "start RX");
    esp_err_t err = reg_write(0x0a, 0x0c);
    if (err != ESP_OK)
        codec_capture(false);
    return err;
}

esp_err_t codec_init(void)
{
    // One hardware instance per boot, including when a partial init fails.
    static bool attempted;
    static esp_err_t result;
    if (!attempted) {
        result = configure_codec();
        attempted = true;
    }
    return result;
}

esp_err_t codec_read_stereo(int16_t *block)
{
    const size_t size = AUDIO_BLOCK_FRAMES * 2 * sizeof(*block);
    size_t bytes = 0;
    esp_err_t err = i2s_channel_read(rx, block, size, &bytes, 120);
    if (err != ESP_OK)
        return err;
    return bytes == size ? ESP_OK : ESP_ERR_INVALID_SIZE;
}

esp_err_t codec_write_stereo(const int16_t *block)
{
    const size_t size = AUDIO_BLOCK_FRAMES * 2 * sizeof(*block);
    size_t bytes = 0;
    esp_err_t err = i2s_channel_write(tx, block, size, &bytes, 120);
    if (err != ESP_OK)
        return err;
    return bytes == size ? ESP_OK : ESP_ERR_INVALID_SIZE;
}
