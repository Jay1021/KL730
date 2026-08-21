cmake_minimum_required(VERSION 3.24 FATAL_ERROR)
project(Leipzig LANGUAGES C CXX)

set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall -Wextra -Werror -fPIC -pthread")
set(CMAKE_C_FLAGS_RELEASE "${CMAKE_C_FLAGS_RELEASE} -s")
set(CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG} -g3 -O0")

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(EXECUTABLE_OUTPUT_PATH ${CMAKE_CURRENT_SOURCE_DIR}/bin)
set(LIBRARY_OUTPUT_PATH ${CMAKE_CURRENT_SOURCE_DIR}/lib)

set(LVGL_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../../open_source/lvgl")
file(GLOB LIB_SRCS
	"${LVGL_DIR}/lvgl/src/*/*.c"
	"${LVGL_DIR}/lvgl/custom/*.c"
	"${LVGL_DIR}/lv_drivers/display/monitor.c"
	"${LVGL_DIR}/lv_drivers/indev/mouse.c"
	"${LVGL_DIR}/lv_drivers/indev/mousewheel.c"
	"${LVGL_DIR}/lv_drivers/indev/keyboard.c")
add_library(lvgl STATIC ${LIB_SRCS})
target_link_libraries(lvgl PUBLIC SDL2)
target_include_directories(lvgl PUBLIC ${LVGL_DIR})
target_compile_definitions(lvgl
	PRIVATE LV_CONF_INCLUDE_SIMPLE
	PUBLIC PC_SIMULATOR)

set(APP_DIR "${CMAKE_CURRENT_SOURCE_DIR}/..")

file(GLOB APP_SRCS
	"${APP_DIR}/*.c"
	"${APP_DIR}/img/img_*.c")
list(REMOVE_ITEM APP_SRCS "${APP_DIR}/lvgl_pcsimulator_msg_sender.c")
add_executable(lvgl_pcsimulator ${APP_SRCS})
target_link_libraries(lvgl_pcsimulator PRIVATE lvgl)
target_compile_definitions(lvgl_pcsimulator PRIVATE _GNU_SOURCE)
