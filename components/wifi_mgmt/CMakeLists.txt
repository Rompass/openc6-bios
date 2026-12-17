idf_build_get_property(target IDF_TARGET)
if(target STREQUAL "esp32")
    set(HAL_TARGET "esp32")
else()
    string(REGEX REPLACE "^esp32" "" HAL_TARGET "${target}")
endif()

set(_hal_board_h "${CMAKE_CURRENT_LIST_DIR}/../open_hal/targets/${HAL_TARGET}/include/hal_board.h")
set(HAS_WIFI FALSE)
if(EXISTS "${_hal_board_h}")
    file(READ "${_hal_board_h}" _hal_board_hdr)
    if(_hal_board_hdr MATCHES "#define[ \t]+HAL_CAP_WIFI[ \t]+1")
        set(HAS_WIFI TRUE)
    endif()
endif()

if(HAS_WIFI)
    idf_component_register(SRCS "wifi_mgmt.c"
                           INCLUDE_DIRS "include"
                           REQUIRES esp_wifi esp_netif esp_event nvram freertos management_engine sandbox led_mgmt open_hal)
else()
    idf_component_register(SRCS "wifi_mgmt.c"
                           INCLUDE_DIRS "include"
                           REQUIRES nvram management_engine sandbox led_mgmt open_hal)
endif()
