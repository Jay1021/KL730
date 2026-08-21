SOURCE_TYPE=1   # 0: file, 1: folder

YUV_SOURCE_PATH="./"
JPG_OUTPUT_PATH="./"

if [ $SOURCE_TYPE -eq 0 ]; then
  ffmpeg -s 1920x1088 -pix_fmt yuv420p -i input.yuv -frames:v 1 output.jpg
else
  for f in "$YUV_SOURCE_PATH"/*.yuv; do
    filename=$(basename "$f" .yuv)
    printf "$f > $filename"

