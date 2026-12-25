idf_component_register(SRCS "diagnostics.c" "loopback.c"
                       INCLUDE_DIRS "include"
                       REQUIRES param
                       PRIV_REQUIRES board esp_timer esp_psram spi_flash)
