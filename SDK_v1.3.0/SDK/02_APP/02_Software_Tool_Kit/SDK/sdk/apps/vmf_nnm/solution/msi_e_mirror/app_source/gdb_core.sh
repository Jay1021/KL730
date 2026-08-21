#!/bin/sh
(
RESET='\033[0m'
YELLOW='\033[0;33m'
RED='\033[0;31m'
GREEN='\033[0;32m'

cd $(dirname $(realpath $0))

BINARY="./msi_e_mirror"
CORE_DIR="/mnt/flash/leipzig/msi/.logs/core"
CORE_FILE=""

usage() {
  printf "Usage: %s [-c <core_file>] [-b <binary>] [-h]\n" "$0"
  printf "  -c  Core file path (default: latest core in $CORE_DIR)\n"
  printf "  -b  Binary path (default: $BINARY)\n"
  printf "  -h  Show this help message\n"
}

while getopts "c:b:h" opt; do
  case $opt in
    c) CORE_FILE="$OPTARG" ;;
    b) BINARY="$OPTARG" ;;
    h) usage; exit 0 ;;
    *) usage; exit 1 ;;
  esac
done

# list msi_e_mirror core files and let user select
if [ -z "$CORE_FILE" ]; then
  set -- $(ls -t "$CORE_DIR"/core.msi_e_mirror.* 2>/dev/null)
  if [ $# -eq 0 ]; then
    printf "${RED}[ERROR] No msi_e_mirror core file found in $CORE_DIR${RESET}\n"
    exit 1
  fi

  printf "${YELLOW}Available core files:${RESET}\n"
  i=1
  for f in "$@"; do
    printf "  [%d] %s\n" "$i" "$(basename "$f")"
    i=$((i + 1))
  done

  printf "${YELLOW}Select [1-%d]: ${RESET}" "$#"
  read SELECTION

  if ! printf '%s' "$SELECTION" | grep -qE '^[0-9]+$' \
      || [ "$SELECTION" -lt 1 ] || [ "$SELECTION" -gt $# ]; then
    printf "${RED}[ERROR] Invalid selection${RESET}\n"
    exit 1
  fi

  i=1
  for f in "$@"; do
    if [ "$i" -eq "$SELECTION" ]; then
      CORE_FILE="$f"
      break
    fi
    i=$((i + 1))
  done
fi

# validate core file and binary exist before launching gdb
if [ ! -f "$CORE_FILE" ]; then
  printf "${RED}[ERROR] Core file not found: $CORE_FILE${RESET}\n"
  exit 1
fi

if [ ! -f "$BINARY" ]; then
  printf "${RED}[ERROR] Binary not found: $BINARY${RESET}\n"
  exit 1
fi


printf "${GREEN}[INFO] Binary : $BINARY${RESET}\n"
printf "${GREEN}[INFO] Core   : $CORE_FILE${RESET}\n"

LIB_DIR=$(realpath "$PWD/../../lib")

printf "${GREEN}[INFO] Lib dir : $LIB_DIR${RESET}\n"

export LD_LIBRARY_PATH=$LIB_DIR

gdb \
  -ex "set pagination off" \
  -ex "set solib-search-path $LIB_DIR" \
  "$BINARY" "$CORE_FILE"
)