## MSI Common Utils
### DMA Utils
[dma_utils.h](./include/dma_utils.h)

#### Function
| Function Name            | Return                | 
|--------------------------|-----------------------|
| init_dma                 | VMF_DMA_HANDLE_T*     |
| release_dma              | int                   |
| create_dma_2d_descriptor | VMF_DMA_DESCRIPTOR_T* |
| destroy_dma_descriptor   | int                   |
| dma_2d_copy              | int                   |


&nbsp;
### FEC Utils
[fec_utils.h](./include/fec_utils.h)

#### Function
| Function Name      | Return | 
|--------------------|--------|
| fecMethodIntToStr  | char*  |
| fecModeIntToStr    | char*  |
| fecAppTypeIntToStr | char*  |


&nbsp;
### File Utils
[file_utils.h](./include/file_utils.h)

#### Function
| Function Name | Return | 
|---------------|--------|
| file_exists   | int    |


&nbsp;
### ISP Utils
[isp_utils.h](./include/isp_utils.h)

#### Function
| Function Name                   | Return | 
|---------------------------------|--------|
| draw_isp_privacy_mask_box       | int    |
| release_isp_privacy_mask_buffer | void   |


&nbsp;
### NNM Model Utils
[nnm_model_utils.h](./include/nnm_model_utils.h)

#### Function
| Function Name                  | Return | 
|--------------------------------|--------|
| init_nnm_fifo_queue_manager    | int    | 
| destroy_nnm_fifo_queue_manager | void   |
| wakeup_nnm_fifo_queue_manager  | int    |
| init_model_inference_app       | int    |
| destroy_model_inference_app    | void   |
| load_model                     | int    |
| destroy_model                  | void   | 


&nbsp;
### SSM Reader Utils
[ssm_reader_utils.h](./include/ssm_reader_utils.h)

#### Function
| Function Name       | Return        | 
|---------------------|---------------|
| init_ssm_reader     | ssm_handle_t* |
| release_ssm_reader  | int           |


&nbsp;
### Time Utils
[time_utils.h](./include/time_utils.h)

#### Function
| Function Name       | Return | 
|---------------------|--------|
| getTimeMillisecond  | long   |


&nbsp;
### Video Encoder Utils
[video_encoder_utils.h](./include/video_encoder_utils.h)

#### Function
| Function Name         | Return             | 
|-----------------------|--------------------|
| init_video_encoder    | VMF_VENC_HANDLE_T* |
| release_video_encoder | void               |
| init_output_srb       | int                |


&nbsp;
### Video Source Utils
[video_source_utils.h](./include/video_source_utils.h)

#### Function
| Function Name        | Return | 
|----------------------|--------|
| init_video_source    | int    |
| release_video_source | int    |
| init_bind            | int    |
| release_bind         | void   |


&nbsp;
### BGRA8888 Utils
[bgra8888_utils.h](./include/bgra8888_utils.h)

#### Function
| Function Name                          | Return |
|----------------------------------------|--------|
| load_bgra8888_image                    | void*  |
| create_bgra8888                        | char*  |
| paste_bgra8888_dma                     | int    |
| paste_bgra8888                         | void   |
| blend_bgra8888                         | void   |
| draw_diagonal_line_on_bgra8888_image   | void   |
| bgra8888_image_rotate_90               | void   |


&nbsp;
### Buffer Utils
[buffer_utils.h](./include/buffer_utils.h)

#### Function
| Function Name     | Return |
|-------------------|--------|
| create_vmf_buffer | void*  |


&nbsp;
### Dataset COCO80
[dataset_coco80.h](./include/dataset_coco80.h)

#### Enum
- DATASET_COCO_80_CLASS (80 class labels: `COCO80_PERSON` ~ `COCO80_TOOTHBRUSH`)


&nbsp;
### IFP Utils
[ifp_utils.h](./include/ifp_utils.h)

#### Function
| Function Name  | Return |
|----------------|--------|
| set_ifp_mirror | int    |


&nbsp;
### LED Utils
[led_utils.h](./include/led_utils.h)

#### Function
| Function Name      | Return |
|--------------------|--------|
| set_led_brightness | int    |
| get_led_brightness | int    |


&nbsp;
### Light Sensor Utils
[light_sensor_utils.h](./include/light_sensor_utils.h)

#### Function
| Function Name   | Return |
|-----------------|--------|
| get_light_value | int    |


&nbsp;
### Location Utils
[location_utils.h](./include/location_utils.h)

#### Structure
- Point (`x`, `y`)
- Box (`upperLeftPoint`, `lowerRightPoint`)

#### Function
| Function Name                    | Return |
|----------------------------------|--------|
| point_convert                    | Point  |
| box_convert                      | Box    |
| check_point_in_rect              | int    |
| check_box_intersect_rect         | int    |
| string_to_point                  | Point  |
| point_rotate_convert             | Point  |
| location_x_convert_rotate_270    | int    |
| location_y_convert_rotate_270    | int    |


&nbsp;
### Log
[log.h](./include/log.h)

#### Enum
- LOG_TYPE (`LL_NONE`, `LL_DEBUG`, `LL_INFO`, `LL_WARNING`, `LL_ERROR`, `LL_SUCCESS`, `LL_DETECT`)

#### Function
| Function Name        | Return |
|----------------------|--------|
| set_logs_level       | void   |
| print_logs           | void   |
| print_logs_and_name  | void   |
| print_msi_logs       | void   |
| force_print_msi_logs | void   |


&nbsp;
### Math Utils
[math_utils.h](./include/math_utils.h)

#### Macro
| Macro Name | Description                       |
|------------|-----------------------------------|
| MAX        | Returns the larger of two values  |
| CLAMP_MAX  | Clamps a value to a maximum limit |


&nbsp;
### MCU Utils
[mcu_utils.h](./include/mcu_utils.h)

#### Structure
- MCU_MSG_HANDLER_T (`onAdc`, `onDi1`, `onDi2`, `onDi3`, `onAcc`, `onFwVersion`)

#### Function
| Function Name          | Return |
|------------------------|--------|
| mcu_open               | int    |
| mcu_close              | void   |
| mcu_read_line          | int    |
| mcu_read_line_timeout  | int    |
| mcu_process_line       | void   |
| mcu_request_fw_version | void   |
| mcu_shutdown           | void   |


&nbsp;
### Memory Utils
[memory_utils.h](./include/memory_utils.h)

#### Structure
- MEMORY_INFO (`totalMemory`, `freeMemory`, `buffers`, `cached`, `totalCam`, `freeCam`)

#### Function
| Function Name              | Return      |
|----------------------------|-------------|
| get_memory_info            | MEMORY_INFO |
| print_memory_info          | void        |
| print_memory_info_one_line | void        |


&nbsp;
### Play WAV Utils
[play_wav_utils.h](./include/play_wav_utils.h)

#### Function
| Function Name        | Return |
|----------------------|--------|
| play_wav             | int    |
| play_wav_with_thread | void   |
| set_volume_percentage| int    |
| get_volume           | void   |
| get_volume_percentage| int    |
| get_volume_value     | int    |


&nbsp;
### Resize Utils
[resize_utils.h](./include/resize_utils.h)

#### Function
| Function Name         | Return          |
|-----------------------|-----------------|
| init_resize_handle    | VMF_RS_HANDLE_T*|
| release_resize_handle | int             |
| resize_yuv_return_new | void*           |
| resize_yuv            | void            |


&nbsp;
### SCM Reader Utils
[scm_reader_utils.h](./include/scm_reader_utils.h)

#### Function
| Function Name      | Return               |
|--------------------|----------------------|
| init_scm_reader    | SCM_READER_HANDLE_T* |
| release_scm_reader | int                  |
| get_scm_buffer     | int                  |
| release_scm_buffer | int                  |
| send_scm_event     | int                  |
| wakeup_scm_reader  | int                  |


&nbsp;
### SRB Reader Utils
[srb_reader_utils.h](./include/srb_reader_utils.h)

#### Enum
- SRB_EVENT_TYPE_E (`SRB_EVENT_NEED_INTRA`, `SRB_EVENT_NEED_CONF`, `SRB_EVENT_BITSTREAM_START`, `SRB_EVENT_BITSTREAM_STOP`)
- SRB_GET_RESULT_E (`SRB_GET_RESULT_FAIL`, `SRB_GET_RESULT_DATA`, `SRB_GET_RESULT_CONF`)

#### Structure
- SRB_DATA_BUF_T (`pbyHdr`, `pbyPayload`)

#### Function
| Function Name         | Return               |
|-----------------------|----------------------|
| init_srb_reader       | SRB_READER_HANDLE_T* |
| release_srb_reader    | int                  |
| get_srb_buffer        | int                  |
| release_srb_buffer    | int                  |
| send_srb_event        | int                  |
| wakeup_srb_reader     | int                  |
| clear_srb_write_buffer| int                  |


&nbsp;
### String Utils
[string_utils.h](./include/string_utils.h)

#### Function
| Function Name | Return |
|---------------|--------|
| int_to_str    | char*  |


&nbsp;
### Version Utils
[version_utils.h](./include/version_utils.h)

#### Function
| Function Name              | Return |
|----------------------------|--------|
| get_kernel_version         | int    |
| get_device_tree_blob_version | int  |


&nbsp;
### Video Display VOC Utils
[video_display_voc_utils.h](./include/video_display_voc_utils.h)

#### Structure
- PIP_INFO_T (`enable`, `format`, `width`, `height`, `stride`, `startX`, `startY`)
- VOC_INFO_T (`id`, `ssmName`, `format`, `width`, `height`, `stride`, `frameMode`, `canvasWidth`, `canvasHeight`, `canvasBackgroundYUV`, `pipInfo1`, `pipInfo2`)

#### Function
| Function Name        | Return              |
|----------------------|---------------------|
| init_video_display   | VMF_VDISP_HANDLE_T* |
| release_video_display| int                 |
| stop_pip_1           | int                 |
| stop_pip_2           | int                 |


&nbsp;
### YUV Utils
[yuv_utils.h](./include/yuv_utils.h)

#### Function
| Function Name                   | Return |
|---------------------------------|--------|
| create_yuv_image                | void*  |
| crop_paste_yuv_image            | int    |
| draw_bounding_box_on_yuv_image  | void   |
| draw_diagonal_line_on_yuv_image | void   |


&nbsp;
## MSI Common Model Utils
### MSI Model Utils
[msi_model_utils.h](./models/include/msi_model_utils.h)

#### Enum
- MODEL_TYPE

| Enum Name      | Value |
|----------------|-------|
| NONE           | 0     |
| KNERON_YOLO_V5 | 1     |
| MSI_YOLO_V8_S  | 2     |

&nbsp;
#### Structure
- msi_model_result_t

| Variable Name | Type               |
|---------------|--------------------|
| class_count   | uint32_t           |
| box_count     | uint32_t           |
| boxes[]       | kp_bounding_box_t  |

&nbsp;
#### Function
| Function Name | Return     | 
|---------------|------------|
| getModelType  | MODEL_TYPE |
| inference     | int        |


&nbsp;
### Kneron YOLO v5 Model
[kneron_yolov5_model.h](./models/kneron_yolo_v5/include/kneron_yolov5_model.h)

&nbsp;
#### Function
| Function Name                 | Return | 
|-------------------------------|--------|
| inference_kneron_yolov5       | int    |
| kneron_yolov5_result_convert  | int    |


&nbsp;
### MSI YOLO v8 Model
[msi_yolo_v8_model.h](./models/msi_yolo_v8/include/msi_yolo_v8_model.h)

&nbsp;
#### Structure
- msi_yolo_v8_inference_header_t

| Variable Name   | Type                        |
|-----------------|-----------------------------|
| header_stamp    | kp_inference_header_stamp_t |
| inf_number      | uint32_t                    |
| width           | uint32_t                    |
| height          | uint32_t                    |
| channel         | uint32_t                    |
| model_id        | uint32_t                    |
| image_format    | uint32_t                    |
| model_normalize | uint32_t                    |

&nbsp;
- msi_yolo_v8_result_t

| Variable Name | Type               |
|---------------|--------------------|
| class_count   | uint32_t           |
| box_count     | uint32_t           |
| boxes[]       | kp_bounding_box_t  |

&nbsp;
- msi_yolo_v8_result_header_t

| Variable Name | Type                        |
|---------------|-----------------------------|
| header_stamp  | kp_inference_header_stamp_t |
| inf_number    | uint32_t                    |
| yolo_data     | msi_yolo_v8_result_t        |

&nbsp;
#### Function
| Function Name               | Return | 
|-----------------------------|--------|
| msi_yolo_v8_inference       | int    |
| msi_yolo_v8_result_convert  | int    |