idf_component_register(SRCS "param.c" "param_diag.c" "param_nvs.c"
                       INCLUDE_DIRS "include"
                       PRIV_REQUIRES nvs_store)
