#!/bin/bash
#
# MSI Buildroot build script for KL730.
# Wraps make target-post-image, copies versioned image, and prints build summary.
#
# Usage (from inside Buildroot directory):
#   ./msi_build.sh [make-args...]
# Examples:
#   ./msi_build.sh
#   ./msi_build.sh -j8
#
# Flow:
#   1. Build   — make target-post-image → output/images/rootfs.squashfs
#   2. Copy    — rootfs.squashfs + rootfs-<version>.squashfs → output/images/
#   3. Summary — print build info + write build_info.txt

set -e

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
VERSION_MK="${SCRIPT_DIR}/version.mk"
IMAGES_DIR="${SCRIPT_DIR}/output/images"

# Read a variable value from version.mk
read_mk_var() {
    local file="$1" var="$2"
    grep -E "^${var}[[:space:]]*=" "$file" 2>/dev/null | head -1 | sed 's/^[^=]*=[[:space:]]*//'
}

OS_NAME=$(read_mk_var "$VERSION_MK" "OS_NAME")
OS_VERSION=$(read_mk_var "$VERSION_MK" "OS_VERSION")
OS_ID=$(read_mk_var "$VERSION_MK" "OS_ID")
OS_VERSION_ID=$(read_mk_var "$VERSION_MK" "OS_VERSION_ID")
# Expand $(OS_VERSION) reference if present
OS_VERSION_ID="${OS_VERSION_ID//\$(OS_VERSION)/$OS_VERSION}"
OS_PRETTY_NAME="${OS_NAME} ${OS_VERSION}"
BUILD_DATE="$(date '+%Y-%m-%d %H:%M:%S')"

print_rootfs_summary() {
    local f size md5
    echo ""
    echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
    echo "   Buildroot Build Summary"
    echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
    printf "  %-14s: %s\n" "Name"        "$OS_NAME"
    printf "  %-14s: %s\n" "Version"     "$OS_VERSION"
    printf "  %-14s: %s\n" "ID"          "$OS_ID"
    printf "  %-14s: %s\n" "Version ID"  "$OS_VERSION_ID"
    printf "  %-14s: %s\n" "Pretty Name" "$OS_PRETTY_NAME"
    printf "  %-14s: %s\n" "Build Date"  "$BUILD_DATE"
    echo "──────────────────────────────────────────────"
    printf "  %-14s: %s\n" "Output" "$IMAGES_DIR"
    echo "  Images:"
    for f in "$IMAGES_DIR"/*; do
        [ -f "$f" ] || continue
        [ "$(basename "$f")" = "build_info.txt" ] && continue
        size=$(du -sh "$f" 2>/dev/null | cut -f1)
        md5=$(md5sum "$f" 2>/dev/null | cut -d' ' -f1)
        printf "    %-45s (%s)  MD5: %s\n" "$(basename "$f")" "$size" "$md5"
    done
    echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
    echo ""
}

write_build_info() {
    local f md5 info_file
    info_file="${IMAGES_DIR}/build_info.txt"
    {
        printf "%-12s: %s\n" "Name"        "$OS_NAME"
        printf "%-12s: %s\n" "Version"     "$OS_VERSION"
        printf "%-12s: %s\n" "ID"          "$OS_ID"
        printf "%-12s: %s\n" "Version ID"  "$OS_VERSION_ID"
        printf "%-12s: %s\n" "Pretty Name" "$OS_PRETTY_NAME"
        printf "%-12s: %s\n" "Build Date"  "$BUILD_DATE"
        for f in "$IMAGES_DIR"/*; do
            [ -f "$f" ] || continue
            [ "$(basename "$f")" = "build_info.txt" ] && continue
            md5=$(md5sum "$f" 2>/dev/null | cut -d' ' -f1)
            echo ""
            printf "%-12s: %s\n" "Images" "$(basename "$f")"
            printf "%-12s: %s\n" "MD5"    "$md5"
        done
    } > "$info_file"
}

# --- Title ---
echo ""
echo "╔══════════════════════════════════════════════╗"
echo "║          MSI KL730 Buildroot Build           ║"
echo "╚══════════════════════════════════════════════╝"
echo ""

# --- Build ---
cd "$SCRIPT_DIR"
make target-post-image "$@"

# --- Copy versioned image ---
mkdir -p "$IMAGES_DIR"
for f in "$IMAGES_DIR"/*; do
    [ -f "$f" ] || continue
    fname="$(basename "$f")"
    [ "$fname" = "build_info.txt" ] && continue
    base="${fname%.*}"
    ext="${fname##*.}"
    case "$base" in *-*) continue ;; esac
    rm -f "${IMAGES_DIR}/${base}-"*".${ext}"
    cp "$f" "${IMAGES_DIR}/${base}-${OS_VERSION}.${ext}"
done

write_build_info
print_rootfs_summary