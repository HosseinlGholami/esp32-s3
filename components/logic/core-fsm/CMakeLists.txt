idf_component_register(SRCS "core_fsm.c" "settings.c"
                       INCLUDE_DIRS "include"
                       REQUIRES param
                       PRIV_REQUIRES diagnostics board)
