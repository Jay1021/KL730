ADD_DEFINITIONS("-DVATICS_PLATFORM")

if(NOT DEFINED APP_MODE)
    set(APP_MODE "release")
endif()
message(STATUS "[msi_record] APP_MODE=${APP_MODE}")

# Set version
set(VERSION_FILE "${CMAKE_CURRENT_SOURCE_DIR}/include/version.h")

# Calculate days since 2020-01-01 (1577836800) as BUILD_DATE
string(TIMESTAMP NOW_SEC "%s" UTC)
set(START_SEC 1577836800)
math(EXPR DAYS_DIFF "(${NOW_SEC} - ${START_SEC}) / 86400")
execute_process(
        COMMAND sed -i "s/^#define BUILD_DATE .*/#define BUILD_DATE      \"${DAYS_DIFF}\"/" ${VERSION_FILE}
)

# Map cmake APP_MODE to version.h APP_MODE suffix
# release -> "" | beta -> "-beta" | others (alpha...) -> "-alpha"
if(APP_MODE STREQUAL "release")
    set(VERSION_APP_MODE "")
elseif(APP_MODE STREQUAL "beta")
    set(VERSION_APP_MODE "-beta")
else()
    set(VERSION_APP_MODE "-alpha")
endif()
execute_process(
        COMMAND sed -i "s/^#define APP_MODE .*/#define APP_MODE  \"${VERSION_APP_MODE}\"/" ${VERSION_FILE}
)

SET(APP_PATH            "${KDP_APPS}/solution/app_flow"         CACHE STRING "The path of app.")
SET(COMMON_PATH         "${KDP_APPS}/solution/common"           CACHE STRING "The path of common include.")
SET(PRE_POST_PROC_PATH  "${APP_PATH}/pre_post_proc"             CACHE STRING "The path of pre post proc for app.")
SET(FEC_PATH            "${KDP_APPS}/solution/fec"              CACHE STRING "The path of fec.")
SET(MSI_COMMON_PATH     "${KDP_APPS}/solution/msi_common"       CACHE STRING "The path of msi common.")

INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/include
                    ${CMAKE_CURRENT_SOURCE_DIR}/config/include
                    ${APP_PATH}/include/
                    ${PRE_POST_PROC_PATH}/include/
                    ${COMMON_PATH}/
                    ${FEC_PATH}
                    ${MSI_COMMON_PATH}/include
)

LINK_DIRECTORIES(${APP_PATH}/lib)

SET(LINK_LIST vmf msgbroker util m iniparser avicontainer mp4container)
LIST(APPEND LINK_LIST   vmf_nnm
                        kutils
                        aio
                        pthread
                        app_yolo
)

FILE(GLOB_RECURSE SRC_LIST "./*.c"
                            "${APP_PATH}/*.c"
                            "${PRE_POST_PROC_PATH}/*.c"
                            "${FEC_PATH}/*.c"
                            "${MSI_COMMON_PATH}/*.c"
)

# Exclude controller sources from the main msi_record build
FILE(GLOB CONTROLLER_SRC "./controller/*.c")
LIST(REMOVE_ITEM SRC_LIST ${CONTROLLER_SRC})


# -------------------------------------------------------
# Target: msi_record
# -------------------------------------------------------
SET(TARGET_NAME msi_record)
ADD_EXECUTABLE(${TARGET_NAME} ${SRC_LIST})
set_target_properties(${TARGET_NAME} PROPERTIES LINK_FLAGS "-Wl,-rpath,$ORIGIN/../lib")
TARGET_LINK_LIBRARIES(${TARGET_NAME} ${LINK_LIST})


# -------------------------------------------------------
# Target: msi_record_controller  (standalone CLI tool)
# -------------------------------------------------------
SET(CONTROLLER_TARGET_NAME msi_record_controller)
ADD_EXECUTABLE(${CONTROLLER_TARGET_NAME}
    ${CONTROLLER_SRC}
    ${MSI_COMMON_PATH}/log/log.c
    ${MSI_COMMON_PATH}/directory_utils.c
    ${MSI_COMMON_PATH}/file_utils.c
    ${MSI_COMMON_PATH}/socket/socket_utils.c
    ${MSI_COMMON_PATH}/record/record_utils.c
    ${MSI_COMMON_PATH}/record/ts_muxer.c
)
TARGET_INCLUDE_DIRECTORIES(${CONTROLLER_TARGET_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${MSI_COMMON_PATH}/include
)
TARGET_LINK_LIBRARIES(${CONTROLLER_TARGET_NAME} pthread avicontainer mp4container)

SET(OUTPUT_KP_FIRMWARE_PATH ${KDP_APPS}/bin/kp_firmware)


