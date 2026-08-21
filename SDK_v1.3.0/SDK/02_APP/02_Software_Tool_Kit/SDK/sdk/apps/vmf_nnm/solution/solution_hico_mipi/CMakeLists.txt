ADD_DEFINITIONS("-DVATICS_PLATFORM")

SET(APP_PATH            "${KDP_APPS}/solution/app_flow"         CACHE STRING "The path of app.")
SET(COMMON_PATH         "${KDP_APPS}/solution/common"           CACHE STRING "The path of common include.")
SET(FEC_PATH            "${KDP_APPS}/solution/fec"              CACHE STRING "The path of fec include.")

INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/include
                    ${APP_PATH}/include
                    ${COMMON_PATH}
                    ${FEC_PATH}
)

LINK_DIRECTORIES(${APP_PATH}/lib)
SET(LINK_LIST vmf msgbroker util m iniparser)
LIST(APPEND LINK_LIST vmf_nnm kutils aio pthread app_yolo)


# executable kp_firmware
FILE(GLOB_RECURSE SRC_LIST "./*.c"
                        "${FEC_PATH}/*.c"
)

#ADD_DEFINITIONS("-DDEBUG")
SET(TARGET_NAME kp_firmware_hico_mipi)
ADD_EXECUTABLE(${TARGET_NAME} ${SRC_LIST})
set_target_properties(${TARGET_NAME} PROPERTIES LINK_FLAGS "-Wl,-rpath,$ORIGIN/../lib")
TARGET_LINK_LIBRARIES(${TARGET_NAME} ${LINK_LIST})

SET(OUTPUT_KP_FIRMWARE_PATH ${KDP_APPS}/bin/kp_firmware)

#Target board rootfs
INSTALL(DIRECTORY ${KDP_APPS}/../../../Resource
        DESTINATION ${OUTPUT_KP_FIRMWARE_PATH}/bin
        USE_SOURCE_PERMISSIONS
        PATTERN "Resource")

#INSTALL(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/nef
#        DESTINATION ${OUTPUT_KP_FIRMWARE_PATH}/bin
#        USE_SOURCE_PERMISSIONS)

INSTALL(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/ini
        DESTINATION ${OUTPUT_KP_FIRMWARE_PATH}/bin
        USE_SOURCE_PERMISSIONS)

INSTALL(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/init_flow/etc/${PLATFORM_DIR}/
        DESTINATION ${OUTPUT_KP_FIRMWARE_PATH}/../target/mnt/flash/etc
        USE_SOURCE_PERMISSIONS)

INSTALL(DIRECTORY ${KDP_APPS}/utils/usb_init_data/${PLATFORM_DIR}/
        DESTINATION ${OUTPUT_KP_FIRMWARE_PATH}/../target/mnt/flash/plus/usb_init_data
        USE_SOURCE_PERMISSIONS)



# #build each test-purpose executable (allow only one _test.c)
# file( GLOB app_tests ${CMAKE_CURRENT_SOURCE_DIR}/*_test.c )
# foreach(app_sourcefile ${app_tests} )
#     file(RELATIVE_PATH filename ${CMAKE_CURRENT_SOURCE_DIR} ${app_sourcefile})
#     string( REPLACE ".c" "" file_no_ext ${filename} )
#     add_executable(${file_no_ext} ${app_sourcefile} )
#     target_link_libraries(${file_no_ext} ${LINK_LIST} )
# endforeach(app_sourcefile ${app_tests} )

