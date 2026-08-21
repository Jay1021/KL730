ADD_DEFINITIONS("-DVATICS_PLATFORM")

SET(APP_PATH            "${KDP_APPS}/solution/app_flow"         CACHE STRING "The path of app.")
SET(COMMON_PATH         "${KDP_APPS}/solution/common"           CACHE STRING "The path of common include.")
SET(PRE_POST_PROC_PATH  "${APP_PATH}/pre_post_proc"             CACHE STRING "The path of pre post proc for app.")

INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/include
                    ${APP_PATH}/include/
                    ${PRE_POST_PROC_PATH}/include/
                    ${COMMON_PATH}/
)

LINK_DIRECTORIES(${APP_PATH}/lib)
SET(LINK_LIST util m) #util: membroker and libsyncringbuffer inside

LIST(APPEND LINK_LIST vmf_nnm kutils aio pthread app_yolo)

FILE(GLOB_RECURSE SRC_LIST "./*.c"
                           "${APP_PATH}/*.c"
                           "${PRE_POST_PROC_PATH}/*.c"
)

#ADD_DEFINITIONS("-DDEBUG")
SET(TARGET_NAME kp_firmware)
ADD_EXECUTABLE(${TARGET_NAME} ${SRC_LIST})
set_target_properties(${TARGET_NAME} PROPERTIES LINK_FLAGS "-Wl,-rpath,$ORIGIN/../lib")
TARGET_LINK_LIBRARIES(${TARGET_NAME} ${LINK_LIST})

SET(OUTPUT_KP_FIRMWARE_PATH ${KDP_APPS}/bin/kp_firmware)

INSTALL(DIRECTORY ${VTCS_SW_DEV_ROOT}/lib
        DESTINATION ${OUTPUT_KP_FIRMWARE_PATH})

INSTALL(DIRECTORY ${APP_PATH}/lib
        DESTINATION ${OUTPUT_KP_FIRMWARE_PATH})

INSTALL(DIRECTORY ${KDP_APPS}/utils/usb_init_data/${PLATFORM_DIR}/lib
        DESTINATION ${OUTPUT_KP_FIRMWARE_PATH}
        USE_SOURCE_PERMISSIONS)

INSTALL(FILES ${KDP_APPS}/utils/usb_init_data/${PLATFORM_DIR}/gt
              ${KDP_APPS}/utils/usb_init_data/${PLATFORM_DIR}/gt.conf
        DESTINATION ${OUTPUT_KP_FIRMWARE_PATH}/bin)

#Target board rootfs
INSTALL(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/init_flow/etc/${PLATFORM_DIR}/
        DESTINATION ${OUTPUT_KP_FIRMWARE_PATH}/../target/mnt/flash/etc
        USE_SOURCE_PERMISSIONS)

INSTALL(DIRECTORY ${KDP_APPS}/utils/usb_init_data/${PLATFORM_DIR}/
        DESTINATION ${OUTPUT_KP_FIRMWARE_PATH}/../target/mnt/flash/plus/usb_init_data
        USE_SOURCE_PERMISSIONS)

INSTALL(DIRECTORY ${KDP_APPS}/bin/kp_firmware
        DESTINATION ${OUTPUT_KP_FIRMWARE_PATH}/../target/mnt/flash/plus/kp_firmware/kp_firmware_0
        USE_SOURCE_PERMISSIONS)

INSTALL(DIRECTORY ${KDP_APPS}/bin/kp_firmware
        DESTINATION ${OUTPUT_KP_FIRMWARE_PATH}/../target/mnt/flash/plus/kp_firmware/kp_firmware_1
        USE_SOURCE_PERMISSIONS)

INSTALL(DIRECTORY
        DESTINATION ${OUTPUT_KP_FIRMWARE_PATH}/../target/mnt/flash/plus/kp_model)


# #build each test-purpose executable (allow only one _test.c)
# file( GLOB app_tests ${CMAKE_CURRENT_SOURCE_DIR}/*_test.c )
# foreach(app_sourcefile ${app_tests} )
#     file(RELATIVE_PATH filename ${CMAKE_CURRENT_SOURCE_DIR} ${app_sourcefile})
#     string( REPLACE ".c" "" file_no_ext ${filename} )
#     add_executable(${file_no_ext} ${app_sourcefile} )
#     target_link_libraries(${file_no_ext} ${LINK_LIST} )
# endforeach(app_sourcefile ${app_tests} )

