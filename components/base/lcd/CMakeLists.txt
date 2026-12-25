idf_component_register(SRCS "lcd.c"
                       INCLUDE_DIRS "include"
                       REQUIRES board_hw PRIV_REQUIRES esp_driver_spi esp_driver_gpio)
