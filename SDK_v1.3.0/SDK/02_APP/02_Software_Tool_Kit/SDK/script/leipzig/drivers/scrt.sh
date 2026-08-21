#!/bin/sh -xe

(
cd $(dirname $(realpath $0))
insmod umdevxs_k.ko
mojor=$(grep umdevxs_c /proc/devices |cut -d' ' -f1)
mknod /dev/umdevxs_c c $mojor 0
)
