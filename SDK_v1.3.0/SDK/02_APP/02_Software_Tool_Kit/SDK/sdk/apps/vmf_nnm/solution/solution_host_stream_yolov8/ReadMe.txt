How to run kp_firmware_host_stream on EVM board
                                   |

### Reference flow

* build nnm sdk and copy to target board
  [sdk]/apps/vmf_nnm$ sh build.sh
  [sdk]/apps/vmf_nnm$ cp -r bin/target/mnt/flash/plus/ [your nfs folder for EVM board or /mnt/flash/ on EVM board]

    And if you would like ro run the NNM host examples(kp_firmware_host_stream, kp_firmware_host_no_fifoq),
  please make sure you are not in NNM companion FW mode(kp_daemon or other kp_firmware process are NOT running).
  If they are running, please remove by init flow or kill those processes.
  e.g. 
    # ps|grep kp_daemon
      215 root     /mnt/flash//plus/kp_daemon/bin/kp_daemon
      238 root     grep kp_daemon
    # kill 215
    or killall kp_daemon

* Run kp_firmware_host_stream

  # cd /mnt/flash/plus/kp_firmware/kp_firmware_0/kp_firmware/bin
  # export LD_LIBRARY_PATH=/mnt/flash/plus/kp_firmware/kp_firmware_0/kp_firmware/lib/:$LD_LIBRARY_PATH
  # ./kp_firmware_host_stream


  PS: 
  kp_firmware_host_stream need a extra sensor board(e.g. OS05a10) on EVM board.
  And please also check you insert the sensor related driver before you run kp_firmware_host_stream.
  Default sensor driver and resource config files is for OS05A10.

  # cat /mnt/flash/leipzig/drivers/driver.sh

  #!/bin/sh -xe
  insmod vpl_edmc.ko
  insmod vpl_dmac.ko
  # insmod vpl_voc2.ko
  insmod vma_ifpe2.ko
  insmod vma_ispe2.ko
  insmod vma_jdbe.ko
  insmod vma_jebe.ko
  insmod vma_rs2.ko
  ./load.sh
  ./sensor.sh
  # cat /mnt/flash/leipzig/drivers/sensor.sh
  #!/bin/sh -xe
  (
  cd $(dirname $(realpath $0))
  insmod vpl_vic2.ko gdwSignalWaitTime=4000 gsdwImgDepthOffset=60 gsdwLMapDepthOffset=60
  insmod OS05A10.ko
  )


* Basic usage:
  nef:
  ./kp_firmware_host_stream

* The reference execute host_stream flow with RTSPS 
  #!/bin/sh
  # Insert SDK drivers
  #kill kp_daemon(It's for NNM companion FW mode)
  killall kp_daemon

  #start rtsp server(Remember to copy rtsps and stream_server_config.ini)
  # 1). create corresponding folders for process command FIFOs as follows:
  mkdir -p /tmp/venc/c0/;mkdir -p /tmp/aenc/c0/;mkdir -p /tmp/playback/c0/;mkdir -p /tmp/twoway/c0/;mkdir -p /tmp/sr/c0/;
  
  # 2). add leipzig sdk lib path into LD_LIBRARY_PATH:
  #e.g. export LD_LIBRARY_PATH=[/leipzig]/lib/:$LD_LIBRARY_PATH

  # 3). copy rtsps and stream_server_config.ini
  # 4). launch rtsps
  ./rtsps -c stream_server_config.ini &

  #start host_stream
  cd /mnt/flash/plus/kp_firmware/kp_firmware_0/kp_firmware/bin/
  ./kp_firmware_host_stream -c ini/host_stream.ini&
  #And then you should be able to connect the rtsp streamming from your target board via VLC on PC:
  #e.g.
  #rtsp://[target_board_ip]/live1.sdp
  #rtsp://[target_board_ip]/live2.sdp


