idf_component_register(SRCS "core_fsm.c" "settings.c" "wifi_draft.c" "ota_draft.c"
                       INCLUDE_DIRS "include"
                       REQUIRES param
                       PRIV_REQUIRES diagnostics board wifi market)
