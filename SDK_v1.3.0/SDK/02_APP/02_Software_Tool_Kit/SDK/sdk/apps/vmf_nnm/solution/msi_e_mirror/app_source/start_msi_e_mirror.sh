#!/bin/sh
(
cd $(dirname $(realpath $0))

usage() {
  printf "Usage: %s [-d] [-w] [-h]\n" "$0"
  printf "  -d  Enable debug mode (print more logs)\n"
  printf "  -w  Enable watchdog\n"
  printf "  -h  Show this help message\n"
}

DEBUG_FLAG=""
WATCHDOG_FLAG=""
while getopts "dwh" opt; do
  case $opt in
    d) DEBUG_FLAG="-d" ;;
    w) WATCHDOG_FLAG="-w" ;;
    h) usage; exit 0 ;;
    *) usage; exit 1 ;;
  esac
done

mkdir -p /tmp/venc/c0/
mkdir -p /tmp/aenc/c0/
mkdir -p /tmp/playback/c0/
mkdir -p /tmp/twoway/c0/
mkdir -p /tmp/sr/c0/

if [ -n "$DEBUG_FLAG" ]; then
  # copy resource from nand to current directory
  RESOURCE_PATH="/mnt/nand/Resource/Resource_TP2855"
  if [ -d $RESOURCE_PATH ]; then
    printf "copy resource ($RESOURCE_PATH) to ./Resource \n"
    rm -r ./Resource
    cp -r $RESOURCE_PATH ./Resource
  else
    printf "resource ($RESOURCE_PATH) not exist. \n"
  fi

  # copy msi_e_mirror firmware from nand to ./kp_firmware
  MSI_E_MIRROR_DIR="/mnt/nand/kp_firmware/msi_e_mirror"
  if [ -d $MSI_E_MIRROR_DIR ]; then
    printf "copy msi_e_mirror dir ($MSI_E_MIRROR_DIR) to ./kp_firmware \n"
    cp -r $MSI_E_MIRROR_DIR ./kp_firmware
  else
    printf "msi_e_mirror dir ($MSI_E_MIRROR_DIR) not exist. \n"
  fi

  # copy msi_record firmware from nand to ./kp_firmware
  MSI_RECORD_DIR="/mnt/nand/kp_firmware/msi_record"
  if [ -d $MSI_RECORD_DIR ]; then
    printf "copy msi_record dir ($MSI_RECORD_DIR) to ./kp_firmware \n"
    cp -r $MSI_RECORD_DIR ./kp_firmware
  else
    printf "msi_record dir ($MSI_RECORD_DIR) not exist. \n"
  fi

  # ASan log output (only effective when binary is built with -fsanitize=address)
  ASAN_LOG_DIR="/mnt/flash/leipzig/msi/.logs/asan"
  mkdir -p $ASAN_LOG_DIR
  ASAN_LOG_TIME=$(date +"%Y%m%d_%H%M%S")
  export ASAN_OPTIONS="log_path=${ASAN_LOG_DIR}/asan_log_${ASAN_LOG_TIME}:log_exe_name=true:disable_coredump=0:unmap_shadow_on_exit=1:abort_on_error=1"

  # enable core dump
  CORE_DUMP_DIR="/mnt/flash/leipzig/msi/.logs/core"
  mkdir -p $CORE_DUMP_DIR
  ulimit -c unlimited
  echo "$CORE_DUMP_DIR/core.%e.%p.%t" > /proc/sys/kernel/core_pattern
fi

# load library
export LD_LIBRARY_PATH=$PWD/lib


# start msi e mirror
./kp_firmware/msi_e_mirror/msi_e_mirror \
-l ./kp_firmware/msi_e_mirror/config/msi_log_config.ini \
-c ./kp_firmware/msi_e_mirror/config/config.ini \
$WATCHDOG_FLAG
)
