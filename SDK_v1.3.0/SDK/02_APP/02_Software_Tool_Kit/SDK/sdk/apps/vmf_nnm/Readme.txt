SDK: V1.0
PLUS version: V3.0.0
NEF Toolchain: V0.25.0
NNM lib version: 1.2.0.1
vmf_nnm_pre_post_proc Version: 1.2.0.0

IMPORTANT: Due to there are some major shema change in NEF Toolchain from v0.24 to v0.25 for performance tuning,
		   v0.24 is not supported any more in SDK V1.0.
If you use SDK version V1.0, please also remember to re-generate model with NPU compiler version v0.25 or use models in this SDK package.
And if you also are a PLUS user, please also update PLUS version to V3.0.0.
	
* Features:
	1. Support models that generated with NPU compiler version v0.25.
       There is a reference model in solution_host_stream/nef/yolov5_211_models_730.nef.
	2. Move Resource folder to image_sensor_cfg and use the same Resource folder for HICO and HOST_STREAM
	
* Issues:
	Fix known memleak and sta issues
    Fix host_stream that no inference result when NnmSource = 1
    Fix host_stream that streaming & draw box error when NnmSource=1.