#!/bin/sh -ex
(
cd $(dirname $(realpath $0))

mkdir -p /tmp/venc/c0/
mkdir -p /tmp/aenc/c0/
mkdir -p /tmp/playback/c0/
mkdir -p /tmp/twoway/c0/
mkdir -p /tmp/sr/c0/

export LD_LIBRARY_PATH=$PWD/lib
./rtsps -c stream_server_config.ini &
./streamer -D

### Notice : Codec type AAC4, sample rate 8000, bit rate 32000, ADTS format, stereo ###
# ./tiny_aenc_mmap -d "hw:0,0" -r 8000 -C 0 -b 32000 -x 1 -S 0 &
# sleep 2
### Line-in (0-100)
# ./volume_ctrl -i 0 -m 0 -v 100
### Mic-in (0-3)
# ./volume_ctrl -i 0 -m 0 -v 3
# ./playback_example -d "hw:0,0" -r 8000 -c 2 -C 0 &
)
