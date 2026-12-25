#pragma once
#include "driver/i2c_master.h"
#include "board_pins.h"
#include "audio_format.h"

// Internal transport shared by the device drivers. Initialize from one task.
esp_err_t hw_bus_init(void);
esp_err_t hw_attach(uint8_t address, i2c_master_dev_handle_t *dev);
esp_err_t codec_init(void);
esp_err_t codec_capture(bool enable);
esp_err_t codec_read_stereo(int16_t *block);
esp_err_t codec_write_stereo(const int16_t *block);
