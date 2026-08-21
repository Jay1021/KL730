#!/bin/bash

# BUILD_TYPE 由下方選單動態設定

BUILD_DIR_PREFIX="build_"
BUILD_SH_DIR=${PWD}
PWD=`pwd`

PLATFORM_DIR="leipzig"
CMAKE_TOOLCHAIN_FILE=devel_leipzig_toolchain.cmake

BUILD_DIR=${BUILD_DIR_PREFIX}${PLATFORM_DIR}
########################
# Remove previous build folder
########################
rm -fr bin


########################
# Add kp_firmware, kp_loader VERSION
########################
source ./utils/shell/utils.sh
util_add_fw_version_file

########################
# Select build type
########################
echo ""
echo "========================================="
echo " Select build type:"
echo "========================================="
echo "  1) Release - O3, strip, NDEBUG, production          (default)"
echo "  2) Alpha   - O0, g3, ASAN, DEBUG, internal test"
echo "  3) Beta    - O0, g3, ASAN, DEBUG, external test"
echo "========================================="
read -p "Enter number [1]: " mode_choice
mode_choice="${mode_choice:-1}"
case "$mode_choice" in
    2) BUILD_TYPE="Debug";   APP_MODE="alpha" ;;
    3) BUILD_TYPE="Debug";   APP_MODE="beta" ;;
    *) BUILD_TYPE="Release"; APP_MODE="release" ;;
esac
echo "Build type: ${BUILD_TYPE}  (APP_MODE=${APP_MODE})"

########################
# build
########################
cd ${BUILD_SH_DIR}
rm ${BUILD_DIR} lib/${PLATFORM_DIR} -rf
mkdir -p ${BUILD_DIR}
cd ${BUILD_DIR}
cmake .. -DCMAKE_BUILD_TYPE=${BUILD_TYPE} \
	-DPLATFORM_TYPE=${PLATFORM_TYPE} \
	-DSDK_TYPE=SDK_IPCAMERA \
	-DCMAKE_TOOLCHAIN_FILE=../../cmake/${CMAKE_TOOLCHAIN_FILE} \
	-DAPP_MODE=${APP_MODE} || exit 1

########################
# Select build target
########################
SOLUTION_DIR="${BUILD_SH_DIR}/solution"
apps=()
for dir in "${SOLUTION_DIR}"/msi_*/; do
    if [ -f "${dir}/CMakeLists.txt" ]; then
        apps+=("$(basename "$dir")")
    fi
done

echo ""
echo "========================================="
echo " Select app to build:"
echo "========================================="
echo "  0) All"
for i in "${!apps[@]}"; do
    printf "  %d) %s\n" "$((i+1))" "${apps[$i]}"
done
echo "========================================="
read -p "Enter number [0]: " choice
choice="${choice:-0}"

if [ "$choice" = "0" ]; then
    make "${apps[@]}" -j || exit 1
#    make install || exit 1
else
    if ! [[ "$choice" =~ ^[0-9]+$ ]] || [ "$choice" -gt "${#apps[@]}" ]; then
        echo "Invalid choice: $choice"
        exit 1
    fi
    target="${apps[$((choice-1))]}"
    echo "Building target: $target"
    make "$target" -j || exit 1
#    make install/fast 2>/dev/null || true
fi


########################
# Build summary
########################
get_version() {
    local version_h="${SOLUTION_DIR}/$1/include/version.h"
    [ ! -f "$version_h" ] && echo "unknown" && return
    local major minor patch build_date app_mode
    major=$(grep '#define VERSION_MAJOR' "$version_h" | awk '{print $3}')
    minor=$(grep '#define VERSION_MINOR' "$version_h" | awk '{print $3}')
    patch=$(grep '#define VERSION_PATCH' "$version_h" | awk '{print $3}')
    build_date=$(grep '#define BUILD_DATE' "$version_h" | awk '{print $3}' | tr -d '"')
    app_mode=$(grep '#define APP_MODE' "$version_h" | awk '{print $3}' | tr -d '"')
    echo "${major}.${minor}.${patch}.${build_date}${app_mode}"
}

cd ${BUILD_SH_DIR}/bin
echo ""
echo "============================================================"
echo " Build summary:"
echo "============================================================"
printf "  %-14s  %-20s  %s\n" "App" "Version" "Path"
printf "  %-14s  %-20s  %s\n" "--------------" "--------------------" "--------------------"
if [ "$choice" = "0" ]; then
    for app in "${apps[@]}"; do
        bin="./kp_firmware/bin/$app"
        if [ -f "$bin" ]; then
            printf "  %-14s  %-20s  %s\n" "$app" "v$(get_version $app)" "$(realpath $bin)"
        else
            printf "  %-14s  %-20s  %s\n" "$app" "-" "[not found]"
        fi
    done
else
    bin="./kp_firmware/bin/$target"
    if [ -f "$bin" ]; then
        printf "  %-14s  %-20s  %s\n" "$target" "v$(get_version $target)" "$(realpath $bin)"
    else
        printf "  %-14s  %-20s  %s\n" "$target" "-" "[not found]"
    fi
fi
echo "============================================================"
echo ""

########################
# Copy to NFS
########################

copy_to_nfs() {
    local bin=$1
    local dest=$2
    if [ "$choice" = "0" ] || [ "${target:-}" = "$bin" ]; then
        cp ./kp_firmware/bin/$bin $dest && echo "Copied $bin to $dest" || echo "Skip $bin (not found)"
    fi
}

#copy_to_nfs kp_firmware_host_stream /home/meimei/MSI_ACS/Kneron/KL730/nfs/kp_firmware/kp_firmware_host_stream/
#copy_to_nfs test_video_source /home/meimei/MSI_ACS/Kneron/KL730/nfs/kp_firmware/test_video_source/
#copy_to_nfs test_video_source_voc /home/meimei/MSI_ACS/Kneron/KL730/nfs/kp_firmware/test_video_source_voc/
#copy_to_nfs test_e_mirror /home/meimei/MSI_ACS/Kneron/KL730/nfs/kp_firmware/test_e_mirror/
#copy_to_nfs test_e_mirror_msg_sender /home/meimei/MSI_ACS/Kneron/KL730/nfs/kp_firmware/test_e_mirror/
#copy_to_nfs test_dma_utils /home/meimei/MSI_ACS/Kneron/KL730/nfs/kp_firmware/test_dma_utils/
#copy_to_nfs test_voc_dma_utils /home/meimei/MSI_ACS/Kneron/KL730/nfs/kp_firmware/test_voc_dma_utils
copy_to_nfs msi_e_mirror /home/meimei/MSI_ACS/Kneron/KL730/nfs/kp_firmware/msi_e_mirror
copy_to_nfs msi_record /home/meimei/MSI_ACS/Kneron/KL730/nfs/kp_firmware/msi_record
copy_to_nfs msi_update /home/meimei/MSI_ACS/Kneron/KL730/nfs/kp_firmware/msi_update