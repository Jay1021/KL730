#!/bin/bash -eEx

pushd "$(dirname "${BASH_SOURCE[0]}")" >/dev/null

BLD=build

ARGS=(
	-H.
	-B$BLD
	-DVTCS_ROOT=$PWD/vtcs_root_leipzig
)

ARCH=$(uname -m)

if [[ $ARCH == x86_64 ]]; then
	export TOOLSDIR=${TOOLSDIR:-/opt/vtcs_toolchain/leipzig/usr/bin}
	ARGS+=(-DCMAKE_TOOLCHAIN_FILE=${TOOLSDIR}/../share/buildroot/toolchainfile.cmake)
fi

rm -rf $BLD 2>/dev/null

cmake ${ARGS[@]}
cmake --build $BLD -- -j$(nproc)


cp apps/bin/live_vdisp /home/meimei/MSI_ACS/Kneron/KL730/nfs/example/live_vdisp/
cp apps/bin/venc_multi_ch /home/meimei/MSI_ACS/Kneron/KL730/nfs/example/venc_multi_ch/venc_multi_ch
cp apps/bin/resize_test /home/meimei/MSI_ACS/Kneron/KL730/nfs/example/resize_test/
cp apps/bin/isp_rotate /home/meimei/MSI_ACS/Kneron/KL730/nfs/example/isp_rotate/
cp apps/bin/bgra8888_dma_2d /home/meimei/MSI_ACS/Kneron/KL730/nfs/example/bgra8888_dma_2d/
cp apps/bin/key_event /home/meimei/MSI_ACS/Kneron/KL730/nfs/example/key_event/
cp apps/bin/vrec /home/meimei/MSI_ACS/Kneron/KL730/nfs/example/vrec/
cp apps/bin/dma_voc /home/meimei/MSI_ACS/Kneron/KL730/nfs/example/dma_voc/


cd apps/vmf_nnm/
./build.sh
