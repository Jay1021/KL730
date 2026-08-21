#!/bin/sh -xe

unset loc

if [[ $# -ge 1 ]]; then
loc=$1
if [[ ${loc:0:1} != / ]]; then
loc=$PWD/$loc
fi
fi

(
cd $(dirname $(realpath $0))
test -z $loc && loc=$PWD/dsp
echo -n $loc > /sys/module/firmware_class/parameters/path
insmod xrp.ko
insmod xrp_hw_leipzig.ko
echo -n 20 > /sys/module/xrp/parameters/firmware_command_timeout
)
