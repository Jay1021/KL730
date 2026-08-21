file(GLOB LVGL_SRCS
	"${CMAKE_CURRENT_SOURCE_DIR}/lvgl/src/*/*.c"
	"${CMAKE_CURRENT_SOURCE_DIR}/lvgl/custom/*.c"
	"${CMAKE_CURRENT_SOURCE_DIR}/lv_drivers/display/v4l2dev.c"
	"${CMAKE_CURRENT_SOURCE_DIR}/lv_drivers/indev/evdev.c")

set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wno-missing-field-initializers")
add_definitions("-DLV_CONF_INCLUDE_SIMPLE")
add_library(lvgl SHARED ${LVGL_SRCS})
target_link_libraries(lvgl PRIVATE vmf util)
set_target_properties(lvgl PROPERTIES SOVERSION 1 VERSION 1.0.0.0)
