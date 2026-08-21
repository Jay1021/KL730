IMAGE_SOURCE_DIR="/home/meimei/MSI_ACS/AI/E_Mirror/UI/1208"
IMAGE_DESTINATION_DIR="/home/meimei/MSI_ACS/AI/E_Mirror/UI/1208 bgra"

for f in "$IMAGE_SOURCE_DIR"/*.png; do
  printf "$f\n"
#  filename=$(basename "$f")
  filename=$(basename "$f" .png)
#  printf "$filename\n"

#  ffmpeg -y -i "$f" -vf "transpose=1" -c:v png "$IMAGE_DESTINATION_DIR/$filename"
#  ffmpeg -y -i "$f" -f rawvideo -pix_fmt bgra "$IMAGE_DESTINATION_DIR/${filename}.bgra"
  ffmpeg -y -i "$f" -vf "transpose=1" -f rawvideo -pix_fmt bgra "$IMAGE_DESTINATION_DIR/${filename}.bgra"
done