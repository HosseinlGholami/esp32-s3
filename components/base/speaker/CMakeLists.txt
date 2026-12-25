idf_component_register(SRCS "speaker.c"
                       INCLUDE_DIRS "include"
                       REQUIRES board_hw PRIV_REQUIRES esp_driver_gpio)
