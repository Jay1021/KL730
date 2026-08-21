#!/bin/sh
(
RESET='\033[0m'
YELLOW='\033[0;33m'
RED='\033[0;31m'
GREEN='\033[0;32m'

cd $(dirname $(realpath $0))

usage() {
  printf "Usage: %s [-d] [-h]\n" "$0"
  printf "  -d  Enable debug mode (print more logs)\n"
  printf "  -h  Show this help message\n"
}

DEBUG_FLAG=""
while getopts "dh" opt; do
  case $opt in
    d) DEBUG_FLAG="-d" ;;
    h) usage; exit 0 ;;
    *) usage; exit 1 ;;
  esac
done

mkdir -p /tmp/venc/c0/
mkdir -p /tmp/aenc/c0/
mkdir -p /tmp/playback/c0/
mkdir -p /tmp/twoway/c0/
mkdir -p /tmp/sr/c0/

export LD_LIBRARY_PATH=$PWD/lib

# start msi e mirror
./start_msi_e_mirror.sh $DEBUG_FLAG -w &
)
