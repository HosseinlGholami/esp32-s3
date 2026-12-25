#pragma once
// ES3C28P portrait board. LCD reset shares EN, touch has its own reset.
enum {
    LCD_CS = 10,
    LCD_MOSI = 11,
    LCD_SCK = 12,
    LCD_MISO = 13,
    LCD_DC = 46,
    LCD_BL = 45,
    BUS_SDA = 16,
    BUS_SCL = 15,
    TOUCH_RST = 18,
    TOUCH_INT = 17,
    AMP_MUTE = 1,
    AUDIO_MCLK = 4,
    AUDIO_BCLK = 5,
    AUDIO_WS = 7,
    AUDIO_DIN = 6,
    AUDIO_DOUT = 8,
};
