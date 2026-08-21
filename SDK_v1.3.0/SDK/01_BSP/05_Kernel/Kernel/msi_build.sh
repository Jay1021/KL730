#!/bin/bash
#
# MSI Kernel build script for KL730.
# Prepares the output directory, runs make, copies build artifacts,
# and prints a build summary.
#
# Usage (from inside Kernel directory):
#   ./build.sh [make-args...]
# Examples:
#   ./build.sh
#   ./build.sh ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu- -j8
#
# Flow:
#   1. Build      — make → arch/arm64/boot/Image
#   2. Copy       — Image + Image-<version> → output/
#   3. Summary    — print build info + write kernel_build_info.txt
#   4. (Optional) — prompt to build DTBs via msi_dtbs_build.sh

set -e

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
KERNEL_MK="${SCRIPT_DIR}/Makefile"
OUTPUT_DIR="${SCRIPT_DIR}/output"
BOOT_DIR="${SCRIPT_DIR}/arch/arm64/boot"

# Use make itself to get the authoritative kernel version string
KERNELVERSION=$(cd "$SCRIPT_DIR" && make -s kernelversion 2>/dev/null)

get_abi_version() {
    local ver patch abi
    ver=$(grep   -E '^VERSION[[:space:]]+\?='     "$KERNEL_MK" | awk '{print $NF}' | head -1)
    patch=$(grep -E '^PATCHLEVEL[[:space:]]+\?='  "$KERNEL_MK" | awk '{print $NF}' | head -1)
    abi=$(grep   -E '^ABI[[:space:]]*='            "$KERNEL_MK" | awk '{print $NF}' | head -1)
    echo "${ver}.${patch}.0-${abi}"
}

ABI_VERSION="$(get_abi_version)"
BUILD_DATE="$(date '+%Y-%m-%d %H:%M:%S')"

print_kernel_summary() {
    local f size md5
    echo ""
    echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
    echo "   Kernel Build Summary"
    echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
    printf "  %-14s: %s\n" "Version"     "$KERNELVERSION"
    printf "  %-14s: %s\n" "ABI Version" "$ABI_VERSION"
    printf "  %-14s: %s\n" "Build Date"  "$BUILD_DATE"
    echo "──────────────────────────────────────────────"
    printf "  %-14s: %s\n" "Output" "$OUTPUT_DIR"
    echo "  Images:"
    for f in "${copied[@]}"; do
        [ -f "$f" ] || continue
        size=$(du -sh "$f" 2>/dev/null | cut -f1)
        md5=$(md5sum "$f" 2>/dev/null | cut -d' ' -f1)
        printf "    %-42s (%s)  MD5: %s\n" "$(basename "$f")" "$size" "$md5"
    done
    echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
    echo ""
}

write_kernel_build_info() {
    local f md5 info_file
    info_file="${OUTPUT_DIR}/kernel_build_info.txt"
    {
        printf "%-14s: %s\n" "Version"     "$KERNELVERSION"
        printf "%-14s: %s\n" "ABI Version" "$ABI_VERSION"
        printf "%-14s: %s\n" "Build Date"  "$BUILD_DATE"
        for f in "${copied[@]}"; do
            [ -f "$f" ] || continue
            md5=$(md5sum "$f" 2>/dev/null | cut -d' ' -f1)
            echo ""
            printf "%-14s: %s\n" "Images" "$(basename "$f")"
            printf "%-14s: %s\n" "MD5"    "$md5"
        done
    } > "$info_file"
}

# --- Title ---
echo ""
echo "╔══════════════════════════════════════════════╗"
echo "║            MSI KL730 Kernel Build            ║"
echo "╚══════════════════════════════════════════════╝"
echo ""

# --- Prepare output directory ---
rm -rf  "$OUTPUT_DIR"
mkdir -p "$OUTPUT_DIR"

# --- Build ---
cd "$SCRIPT_DIR"
make "$@"

# --- Copy images ---
copied=()
for f in "${BOOT_DIR}/Image"; do
    [ -f "$f" ] || continue
    fname="$(basename "$f")"
    base="${fname%.*}"
    ext="${fname##*.}"
    cp "$f" "$OUTPUT_DIR/"
    copied+=("${OUTPUT_DIR}/${fname}")
    if [ "$base" = "$ext" ]; then
        cp "$f" "$OUTPUT_DIR/${base}-${KERNELVERSION}"
        copied+=("${OUTPUT_DIR}/${base}-${KERNELVERSION}")
    else
        rm -f "$OUTPUT_DIR/${base}-"*".${ext}"
        cp "$f" "$OUTPUT_DIR/${base}-${KERNELVERSION}.${ext}"
        copied+=("${OUTPUT_DIR}/${base}-${KERNELVERSION}.${ext}")
    fi
done

print_kernel_summary
write_kernel_build_info

# --- Ask whether to build DTBs ---
read -r -p "Build DTBs now? [y/N]: " answer
if [[ "${answer,,}" == "y" ]]; then
    "${SCRIPT_DIR}/msi_dtbs_build.sh"
fi