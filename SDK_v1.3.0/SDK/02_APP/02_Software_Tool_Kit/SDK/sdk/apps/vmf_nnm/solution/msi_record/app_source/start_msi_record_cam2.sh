#!/bin/sh
(
cd $(dirname $(realpath $0))

mkdir -p /tmp/venc/c0/
mkdir -p /tmp/aenc/c0/
mkdir -p /tmp/playback/c0/
mkdir -p /tmp/twoway/c0/
mkdir -p /tmp/sr/c0/

MSI_RECORD_DIR="/mnt/nand/kp_firmware/msi_record"
if [ -d $MSI_RECORD_DIR ]; then
  printf "copy msi_record dir ($MSI_RECORD_DIR) to ./kp_firmware \n"
  cp -r $MSI_RECORD_DIR ./kp_firmware
else
  printf "msi_record dir ($MSI_RECORD_DIR) not exist. \n"
fi

# load library
export LD_LIBRARY_PATH=$PWD/lib

# start msi record
./kp_firmware/msi_record/msi_record \
-u cam2 \
-l ./kp_firmware/msi_record/config/msi_log_config.ini \
-c ./kp_firmware/msi_record/config/msi_record_config_cam2.ini
)
