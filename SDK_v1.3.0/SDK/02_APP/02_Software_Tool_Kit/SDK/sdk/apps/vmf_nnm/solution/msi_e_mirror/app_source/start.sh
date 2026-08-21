#!/bin/sh -e
(
cd $(dirname $(realpath $0))

if ! ./gpio-init.sh; then
    echo "GPIO script failed"
fi

if ! ./ir-nec.sh; then
    echo "IR-NEC script failed"
fi

./acc-init.sh
./mount_sdcard.sh
#./mount_nfs.sh &
./check_update.sh
./msi_e_mirror_startup.sh
)
