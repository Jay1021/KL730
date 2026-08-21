#!/bin/sh -xe
(
cd $(dirname $(realpath $0))
echo -n $PWD/dsp > /sys/module/firmware_class/parameters/path
insmod xrp.ko
insmod xrp_hw_leipzig.ko
echo -n 20 > /sys/module/xrp/parameters/firmware_command_timeout
)
