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
    idf_component_register(SRCS "pxe_boot.c"
                           INCLUDE_DIRS "include"
                           REQUIRES esp_http_client esp_partition log app_update openc6_fs sandbox open_hal
                           PRIV_REQUIRES boot_manager)
else()
    idf_component_register(SRCS "pxe_boot.c"
                           INCLUDE_DIRS "include"
                           REQUIRES log openc6_fs sandbox open_hal)
endif()
