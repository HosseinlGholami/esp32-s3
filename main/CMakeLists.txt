idf_component_register(SRCS "main.c" "console.c"
                       PRIV_REQUIRES front-user core-fsm param esp_driver_usb_serial_jtag app_update)
