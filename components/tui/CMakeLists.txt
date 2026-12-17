idf_component_register(SRCS "tui_setup.c"
                       INCLUDE_DIRS "include"
                       REQUIRES open_hal nvram management_engine led_mgmt freertos log heap)
