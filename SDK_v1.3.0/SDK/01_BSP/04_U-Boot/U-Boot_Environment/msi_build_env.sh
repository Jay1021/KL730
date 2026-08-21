#!/bin/bash
#
# MSI U-Boot environment build script for KL730.
# Scans for available env text files, prompts user to select one,
# compiles it with mkenvimage, and prints a build summary.
#
# Usage (from inside U-Boot_Environment directory):
#   ./msi_build_env.sh
#
# Flow:
#   1. Scan    — find all uboot-env-*.txt files in subdirectories
#   2. Select  — prompt user to choose which env to build
#   3. Build   — mkenvimage -s 0x10000 → <name>.env
#   4. Copy    — place output .env in this directory
#   5. Summary — print build info + write build_info.txt

set -e

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
MKENVIMAGE="${SCRIPT_DIR}/../U-Boot/tools/prebuilt/mkenvimage"
ENV_SIZE="0x10000"

# --- Title ---
echo ""
echo "╔══════════════════════════════════════════════╗"
echo "║         MSI KL730 U-Boot Env Build           ║"
echo "╚══════════════════════════════════════════════╝"
echo ""

# --- Check mkenvimage ---
if [ ! -f "$MKENVIMAGE" ]; then
    echo "[X] mkenvimage not found at: $MKENVIMAGE"
    echo "    Expected at: $MKENVIMAGE"
    exit 1
fi

# --- Scan for env text files ---
mapfile -t txt_files < <(find "$SCRIPT_DIR" -mindepth 2 -name "uboot_env_*.txt" | sort)

if [ ${#txt_files[@]} -eq 0 ]; then
    echo "[X] No uboot-env-*.txt files found in subdirectories."
    exit 1
fi

echo "Available environments:"
echo ""
for i in "${!txt_files[@]}"; do
    rel="${txt_files[$i]#$SCRIPT_DIR/}"
    printf "  [%d] %s\n" "$((i + 1))" "$rel"
done
echo ""

# --- User selection ---
while true; do
    read -rp "Select environment [1-${#txt_files[@]}]: " choice
    if [[ "$choice" =~ ^[0-9]+$ ]] && [ "$choice" -ge 1 ] && [ "$choice" -le "${#txt_files[@]}" ]; then
        break
    fi
    echo "    Invalid choice. Please enter a number between 1 and ${#txt_files[@]}."
done

selected_txt="${txt_files[$((choice - 1))]}"
txt_base="$(basename "$selected_txt" .txt)"                    # uboot-env-msi-5t09-v20260204
env_name="${txt_base}.env"                                     # uboot-env-msi-5t09-v20260204.env
output_env="$(dirname "$selected_txt")/${env_name}"            # same dir as txt
build_date="$(date '+%Y-%m-%d %H:%M:%S')"

echo ""
echo "[*] Building: $(basename "$selected_txt")"
echo "[*] Output  : ${env_name}"
echo ""

# --- Build ---
"$MKENVIMAGE" -s "$ENV_SIZE" -o "$output_env" "$selected_txt"
chmod 777 "$output_env"

# --- Summary ---
size=$(du -sh "$output_env" 2>/dev/null | cut -f1)
md5=$(md5sum "$output_env" 2>/dev/null | cut -d' ' -f1)
info_file="$(dirname "$output_env")/build_info.txt"

{
    printf "%-14s: %s\n" "Source"     "$(basename "$selected_txt")"
    printf "%-14s: %s\n" "Output"     "$env_name"
    printf "%-14s: %s\n" "MD5"        "$md5"
    printf "%-14s: %s\n" "Build Date" "$build_date"
} > "$info_file"
chmod 777 "$info_file"

echo ""
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
echo "   U-Boot Env Build Summary"
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
printf "  %-14s: %s\n" "Source"     "$(basename "$selected_txt")"
printf "  %-14s: %s\n" "Output"     "$env_name"
printf "  %-14s: %s\n" "Size"       "$size"
printf "  %-14s: %s\n" "MD5"        "$md5"
printf "  %-14s: %s\n" "Build Date" "$build_date"
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
echo ""