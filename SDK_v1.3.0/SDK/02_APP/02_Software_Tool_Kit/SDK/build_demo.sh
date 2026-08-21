#!/bin/bash

top=$(dirname ${BASH_SOURCE[0]})
echo -e "Please enter option (default: 1)\n[1] Complie modules and apps in sdk directory\n[2] Build demo"
read -r -p "Your choice: " build_type
if [ -z "${build_type}" ]; then
	build_type=1
fi
if [ "${build_type}" -eq 1 ]; then
	cd ${top}/sdk
	./build.sh
	if [ $? -ne 0 ]; then
		echo -e "[error] Failed to build modules and apps in sdk directory"
		exit 1
	fi
	exit 0
elif [ "${build_type}" -ne 2 ]; then
	echo -e "[error] Invalid option: ${build_type}"
	exit 1
fi
output="$top/demo_out"
echo -e "Build demo for\n[1] plus (default)\n[2] streamer\n[3] kp_firmware_host_stream"
read -r -p "Your choice: " build_type
case $build_type in
	1) ;;
	2|3) 
		read -r -p "Image sensor: " sensor
		if [ -n "$sensor" ]; then
			default_sensor=0
			echo Sensor resolution
			read -r -p "width: " width
			read -r -p "height: " height
			echo "sensor: $sensor. resolution: ${width}x${height}"
		else
			default_sensor=1
		fi
		;;
	*) build_type=1;;
esac
if [ -e "${output}" ]; then
	rm -rf ${output}
fi
if [ "${build_type}" -eq 1 ]; then #plus
	plus_dir="${top}/sdk/apps/vmf_nnm/bin/target/mnt/flash"
	if [ ! -d "${plus_dir}" ]; then
		echo -e "[error] folder not found: ${plus_dir}\nPlease execute build.sh first."
		exit 1
	fi
	mkdir -p $plus_dir/leipzig/drivers
	cp -a ${plus_dir} ${output}
	chmod 777 -R ${output}/etc
elif [ "${build_type}" -eq 2 ]; then #streamer
	mkdir -p ${output}/leipzig/drivers
	mkdir -p ${output}/leipzig/lib
	mkdir -p ${output}/etc
	if [ ! -d "${top}/sdk/vtcs_root_leipzig/lib" ]; then
		echo "[error] folder not found: $top/sdk/vtcs_root_leipzig/lib"
		exit 1
	elif [ ! -d "${top}/sdk/apps/bin" ]; then
		echo -e "[error] folder not found: ${top}/sdk/apps/bin\nPlease execute build.sh first."
		exit 1
	fi
	cp -a sdk/vtcs_root_leipzig/lib/lib*.so* ${output}/leipzig/lib/ > /dev/null 2>&1
	cp -a sdk/modules/lib/lib*.so* demo_out/leipzig/lib/ > /dev/null 2>&1
	cp -a sdk/apps/bin/streamer* ${output}/leipzig/ > /dev/null 2>&1
	cp -a sdk/apps/streamer/*.dat ${output}/leipzig/ > /dev/null 2>&1
	cp -a sdk/apps/streamer/*.ini ${output}/leipzig/ > /dev/null 2>&1
	cp -a sdk/apps/bin/rtsps ${output}/leipzig/ > /dev/null 2>&1
	cp -a sdk/apps/soft/rtsps/*.ini ${output}/leipzig/ > /dev/null 2>&1
	if [ ${default_sensor} -eq 0 ]; then
		drivers="${sensor^^}"
		if [ -d "${top}/Resource" ]; then
			cp -a ${top}/Resource  ${output}/leipzig/
		fi
		conf="${output}/leipzig/stream.ini"
		sed -i "/sensor_cfg0/{s#ov5658_2560x1920_ch0.cfg#./Resource/VIC/0/${sensor,,}_${width}x${height}_ch0.cfg#g}" ${conf}
		sed -i "/autoscene_config/{s#autoscene_conf.cfg#./Resource/AutoScene/autoscene_conf.cfg#g}" ${conf}
		sed -i "/stream_count/{s#3#1#g}" ${conf}
		sed -i "/\[stream0\]/{n;n;s#1280#${width}#g}" ${conf}
		sed -i "/\[stream0\]/{n;n;n;s#720#${height}#g}" ${conf}
		sed -i "/\[stream0\]/{n;n;n;n;n;s#2000000#$((${width} * ${height} / 2 + ${width} * ${height}))#g}" ${conf}
		cat  <<- eof > ${output}/leipzig/drivers/sensor.sh
		#!/bin/sh -x
		(
		cd \$(dirname \$(realpath \$0))
		insmod vpl_vic2.ko gdwSignalWaitTime=4000 gdwImgLen=32 gdwImgDepth=120
		insmod ${sensor^^}.ko
		)
		eof
		chmod 755 ${output}/leipzig/drivers/sensor.sh
	fi
	cat  <<- 'eof' > ${output}/leipzig/start.sh
	#!/bin/sh -ex
	(
	cd $(dirname $(realpath $0))
	
	mkdir -p /tmp/venc/c0/
	mkdir -p /tmp/aenc/c0/
	mkdir -p /tmp/playback/c0/
	mkdir -p /tmp/twoway/c0/
	mkdir -p /tmp/sr/c0/
	
	export LD_LIBRARY_PATH=$PWD/lib
	./rtsps -c stream_server_config.ini &
	./streamer -D
	
	)
	eof
	chmod 755 ${output}/leipzig/start.sh
	cat  <<- 'eof' > ${output}/etc/rc.local
	#!/bin/sh -ex
	(
	cd $(dirname $(realpath $0))
	../leipzig/drivers/driver.sh
	lsmod
	../leipzig/start.sh
	)
	eof
	chmod 777 ${output}/etc/rc.local
elif [ "${build_type}" -eq 3 ]; then #kp_firmware_host_stream
	mkdir -p ${output}/leipzig/drivers
	mkdir -p ${output}/leipzig/lib
	mkdir -p ${output}/etc
	if [ ! -d "${top}/sdk/vtcs_root_leipzig/lib" ]; then
		echo "[error] folder not found: $top/sdk/vtcs_root_leipzig/lib"
		exit 1
	elif [ ! -d "${top}/sdk/apps/vmf_nnm/bin" ]; then
		echo -e "[error] folder not found: ${top}/sdk/apps/vmf_nnm/bin\nPlease execute build.sh first."
		exit 1
	fi
	cp -a sdk/vtcs_root_leipzig/lib/lib*.so* ${output}/leipzig/lib/ > /dev/null 2>&1
	cp -a sdk/modules/lib/lib*.so* demo_out/leipzig/lib/ > /dev/null 2>&1
	cp -a sdk/apps/vmf_nnm/bin/kp_firmware/lib/lib*.so* ${output}/leipzig/lib/ > /dev/null 2>&1
	cp -a sdk/apps/bin/rtsps ${output}/leipzig/ > /dev/null 2>&1
	cp -a sdk/apps/soft/rtsps/*.ini ${output}/leipzig/ > /dev/null 2>&1
	cp -a sdk/apps/vmf_nnm/bin/kp_firmware/bin/kp_firmware_host_stream ${output}/leipzig/ > /dev/null 2>&1
	cp -a sdk/apps/vmf_nnm/bin/kp_firmware/bin/ini ${output}/leipzig/ > /dev/null 2>&1
	cp -a sdk/apps/vmf_nnm/bin/kp_firmware/bin/nef ${output}/leipzig/ > /dev/null 2>&1
	if [ ${default_sensor} -eq 0 ]; then
		drivers="${sensor^^}"
		if [ -d "${top}/Resource" ]; then
			cp -a ${top}/Resource  ${output}/leipzig/
		fi
		conf="${output}/leipzig/ini/host_stream.ini"
		sed -i "/sensor_cfg/{s#./Resource/VIC/0/ov5653_2560x1920_ch0.cfg#./Resource/VIC/0/${sensor,,}_${width}x${height}_ch0.cfg#g}" ${conf}
		sed -i "/\[stream0\]/{n;n;s#2560#${width}#g}" ${conf}
		sed -i "/\[stream0\]/{n;n;n;s#1920#${height}#g}" ${conf}
		sed -i "s#Bitrate = 2000000#Bitrate = $((${width} * ${height} / 2 + ${width} * ${height}))#g" ${conf}
		cat  <<- eof > ${output}/leipzig/drivers/sensor.sh
		#!/bin/sh -x
		(
		cd \$(dirname \$(realpath \$0))
		insmod vpl_vic2.ko gdwSignalWaitTime=4000 gdwImgLen=32 gdwImgDepth=270 gdwLMapDepth=184 gdwLMapLen=32 gdwLscWrDepth=44 gdwLscWrLen=8
		insmod ${sensor^^}.ko
		)
		eof
		chmod 755 ${output}/leipzig/drivers/sensor.sh
	fi
	cat  <<- 'eof' > ${output}/leipzig/start.sh
	#!/bin/sh -ex
	(
	cd $(dirname $(realpath $0))
	
	mkdir -p /tmp/venc/c0/
	mkdir -p /tmp/aenc/c0/
	mkdir -p /tmp/playback/c0/
	mkdir -p /tmp/twoway/c0/
	mkdir -p /tmp/sr/c0/
	
	export LD_LIBRARY_PATH=$PWD/lib
	./rtsps -c stream_server_config.ini &
	./kp_firmware_host_stream &
	
	)
	eof
	chmod 755 ${output}/leipzig/start.sh
	cat  <<- 'eof' > ${output}/etc/rc.local
	#!/bin/sh -ex
	(
	cd $(dirname $(realpath $0))
	../leipzig/drivers/driver.sh
	lsmod
	../leipzig/start.sh
	)
	eof
	chmod 755 ${output}/etc/rc.local
fi
cp -a script/leipzig/drivers/*.sh ${output}/leipzig/drivers/
drivers="vpl_edmc vpl_dmac vpl_vic2 vma_ifpe2 vma_ispe2 vma_jdbe vma_jebe vma_rs2 cdce xrp xrp_hw_leipzig umdevxs_k ${drivers}"
for driver in ${drivers}; do
        latest_file=$(ls ${top}/drivers/${driver}_v*.ko | sort -t '_' -k2,2V | tail -n 1)
	if [ -z ${latest_file} ]; then
		continue
	fi
        cp ${latest_file} ${output}/leipzig/drivers || { echo "[error] copy driver failed: $driver";exit 1; }
        ln -s $(basename ${latest_file}) ${output}/leipzig/drivers/${driver}.ko
done
cat  <<- 'eof' > ${output}/leipzig/drivers/driver.sh
#!/bin/sh -xe
( 
cd $(dirname $(realpath $0))
insmod vpl_edmc.ko
insmod vpl_dmac.ko
insmod vma_ifpe2.ko
insmod vma_ispe2.ko
insmod vma_jdbe.ko
insmod vma_jebe.ko
insmod vma_rs2.ko
./sensor.sh
./cdce.sh
./scrt.sh
./xrp.sh
)
eof
chmod 755 ${output}/leipzig/drivers/driver.sh
echo -e "[Output] ${output}"
