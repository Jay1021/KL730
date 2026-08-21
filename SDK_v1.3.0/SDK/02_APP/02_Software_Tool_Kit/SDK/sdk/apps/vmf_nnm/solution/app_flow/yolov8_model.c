//
// Created by meimei on 2025/9/3.
//

#include <string.h>
#include <stdio.h>

#include "model_type.h"
#include "vmf_nnm_inference_app.h"
#include "vmf_nnm_fifoq_manager.h"

#include "yolov8_model.h"
#include "user_post_process_yolov8.h"

static ex_yolo_v8_post_proc_config_t post_proc_params_v8 = {
        .prob_thresh                = 0.1,
        .nms_thresh                 = 0.5,
        .max_detection              = YOLO_BOX_MAX,
        .max_detection_per_class    = YOLO_BOX_MAX,
        .nms_mode                   = EX_NMS_MODE_SINGLE_CLASS,
        .head_num                   = 3,
        .strides                    = {8, 16, 32},
};

/**
 * YOLO v8 model
 * @param job_id
 * @param num_input_buf
 * @param inf_input_buf_list
 */
void yolov8_model(int job_id, int num_input_buf, void **inf_input_buf_list) {
    // 'inf_input_buf' and 'inf_result_buf' are provided by kdp2 middleware
    // the content of 'inf_input_buf' is transmitted from host SW = header + image
    // 'inf_result_buf' is used to carry inference result back to host SW = header + inferernce result (from ncpu/npu)

    // now get an available free result buffer
    // normally the begin part of result buffer should contain app-defined result header
    // and the rest is for ncpu/npu inference output data

    if (1 != num_input_buf) {
        VMF_NNM_Fifoq_Manager_Status_Code_Enqueue(job_id, KP_FW_WRONG_INPUT_BUFFER_COUNT_110);
        return;
    }

    int result_buf_size;
    uintptr_t inf_result_buf;
    uintptr_t inf_result_phy_addr;

    if (KP_SUCCESS != VMF_NNM_Fifoq_Manager_Result_Get_Free_Buffer(&inf_result_buf, &inf_result_phy_addr, &result_buf_size, -1)) {
        printf("[%s] get result free buffer failed\n", __FUNCTION__);
        return;
    }

    yolo_v8_inf_single_model_header_t *input_header  = (yolo_v8_inf_single_model_header_t *)inf_input_buf_list[0];
    yolo_v8_inf_single_model_result_t *output_result = (yolo_v8_inf_single_model_result_t *)inf_result_buf;

    // config image preprocessing and model settings
    VMF_NNM_INFERENCE_APP_CONFIG_T inf_config;
    memset(&inf_config, 0, sizeof(VMF_NNM_INFERENCE_APP_CONFIG_T)); // for safety let default 'bool' to 'false'

    // image buffer address should be just after the header
    inf_config.num_image                    = 1;
    inf_config.image_list[0].image_buf      = (void *)((uintptr_t)input_header + sizeof(yolo_v8_inf_single_model_header_t));
    inf_config.image_list[0].image_width    = input_header->width;
    inf_config.image_list[0].image_height   = input_header->height;
    inf_config.image_list[0].image_channel  = 3;                                        // assume RGB565
    inf_config.image_list[0].image_format   = KP_IMAGE_FORMAT_YUV420;                   // assume RGB565
    inf_config.image_list[0].image_norm     = KP_NORMALIZE_YOLO;                      // this depends on model
    inf_config.image_list[0].image_resize   = KP_RESIZE_ENABLE;                         // enable resize
    inf_config.image_list[0].image_padding  = KP_PADDING_CORNER;                        // enable padding on corner
    inf_config.model_id                     = YOLO_V8_MODEL_ID;          // this depends on model

    // setting pre/post-proc configuration
    inf_config.pre_proc_config              = NULL;
    inf_config.post_proc_config             = (void *)&post_proc_params_v8;            // yolo post-process configurations for yolo v3 series
    inf_config.post_proc_func               = user_post_yolov8_int8;

    // set up pd result output buffer for ncpu/npu
    inf_config.ncpu_result_buf              = (void *)&(output_result->yolo_result);    // give result buffer for ncpu/npu, callback will carry it

    // run preprocessing and inference, trigger ncpu/npu to do the work
    // if enable_parallel=true (works only for single model), result callback is needed
    // however if inference error then no callback will be invoked
    int inf_status = VMF_NNM_Inference_App_Execute(&inf_config);

    // header_stamp is a must to correctly transfer result data back to host SW
    output_result->header_stamp.magic_type  = KDP2_MAGIC_TYPE_INFERENCE;
    output_result->header_stamp.total_size  = sizeof(yolo_v8_inf_single_model_result_t);
    output_result->header_stamp.job_id      = job_id;
    output_result->header_stamp.status_code = inf_status;

//    printf("output result: %d\n", output_result->yolo_result.box_count);

    // send output result buffer back to host SW
    VMF_NNM_Fifoq_Manager_Result_Enqueue(inf_result_buf, inf_result_phy_addr, result_buf_size, -1, false);
}

void yolov8_destroy() {

}