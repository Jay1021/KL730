#!/bin/bash
#
# Interactive DTB build script for KL730 Kernel.
# Reads dtb-y entries from arch/arm64/boot/dts/vtx/Makefile and lets
# the user choose which DTB(s) to build.
#
# Usage (from inside Kernel directory):
#   ./msi_dtbs_build.sh
#

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
DTS_MK="${SCRIPT_DIR}/arch/arm64/boot/dts/vtx/Makefile"
DTS_DIR="${SCRIPT_DIR}/arch/arm64/boot/dts/vtx"
DTB_VERSION_MK="${SCRIPT_DIR}/dtb_version.mk"

if [ ! -f "$DTS_MK" ]; then
    echo "Error: DTS Makefile not found at $DTS_MK"
    exit 1
fi

# Look up per-DTB version from dtb_version.mk
# Argument: dtb filename, e.g. "leipzig-msi-5t09.dtb"
get_dtb_version() {
    local dtb="$1"
    local key
    key="DTB_VERSION_$(echo "${dtb%.dtb}" | tr '-' '_')"
    if [ ! -f "$DTB_VERSION_MK" ]; then
        echo "unknown"
        return
    fi
    local ver
    ver=$(grep "^${key}\s*=" "$DTB_VERSION_MK" | awk '{print $3}' | head -1)
    echo "${ver:--}"
}

# Write per-DTB version into the dtsi model field before build.
# Argument: dtb filename, e.g. "leipzig-msi-5t09.dtb"
update_dtsi_model() {
    local dtb="$1"
    local ver
    ver="$(get_dtb_version "$dtb")"
    [ "$ver" = "-" ] && return  # no version configured, skip

    local dts_file="${DTS_DIR}/${dtb%.dtb}.dts"
    [ ! -f "$dts_file" ] && return  # no matching dts, skip

    # Find the first #include'd dtsi that contains a model field
    local dtsi_path=""
    while IFS= read -r inc; do
        local dtsi_name
        dtsi_name=$(echo "$inc" | sed -n 's/.*"\(.*\.dtsi\)".*/\1/p')
        [ -z "$dtsi_name" ] && continue
        local candidate="${DTS_DIR}/${dtsi_name}"
        if [ -f "$candidate" ] && grep -q 'model\s*=' "$candidate"; then
            dtsi_path="$candidate"
            break
        fi
    done < <(grep '#include.*\.dtsi' "$dts_file")

    if [ -z "$dtsi_path" ]; then
        echo "Warning: no dtsi with model field found for $dtb, skipping version update"
        return
    fi

    if grep -qE 'model[[:space:]]*=[[:space:]]*"[^"]*[[:space:]]-[[:space:]]' "$dtsi_path"; then
        # model already has " - <version>", replace the version part
        sed -i "s/\(model\s*=\s*\"[^\"]*\) - [^\"]*/\1 - ${ver}/" "$dtsi_path"
    else
        # model has no version yet, append " - <version>" before closing quote
        sed -i "s/\(model\s*=\s*\"[^\"]*\)\"/\1 - ${ver}\"/" "$dtsi_path"
    fi
    echo "Updated $(basename "$dtsi_path"): model → $ver"
}

# Parse dtb-y entries from the DTS Makefile
dtbs=()
while IFS= read -r line; do
    dtb=$(echo "$line" | sed -n 's/^dtb-y\s*+=\s*\(\S\+\)/\1/p')
    [ -n "$dtb" ] && dtbs+=("$dtb")
done < "$DTS_MK"

if [ ${#dtbs[@]} -eq 0 ]; then
    echo "Error: No dtb-y entries found in $DTS_MK"
    exit 1
fi

echo ""
echo "╔══════════════════════════════════════════════╗"
echo "║             MSI KL730 DTB Build              ║"
echo "╚══════════════════════════════════════════════╝"
echo ""
echo "========================================="
echo " Select DTB to build:"
echo "========================================="
echo "  0) All"
for i in "${!dtbs[@]}"; do
    printf "  %d) %s\n" "$((i+1))" "${dtbs[$i]}"
done
echo "========================================="
read -p "Enter number [0]: " choice
choice="${choice:-0}"

cd "$SCRIPT_DIR"

print_dtb_summary() {
    local output_dir="$1"
    local build_date="$2"
    shift 2
    local files=("$@")

    echo ""
    echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
    echo "   DTB Build Summary"
    echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
    printf "  %-14s: %s\n" "Build Date" "$build_date"
    printf "  %-14s: %s\n" "Output"     "$output_dir"
    echo "──────────────────────────────────────────────────────────────────────"
    printf "  %-38s  %-20s  %s\n" "DTB" "Version" "MD5"
    printf "  %-38s  %-20s  %s\n" "--------------------------------------" "--------------------" "--------------------------------"
    for f in "${files[@]}"; do
        [ -f "$f" ] || continue
        local fname ver md5
        fname="$(basename "$f")"
        ver="${dtb_versions[$fname]:-$(get_dtb_version "$fname")}"
        md5=$(md5sum "$f" 2>/dev/null | cut -d' ' -f1)
        printf "  %-38s  %-20s  %s\n" "$fname" "$ver" "$md5"
    done
    echo "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━"
    echo ""
}

write_dtb_build_info() {
    local output_dir="$1"
    local build_date="$2"
    shift 2
    local files=("$@")

    local info_file="${output_dir}/dtb_build_info.txt"
    {
        printf "%-14s: %s\n" "Build Date" "$build_date"
        for f in "${files[@]}"; do
            [ -f "$f" ] || continue
            local fname ver md5
            fname="$(basename "$f")"
            ver="${dtb_versions[$fname]:-$(get_dtb_version "$fname")}"
            md5=$(md5sum "$f" 2>/dev/null | cut -d' ' -f1)
            echo ""
            printf "%-14s: %s\n" "DTB"     "$fname"
            printf "%-14s: %s\n" "Version" "$ver"
            printf "%-14s: %s\n" "MD5"     "$md5"
        done
    } > "$info_file"
}

OUTPUT_DIR="${SCRIPT_DIR}/output"
BUILD_DATE="$(date '+%Y-%m-%d %H:%M:%S')"
declare -A dtb_versions

# Remove stale DTBs from output before copying fresh ones
mkdir -p "$OUTPUT_DIR"
rm -f "$OUTPUT_DIR"/*.dtb

copy_dtb() {
    local src="$1" dtb="$2"
    local ver base versioned
    cp "$src" "$OUTPUT_DIR/" || return 1
    copied+=("${OUTPUT_DIR}/${dtb}")
    ver="$(get_dtb_version "$dtb")"
    dtb_versions["${dtb}"]="$ver"
    if [ "$ver" != "-" ]; then
        base="${dtb%.dtb}"
        versioned="${base}-${ver}.dtb"
        cp "$src" "$OUTPUT_DIR/${versioned}"
        copied+=("${OUTPUT_DIR}/${versioned}")
        dtb_versions["${versioned}"]="$ver"
    fi
}

if [ "$choice" = "0" ]; then
    echo "Updating dtsi model fields..."
    for dtb in "${dtbs[@]}"; do
        update_dtsi_model "$dtb"
    done
    echo "Building all DTBs..."
    make dtbs || exit 1
    copied=()
    for dtb in "${dtbs[@]}"; do
        copy_dtb "arch/arm64/boot/dts/vtx/$dtb" "$dtb"
    done
    print_dtb_summary    "$OUTPUT_DIR" "$BUILD_DATE" "${copied[@]}"
    write_dtb_build_info "$OUTPUT_DIR" "$BUILD_DATE" "${copied[@]}"
else
    if ! [[ "$choice" =~ ^[0-9]+$ ]] || [ "$choice" -lt 1 ] || [ "$choice" -gt "${#dtbs[@]}" ]; then
        echo "Invalid choice: $choice"
        exit 1
    fi
    target="${dtbs[$((choice-1))]}"
    update_dtsi_model "$target"
    echo "Building: $target"
    make "vtx/$target" || exit 1
    copied=()
    copy_dtb "arch/arm64/boot/dts/vtx/$target" "$target"
    print_dtb_summary    "$OUTPUT_DIR" "$BUILD_DATE" "${copied[@]}"
    write_dtb_build_info "$OUTPUT_DIR" "$BUILD_DATE" "${copied[@]}"
fi