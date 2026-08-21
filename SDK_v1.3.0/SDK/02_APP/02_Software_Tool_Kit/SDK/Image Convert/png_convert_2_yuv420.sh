IMAGE_SOURCE_DIR="/home/meimei/MSI_ACS/Kneron/KL730/nfs/kp_firmware/msi_update/images"
IMAGE_DESTINATION_DIR="/home/meimei/MSI_ACS/Kneron/KL730/nfs/kp_firmware/msi_update/images"

for f in "$IMAGE_SOURCE_DIR"/*.png; do
  printf "$f\n"
  filename=$(basename "$f" .png)
  ffmpeg -y -i "$f" -f rawvideo -pix_fmt yuv420p "$IMAGE_DESTINATION_DIR/${filename}.yuv"
done