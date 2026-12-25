idf_component_register(SRCS "board.c"
                       INCLUDE_DIRS "include"
                       REQUIRES lcd touch mic speaker param
                       PRIV_REQUIRES board_hw wifi market)
