if(CONFIG_ES3C28P_MARKET_DATA)
    set(market_sources "market_service.c" "market_http.c" "market_parse.c")
else()
    set(market_sources "market_service_stub.c")
endif()

# PRIV_REQUIRES stays unconditional (not gated on CONFIG_*) for the same reason
# documented in components/service/wifi/CMakeLists.txt: ESP-IDF resolves a component's
# dependency graph before Kconfig values are in scope for that purpose.
idf_component_register(SRCS ${market_sources}
                       INCLUDE_DIRS "include"
                       PRIV_INCLUDE_DIRS "."
                       REQUIRES wifi
                       PRIV_REQUIRES esp_http_client esp-tls mbedtls param)
