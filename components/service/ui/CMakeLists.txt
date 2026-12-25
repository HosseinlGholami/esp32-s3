if(CONFIG_ES3C28P_DESIGNED_UI)
    set(ui_sources "designed_ui.c" "generated/layout.c")
else()
    set(ui_sources "ui.c" "interaction.c")
endif()

idf_component_register(SRCS ${ui_sources}
                       INCLUDE_DIRS "include"
                       PRIV_INCLUDE_DIRS "."
                       REQUIRES lcd touch param)
