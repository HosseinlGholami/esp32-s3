if(CONFIG_ES3C28P_DESIGNED_UI)
    set(front_source "designer_front.c")
else()
    set(front_source "front_user.c")
endif()

idf_component_register(SRCS ${front_source}
                       INCLUDE_DIRS "include"
                       PRIV_REQUIRES core-fsm ui lcd touch param wifi)
