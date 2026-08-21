#!/bin/bash
#How to execute:
#cd to current path
#. ./init_usb_companion_gadget.sh

#Please make sure the usb gadget related lib already put to leipzig\lib.
#usb gadget related lib
#libconfig.so.11.1.0, libconfig.so.11
#libusbgx.so.1, libusbgx.so, libusbgx.so.2, libusbgx.so.2.0.0


export PATH=$(pwd):$PATH
export LD_LIBRARY_PATH=$(pwd)/lib:$LD_LIBRARY_PATH
echo "[init_usb_companion_gadget.sh] show current env path we need"
env|grep PATH
echo "[init_usb_companion_gadget.sh] insert usb gadget related drivers"
mount -t debugfs none /sys/kernel/debug
insmod driver/libcomposite.ko
insmod driver/usb_f_fs.ko
mount none /sys/kernel/config/ -t configfs



