#!/bin/bash
#
# MSI U-Boot bootable script image generator for KL730.
# Scans for available script text files, prompts user to select one,
# compiles it with mkimage, and prints a build summary.
#
# Usage (from inside U-Boot_Bootable_Script directory):
#   ./msi_generate_bootable_script_image.sh
#
# Flow:
#   1. Scan    — find all *.txt files in subdirectories
#   2. Select  — prompt user to choose which script to build
#   3. Build   — mkimage -T script -C none -n "BootScript" → <name>.img
#   4. Summary — print build info + write build_info.txt

set -e

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
MKIMAGE="${SCRIPT_DIR}/../U-Boot/tools/prebuilt/mkimage"

# --- Title ---
echo ""
echo "╔══════════════════════════════════════════════╗"
echo "║  MSI KL730 Generate Bootable Script Image    ║"
echo "╚══════════════════════════════════════════════╝"
echo ""

# --- Check mkimage ---
if [ ! -f "$MKIMAGE" ]; then
    echo "[X] mkimage not found at: $MKIMAGE"
    exit 1
fi

# --- Scan for script text files ---
mapfile -t txt_files < <(find "$SCRIPT_DIR" -mindepth 2 -name "*.txt" ! -name "build_info.txt" | sort)

if [ ${#txt_files[@]} -eq 0 ]; then
    echo "[X] No .txt files found in subdirectories."
    exit 1
fi

echo "Available scripts:"
echo ""
for i in "${!txt_files[@]}"; do
    rel="${txt_files[$i]#$SCRIPT_DIR/}"
    printf "  [%d] %s\n" "$((i + 1))" "$rel"
done
echo ""

# --- User selection ---
while true; do
    read -rp "Select script [1-${#txt_files[@]}]: " choice
    if [[ "$choice" =~ ^[0-9]+$ ]] && [ "$choice" -ge 1 ] && [ "$choice" -le "${#txt_files[@]}" ]; then
        break
    fi
    echo "    Invalid choice. Please enter a number between 1 and ${#txt_files[@]}."
done

selected_txt="${txt_files[$((choice - 1))]}"
txt_base="$(basename "$selected_txt" .txt)"                 # sdcard_burn_in_script
img_name="${txt_base}.img"                                  # sdcard_burn_in_script.img
output_img="$(dirname "$selected_txt")/${img_name}"         # same dir as txt
build_date="$(date '+%Y-%m-%d %H:%M:%S')"

echo ""
echo "[*] Building: $(basename "$selected_txt")"
echo "[*] Output  : ${img_name}"
echo ""

# --- Build ---
"$MKIMAGE" -T script -C none -n "BootScript" -d "$selected_txt" "$output_img"
chmod 777 "$output_img"

# --- Summary ---
size=$(du -sh "$output_img" 2>/dev/null | cut -f1)
md5=$(md5sum "$output_img" 2>/dev/null | cut -d' ' -f1)
info_file="$(dirname "$output_img")/build_info.txt"

{
    printf "%-14s: %s\n" "Source"     "$(basename "$selected_txt")"
    printf "%-14s: %s\n" "Output"     "$img_name"
    printf "%-14s: %s\n" "MD5"        "$md5"
    printf "%-14s: %s\n" "Build Date" "$build_date"
} > "$info_file"
chmod 777 "$info_file"

echo ""
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
echo "   U-Boot Bootable Script Image Summary"
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
printf "  %-14s: %s\n" "Source"     "$(basename "$selected_txt")"
printf "  %-14s: %s\n" "Output"     "$img_name"
printf "  %-14s: %s\n" "Size"       "$size"
printf "  %-14s: %s\n" "MD5"        "$md5"
printf "  %-14s: %s\n" "Build Date" "$build_date"
echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
echo ""