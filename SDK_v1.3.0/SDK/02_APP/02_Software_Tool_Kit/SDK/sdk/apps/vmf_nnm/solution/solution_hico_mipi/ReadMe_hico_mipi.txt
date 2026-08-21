hico_mipi is a NN example that demonstrate the NN flow on EVM board with image sensor board(OS05A10) and show the inference result on host pc via PLUS

### Basic flow:
os05a10 image sensor board -> [ISP] -> YUV image -> [NPU inference] -> YUV image and inference result -> [USB] -> [HOST PC] -> show result

### Setup flow
0. build nnm sdk
   [sdk]/apps/vmf_nnm$ sh build.sh
   If build succeeded, “kp_firmware_hico.tar” will be put into {KL730_SDK_FOLDER_PATH}/apps/vmf_nnm/bin/
   
1. FW status on KL730 EVM: The boot statsu is same with USB companion mode.(Power on and boot to usb companion mode).
And remember to insert OS05A10 sensor board.

2. PLUS example: kl730_demo_hico_cam_inference
   FW via USB, the firmware you need: kp_firmware_hico.tar, please check you already put this FW in [kneron_plus]\res\firmware\KL730\ .

3. After 1. and 2. are ready, execute "kl730_demo_hico_cam_inference".
If every is ok, you will see the liveview(image source: sensor board) and inference result with OSD on HOST PC side

### Reference log on HOST PC side:
1. check EVM is online with USB companion mode

D:\[kneron_plus]\build\bin>scan_devices.exe

scanning kneron devices ...
number of Kneron devices found: 1

listing devices infomation as follows:

[0] scan_index: '0'
[0] port ID: '57'
[0] product_id: '0x732' (KL730)
[0] USB link speed: 'Super-Speed'
[0] USB port path: '1-14'
[0] kn_number: '0x 9011004'
[0] Connectable: 'True'
[0] Firmware: 'KDP2 Loader/L'

2. execute hico example
D:\[kneron_plus]\build\bin>kl730_demo_hico_cam_inference.exe
usage: ./kl730_demo_hico_cam_inference.exe

Camera: RGB
Mode: LV+INF
USB boot
connect device ... OK
upload firmware ... OK
upload model ... OK

send customized command ... OK

inference img_width = 640, img_height = 480
 Camera 0 resolution 640x480 format 112