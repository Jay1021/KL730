#!/bin/bash
# Creates update.tar from a source directory.
# The tar is extracted on device via: tar -xf /mnt/sd/msi/update.tar -C /mnt/flash
# so the source directory should mirror the layout under /mnt/flash (e.g. etc/, leipzig/).

usage() {
    echo "Usage: $0 -s <source_dir> [-o <output_dir>]"
    echo ""
    echo "  -s <source_dir>   Directory whose contents will be packed into update.tar"
    echo "  -o <output_dir>   Output directory for update.tar (default: current directory)"
    echo "  -h                Show this help message"
    echo ""
    echo "Example:"
    echo "  $0 -s ./my_firmware/ -o /tmp"
    exit 1
}

SOURCE_DIR=""
OUTPUT_DIR="."

while getopts "s:o:h" opt; do
    case "$opt" in
        s) SOURCE_DIR="$OPTARG" ;;
        o) OUTPUT_DIR="$OPTARG" ;;
        h) usage ;;
        *) usage ;;
    esac
done

if [ -z "$SOURCE_DIR" ]; then
    echo "Error: -s <source_dir> is required."
    echo ""
    usage
fi

if [ ! -d "$SOURCE_DIR" ]; then
    echo "Error: source directory '$SOURCE_DIR' does not exist."
    exit 1
fi

if [ ! -d "$OUTPUT_DIR" ]; then
    echo "Error: output directory '$OUTPUT_DIR' does not exist."
    exit 1
fi

OUTPUT_PATH="$(realpath "$OUTPUT_DIR")/update.tar"

if [ -f "$OUTPUT_PATH" ]; then
    echo "Warning: '$OUTPUT_PATH' already exists and will be overwritten."
fi

echo "Creating update.tar..."
echo "  Source : $(realpath "$SOURCE_DIR")"
echo "  Output : $OUTPUT_PATH"

find "$SOURCE_DIR" -maxdepth 1 -mindepth 1 -printf '%f\n' | \
    tar -cf "$OUTPUT_PATH" -C "$SOURCE_DIR" --files-from=-

if [ $? -ne 0 ]; then
    echo "Error: failed to create update.tar."
    exit 1
fi

SIZE=$(du -sh "$OUTPUT_PATH" | cut -f1)
echo "Done: $OUTPUT_PATH ($SIZE)"

MD5_PATH="$(realpath "$OUTPUT_DIR")/md5.txt"
md5sum "$OUTPUT_PATH" | awk '{print $1}' > "$MD5_PATH"
echo "MD5 : $MD5_PATH ($(cat "$MD5_PATH"))"