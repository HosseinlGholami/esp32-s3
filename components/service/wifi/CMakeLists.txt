if(CONFIG_ES3C28P_WIFI_SETTINGS)
    set(wifi_sources "wifi_service.c" "wifi_radio.c")
else()
    set(wifi_sources "wifi_service_stub.c")
endif()

# PRIV_REQUIRES must not be made conditional here: ESP-IDF resolves a component's
# dependency graph in an early pass that does not yet have CONFIG_* values in scope,
# so a Kconfig-guarded requires list silently resolves empty. Only the source list
# above is safe to condition on the Kconfig option.
idf_component_register(SRCS ${wifi_sources}
                       INCLUDE_DIRS "include"
                       PRIV_INCLUDE_DIRS "."
                       REQUIRES param
                       PRIV_REQUIRES esp_wifi esp_netif esp_event esp_timer nvs_flash)
