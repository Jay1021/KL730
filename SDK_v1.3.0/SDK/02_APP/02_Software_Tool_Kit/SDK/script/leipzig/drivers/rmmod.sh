#!/bin/sh -xe
(
cd $(dirname $(realpath $0))
lsmod | awk 'NR > 1 { print $1 }' | xargs -t rmmod
)
