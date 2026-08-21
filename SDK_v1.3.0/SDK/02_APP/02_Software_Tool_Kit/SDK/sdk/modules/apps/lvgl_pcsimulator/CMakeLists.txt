file(GLOB SRCS "img/img_*.c" "*.c")
list(REMOVE_ITEM SRCS "${CMAKE_CURRENT_SOURCE_DIR}/lvgl_pcsimulator_msg_sender.c")
add_executable(lvgl_pcsimulator ${SRCS})
target_link_libraries(lvgl_pcsimulator PRIVATE msgbroker lvgl util vmf)
target_compile_options(lvgl_pcsimulator PRIVATE -pthread)
target_compile_definitions(lvgl_pcsimulator PRIVATE _GNU_SOURCE)

add_executable(lvgl_pcsimulator_msg_sender lvgl_pcsimulator_msg_sender.c)
target_link_libraries(lvgl_pcsimulator_msg_sender PRIVATE msgbroker)
