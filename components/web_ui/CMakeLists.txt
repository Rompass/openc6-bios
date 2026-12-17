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
    idf_component_register(SRCS "web_server.c" "c6wsh.c"
                           INCLUDE_DIRS "include"
                           REQUIRES esp_http_server nvram cjson spi_flash esp_partition nvs_flash
                                    esp_hw_support heap management_engine openc6_abi openc6_fs
                                    sandbox wifi_mgmt pxe_boot led_mgmt boot_manager open_hal
                           EMBED_FILES "www/index.html")
else()
    idf_component_register(SRCS "web_server.c" "c6wsh.c"
                           INCLUDE_DIRS "include"
                           REQUIRES openc6_abi open_hal)
endif()
