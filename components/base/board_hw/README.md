# ES3C28P shared hardware

[Pin assignments](include/board_pins.h) · [Panel dimensions](include/panel_geometry.h) · [Audio format](include/audio_format.h) · [Transport API](include/board_hw.h)

This component is the hardware-specific dependency of the four drivers. Application code normally includes the driver headers or [board.h](../../service/board/include/board.h).

- [bus.c](bus.c) owns I²C port 0 on SDA16 and SCL15. Device initialization probes the seven-bit address and attaches a 100 kHz device handle. One bus serves touch and audio.
- [codec.c](codec.c) owns one ES8311 at 0x18. It configures both directions of I²S0 once and shares that result between the microphone and speaker. The TX clock remains active to clock capture even when the amplifier is muted. RX starts only during capture.
- I²S uses MCLK4, BCLK5, WS7, DIN6 and DOUT8. Each mono application block represents 20 ms at 16 kHz. Each stereo transport buffer contains 640 signed 16-bit samples. RX and TX use separate buffers.
- Use one startup task. A codec initialization failure is cached until reboot to avoid allocating duplicate I²S channels. Each transfer has a 120 ms timeout. A short transfer returns `ESP_ERR_INVALID_SIZE`.

The [schematic](../../../0-docs/hw-doc/2.8inch_ESP32-S3_Display_Schematic.pdf) and [codec datasheet](../../../0-docs/hw-doc/ES8311_DS.pdf) are the hardware references. Keep register configuration here when adding audio features.
