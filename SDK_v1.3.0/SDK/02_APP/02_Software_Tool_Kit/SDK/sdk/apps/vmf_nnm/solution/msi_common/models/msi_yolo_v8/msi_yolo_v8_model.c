//
// Created by meimei on 2025/11/28.
//

#include <string.h>

#include "include/msi_yolo_v8_model.h"
#include "../../include/dma_utils.h"
#include "../../include/time_utils.h"
#include "../../log/include/log.h"
#include "include/msi_yolo_v8_post_process.h"

#include "../../../app_flow/include/yolov8_model.h"
#include "demo_customize_inf_single_model.h"
#include "user_post_process_yolov8.h"

// NNM
#include "model_type.h"
#include "vmf_nnm_fifoq_manager.h"
#include "vmf_nnm_inference_app.h"

// SSM
#include "sync_shared_memory.h"


/**
 * MSI YOLO v8 Post Process Config
 */
static msi_yolo_v8_post_process_config_t msiYoloV8PostProcessConfig = {
        .prob_thresh                = 0.5,
        .nms_thresh                 = 0.5,
        .max_detection              = MSI_YOLO_V8_BOX_MAX,
        .max_detection_per_class    = MSI_YOLO_V8_BOX_MAX,
        .nms_mode                   = EX_NMS_MODE_SINGLE_CLASS,
        .head_num                   = 3,
        .strides                    = {8, 16, 32},
};

/**
 * MSI YOLO v8 detect
 *
 * @param job_id
 * @param num_input_buf
 * @param inf_input_buf_list
 */
void msi_yolo_v8_detect(int job_id, int num_input_buf, void **inf_input_buf_list) {
    if (num_input_buf != 1) {
        VMF_NNM_Fifoq_Manager_Status_Code_Enqueue(job_id, KP_FW_WRONG_INPUT_BUFFER_COUNT_110);
        return;
    }

    int result_buf_size;
    uintptr_t inf_result_buf;
    uintptr_t inf_result_phy_addr;

    // get a buffer from output free queue
    int ret = VMF_NNM_Fifoq_Manager_Result_Get_Free_Buffer(&inf_result_buf, &inf_result_phy_addr, &result_buf_size, -1);
    if (ret != KP_SUCCESS) {
        print_logs(LL_ERROR, true, "[%s] Get result free buffer failed\n", __FUNCTION__);
        return;
    }

    msi_yolo_v8_inference_header_t* input_header = (msi_yolo_v8_inference_header_t*) inf_input_buf_list[0];
    msi_yolo_v8_result_header_t* output_header = (msi_yolo_v8_result_header_t*) inf_result_buf;

    // config image preprocessing and model settings
    VMF_NNM_INFERENCE_APP_CONFIG_T inf_config;
    memset(&inf_config, 0, sizeof(VMF_NNM_INFERENCE_APP_CONFIG_T)); // for safety let default 'bool' to 'false'

    // image buffer address should be just after the header
    inf_config.num_image                    = 1;
    inf_config.image_list[0].image_buf      = (void *)((uintptr_t)input_header + sizeof(msi_yolo_v8_inference_header_t));
    inf_config.image_list[0].image_width    = input_header->width;
    inf_config.image_list[0].image_height   = input_header->height;
    inf_config.image_list[0].image_channel  = 3;                                        // assume RGB565
    inf_config.image_list[0].image_format   = KP_IMAGE_FORMAT_YUV420;                   // assume RGB565
    inf_config.image_list[0].image_norm     = KP_NORMALIZE_YOLO;                        // this depends on model
    inf_config.image_list[0].image_resize   = KP_RESIZE_ENABLE;                         // enable resize
    inf_config.image_list[0].image_padding  = KP_PADDING_CORNER;                        // enable padding on corner
    inf_config.model_id                     = MSI_YOLO_V8_MODEL_ID;                     // this depends on model

    // setting pre/post-proc configuration
    inf_config.pre_proc_config              = NULL;
    inf_config.post_proc_config             = (void *)&msiYoloV8PostProcessConfig;
    inf_config.post_proc_func               = msi_yolo_v8_int8_post_process;

    // set up pd result output buffer for ncpu/npu
    inf_config.ncpu_result_buf              = (void *)&(output_header->yolo_data);

    // run preprocessing and inference, trigger ncpu/npu to do the work
    // if enable_parallel=true (works only for single model), result callback is needed
    // however if inference error then no callback will be invoked
    int inf_status = VMF_NNM_Inference_App_Execute(&inf_config);

    // header_stamp is a must to correctly transfer result data back to host SW
    output_header->header_stamp.magic_type  = KDP2_MAGIC_TYPE_INFERENCE;
    output_header->header_stamp.total_size  = sizeof(msi_yolo_v8_result_t);
    output_header->header_stamp.job_id      = job_id;
    output_header->header_stamp.status_code = inf_status;
    output_header->inf_number               = input_header->inf_number;

    // send output result buffer back to host SW
    VMF_NNM_Fifoq_Manager_Result_Enqueue(inf_result_buf, inf_result_phy_addr, result_buf_size, -1, false);
}

/**
 * MSI YOLO v8 inference
 *
 * @param ptDmaHandle
 * @param ptDmaDesc
 * @param inferenceSsmHandle
 * @param eImageBufMode
 * @param ssm_buf
 * @param image_buffer
 * @param imageWidth
 * @param imageHeight
 * @param imageYStride
 * @param imageOffset
 * @param modelId
 * @param confidenceThreshold
 * @param nmsThreshold
 * @param result
 * @param verbose
 *
 * @return [int]  0: Success
 *               Other error code (KP_API_RETURN_CODE): Fail
 */
int msi_yolo_v8_inference(VMF_DMA_HANDLE_T* ptDmaHandle, VMF_DMA_DESCRIPTOR_T* ptDmaDesc,
                          SSM_HANDLE_T *inferenceSsmHandle, VMF_SSM_READER_SCHEME eImageBufMode, ssm_buffer_t* ssm_buf,
                          unsigned char* image_buffer, int imageWidth, int imageHeight, int imageYStride, unsigned int imageOffset[3],
                          int modelId, float confidenceThreshold, float nmsThreshold,
                          msi_yolo_v8_result_t* result,
                          int verbose) {
    long startTime = getTimeMillisecond();
    int ret = KP_SUCCESS;

    int buf_size = 0;
    uintptr_t buf_addr = 0;
    uintptr_t phy_buf_addr = 0;
    bool enable_inf_droppable = false;

    // fifo queue manager get fifo queue allocated
    if(!VMF_NNM_Fifoq_Manager_Get_Fifoq_Allocated()) {
        print_logs(LL_ERROR, true, "[%s] NNM fifo queue manager get allocated [VMF_NNM_Fifoq_Manager_Get_Fifoq_Allocated] failed (%d)!!!\n", __FUNCTION__, ret);
        ret = KP_FW_INFERENCE_ERROR_101;
        goto RETURN;
    }

    // get a buffer from input data queue
    ret = VMF_NNM_Fifoq_Manager_Image_Get_Free_Buffer(&buf_addr,
                                                      &phy_buf_addr,
                                                      &buf_size,
                                                      -1,
                                                      enable_inf_droppable);
    if (ret != KP_SUCCESS) {
        print_logs(LL_ERROR, true, "[%s] NNM fifo queue manager image get free buffer [VMF_NNM_Fifoq_Manager_Image_Get_Free_Buffer] failed (%d)!!!\n", __FUNCTION__, ret);
        goto RETURN;
    }

    // get newest buffer by ssm reader
    SSM_Reader_ReturnReceiveNewestBuff(inferenceSsmHandle, ssm_buf, eImageBufMode);
    if (!ssm_buf->buffer) {
        print_logs(LL_ERROR, true, "[%s] Get newest buffer by ssm buffer [SSM_Reader_ReturnReceiveNewestBuff] failed.\n", __FUNCTION__);
        ret = KP_FW_INFERENCE_ERROR_101;
        goto RETURN;
    }

    /*************************************/
    /**         Set Post Process        **/
    /*************************************/
    msi_yolo_v8_post_process_header_t* postProcessHeader = (msi_yolo_v8_post_process_header_t *) buf_addr;
    postProcessHeader->param_size = sizeof(msi_yolo_v8_post_process_header_t);
    postProcessHeader->set_or_get = 1;
    msiYoloV8PostProcessConfig.prob_thresh = confidenceThreshold;
    msiYoloV8PostProcessConfig.nms_thresh = nmsThreshold;
    memcpy((void *)postProcessHeader->param_data, (void *)&msiYoloV8PostProcessConfig, sizeof(msi_yolo_v8_post_process_config_t));


    /*************************************/
    /**            Inference            **/
    /*************************************/
    msi_yolo_v8_inference_header_t* app_yolo_header = (msi_yolo_v8_inference_header_t*) buf_addr;

    kp_inference_header_stamp_t* header_stamp = &app_yolo_header->header_stamp;
    header_stamp->magic_type = KDP2_MAGIC_TYPE_INFERENCE;
    header_stamp->total_size = sizeof(msi_yolo_v8_inference_header_t) + (uint32_t) (imageWidth * imageHeight * 1.5);
    header_stamp->total_image = 1;
    header_stamp->image_index = 0;
    header_stamp->job_id = MSI_YOLO_V8_JOB_ID;

    static int inf_number = 0;
    inf_number = inf_number+1;
    inf_number &= 65535;
    app_yolo_header->inf_number = inf_number;
    app_yolo_header->model_id = modelId;
    app_yolo_header->width = imageWidth;
    app_yolo_header->height = imageHeight;
    app_yolo_header->image_format = KP_IMAGE_FORMAT_YUV420;
    app_yolo_header->model_normalize = KP_NORMALIZE_KNERON;

    // copy image buffer to npu inference buffer
    ret = dma_2d_copy(ptDmaHandle, ptDmaDesc,
                      (void*) image_buffer, imageWidth, imageHeight, imageYStride, imageOffset,
                      (void *) (buf_addr + sizeof(msi_yolo_v8_inference_header_t)));
    if (ret) {
        print_logs(LL_ERROR, true, "[%s] Copy image buffer to NPU inference buffer failed.\n", __FUNCTION__);
        ret = KP_FW_INFERENCE_ERROR_101;
        goto RETURN;
    }

    // check buffer size
    if (header_stamp->total_size > (uint32_t) buf_size) {
        print_logs(LL_ERROR, true, "[%s] Inference image size (%d) is bigger than buffer size (%d)\n", __FUNCTION__, header_stamp->total_size, buf_size);
        ret = KP_FW_INFERENCE_ERROR_101;
        goto RETURN;
    }

    // put image buffer into data queue
    ret = VMF_NNM_Fifoq_Manager_Image_Enqueue(header_stamp->total_image,
                                              header_stamp->image_index,
                                              buf_addr,
                                              phy_buf_addr,
                                              buf_size,
                                              0,
                                              false);
    if (ret == KP_FW_FIFOQ_ACCESS_FAILED_125) {
        print_logs(LL_ERROR, true, "[%s] Put image buffer into data queue failed [VMF_NNM_Fifoq_Manager_Image_Enqueue] (%d).\n", __FUNCTION__, ret);
        goto RETURN;
    }

    /*************************************/
    /**             Result              **/
    /*************************************/
    // get result data from queue blocking wait
    ret = VMF_NNM_Fifoq_Manager_Result_Dequeue(&buf_addr, &phy_buf_addr, &buf_size, -1);
    if (ret != KP_SUCCESS) {
        print_logs(LL_ERROR, true, "[%s] Get result data from output data queue failed [VMF_NNM_Fifoq_Manager_Result_Dequeue] (%d).\n", __FUNCTION__, ret);
        goto RETURN;
    }

    // get inference result
    header_stamp = (kp_inference_header_stamp_t*) buf_addr;
    if (header_stamp->status_code != KP_SUCCESS) {
        ret = header_stamp->status_code;
        print_logs(LL_ERROR, true, "[%s] Inference result status code is failed (%d).", __FUNCTION__, ret);
        goto RETURN;
    }

    msi_yolo_v8_result_header_t* app_yolo_result = (msi_yolo_v8_result_header_t*) header_stamp;
    msi_yolo_v8_result_t* yolo_data = &app_yolo_result->yolo_data;
    *result = *yolo_data;   // copy yolo_data to result

    /****************************/
    /*****     Debug Log    *****/
    /****************************/
    if (verbose) {
        print_logs(LL_DEBUG, true, "[%s] MSI YOLO v8 Detect Result\n", __FUNCTION__);
        print_logs(LL_DEBUG, true, "[%s]  Inference number: %d\n", __FUNCTION__, app_yolo_result->inf_number);
        print_logs(LL_DEBUG, true, "[%s]  Inference time: %ld\n", __FUNCTION__, getTimeMillisecond() - startTime);
        for (uint32_t boxIndex = 0; boxIndex < result->box_count; ++boxIndex) {
            print_logs(LL_DEBUG, true, "[%s]  [%d] class: %d, box[x1, y1, x2, y2]: [%.2f, %.2f, %.2f, %.2f], score: %.2f\n",
                       __FUNCTION__, boxIndex, result->boxes[boxIndex].class_num, result->boxes[boxIndex].x1, result->boxes[boxIndex].y1,
                       result->boxes[boxIndex].x2, result->boxes[boxIndex].y2, result->boxes[boxIndex].score);
        }
    }

    // return free buf back to queue
    ret = VMF_NNM_Fifoq_Manager_Result_Put_Free_Buffer(buf_addr, phy_buf_addr, buf_size, -1);
    if (ret != KP_SUCCESS) {
        print_logs(LL_ERROR, true, "[%s] Put buffer into output free queue [VMF_NNM_Fifoq_Manager_Result_Put_Free_Buffer] failed (%d).", __FUNCTION__, ret);
    }

    RETURN:
    return ret;
}

/**
 * MSI YOLO v8 result convert
 *
 * @param resultData
 * @param originalWidth
 * @param originalHeight
 * @param inferenceWidth
 * @param inferenceHeight
 */
void msi_yolo_v8_result_convert(msi_yolo_v8_result_t* resultData,
                                int originalWidth, int originalHeight,
                                int inferenceWidth, int inferenceHeight) {
    float scaleX = (float) originalWidth / inferenceWidth;
    float scaleY = (float) originalHeight / inferenceHeight;

    for (uint32_t resultDataIndex = 0; resultDataIndex < resultData->box_count; ++resultDataIndex) {
        resultData->boxes[resultDataIndex].x1 *= scaleX;
        resultData->boxes[resultDataIndex].x2 *= scaleX;
        resultData->boxes[resultDataIndex].y1 *= scaleY;
        resultData->boxes[resultDataIndex].y2 *= scaleY;
    }
}