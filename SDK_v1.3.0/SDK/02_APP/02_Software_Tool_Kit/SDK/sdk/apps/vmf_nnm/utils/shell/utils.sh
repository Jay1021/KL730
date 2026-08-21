#!/bin/bash

# util_add_fw_version_file()
#   to add VERSION file in build folder
#
# parameter:
#   (optional) user defined build number
#       no-set: (default)update with month/day string
#       chars : use the specifed char in force
function util_add_fw_version_file() {
    local fw_version_num_file="./VERSION"
    local loader_version_num_file="./SPL/kp_loader/VERSION"
    local daemon_version_num_file="./SPL/kp_daemon/VERSION"
    local fw_version_file="../../src/vmf_nnm/libvmf_nnm/include_internal/version.h"
    local loader_version_file="../../src/vmf_nnm/SPL_Internal/kp_loader/version.h"
    local daemon_version_file="../../src/vmf_nnm/SPL_Internal/kp_daemon/version.h"

    if [[ ! -f $fw_version_file ]];then
        echo "fw_version_file not found"
    fi

    if [[ ! -f $loader_version_file ]];then
        echo "loader_version_file not found"
    fi

    if [[ ! -f $daemon_version_file ]];then
        echo "daemon_version_file not found"
    fi

    if [[ ! -f $fw_version_file ]] || [[ ! -f $loader_version_file ]] || [[ ! -f $daemon_version_file ]];then
        echo ERROR! wrong FW root path is specified
        return 1
    fi

    FW_MAJOR=$(cat $fw_version_file | grep "#define IMG_FW_MAJOR" | awk '{printf "%d", $3}')
    FW_MINOR=$(cat $fw_version_file | grep "#define IMG_FW_MINOR" | awk '{printf "%d", $3}')
    FW_PATCH=$(cat $fw_version_file | grep "#define IMG_FW_PATCH" | awk '{printf "%d", $3}')
    FW_BUILD=$(cat $fw_version_file | grep "#define IMG_FW_BUILD" | awk '{printf "%d", $3}')
    echo "${FW_MAJOR}.${FW_MINOR}.${FW_PATCH}.${FW_BUILD}" > $fw_version_num_file

    LOADER_MAJOR=$(cat $loader_version_file | grep "#define IMG_FW_MAJOR" | awk '{printf "%d", $3}')
    LOADER_MINOR=$(cat $loader_version_file | grep "#define IMG_FW_MINOR" | awk '{printf "%d", $3}')
    LOADER_PATCH=$(cat $loader_version_file | grep "#define IMG_FW_PATCH" | awk '{printf "%d", $3}')
    LOADER_BUILD=$(cat $loader_version_file | grep "#define IMG_FW_BUILD" | awk '{printf "%d", $3}')
    echo "${LOADER_MAJOR}.${LOADER_MINOR}.${LOADER_PATCH}.${LOADER_BUILD}" > $loader_version_num_file

    DAEMON_MAJOR=$(cat $daemon_version_file | grep "#define IMG_FW_MAJOR" | awk '{printf "%d", $3}')
    DAEMON_MINOR=$(cat $daemon_version_file | grep "#define IMG_FW_MINOR" | awk '{printf "%d", $3}')
    DAEMON_PATCH=$(cat $daemon_version_file | grep "#define IMG_FW_PATCH" | awk '{printf "%d", $3}')
    DAEMON_BUILD=$(cat $daemon_version_file | grep "#define IMG_FW_BUILD" | awk '{printf "%d", $3}')
    echo "${DAEMON_MAJOR}.${DAEMON_MINOR}.${DAEMON_PATCH}.${DAEMON_BUILD}" > $daemon_version_num_file
}
