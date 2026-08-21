//
// Created by meimei on 2025/11/26.
//

#include <string.h>

#include "include/kneron_yolov5_model.h"
#include "../../include/dma_utils.h"
#include "../../include/time_utils.h"
#include "../../log/include/log.h"

// Kneron YOLO v5
#include "kdp2_inf_app_yolo.h"

// NNM
#include "model_type.h"
#include "vmf_nnm_fifoq_manager.h"

// SSM
#include "sync_shared_memory.h"


/**
 * Kneron YOLO v5s Post Process Parameters
 */
static kp_app_yolo_post_proc_config_t post_proc_params_v5s = {
        .prob_thresh = 0.15,
        .nms_thresh = 0.5,
        .max_detection_per_class = 100,
        .anchor_row = 3,
        .anchor_col = 6,
        .stride_size = 3,
        .reserved_size = 0,
        .data = {
                // anchors[3][6]
                10, 13, 16, 30, 33, 23,
                30, 61, 62, 45, 59, 119,
                116, 90, 156, 198, 373, 326,
                // strides[3]
                8, 16, 32,
        },
};


static int initYoloParameters = 0;
/**
 * Inference Kneron YOLO v5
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
 * @return  0: Success
 *          ERROR_CODE: Fail
 */
int inference_kneron_yolov5(VMF_DMA_HANDLE_T* ptDmaHandle, VMF_DMA_DESCRIPTOR_T* ptDmaDesc,
                            SSM_HANDLE_T *inferenceSsmHandle, VMF_SSM_READER_SCHEME eImageBufMode, ssm_buffer_t* ssm_buf,
                            unsigned char* image_buffer, int imageWidth, int imageHeight, int imageYStride, unsigned int imageOffset[3],
                            int modelId, float confidenceThreshold, float nmsThreshold,
                            kp_app_yolo_result_t* result,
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

    if (!initYoloParameters) {
        initYoloParameters = 1;

        // post process config
        kdp2_ipc_app_yolo_post_proc_config_t* app_yolo_post_proc_config = (kdp2_ipc_app_yolo_post_proc_config_t *) buf_addr;

        kp_inference_header_stamp_t* header_stamp = &app_yolo_post_proc_config->header_stamp;
        header_stamp->magic_type = KDP2_MAGIC_TYPE_INFERENCE;
        header_stamp->total_size = sizeof(kdp2_ipc_app_yolo_post_proc_config_t);
        header_stamp->total_image = 1;
        header_stamp->image_index = 1;
        header_stamp->job_id = KDP2_JOB_ID_APP_YOLO_CONFIG_POST_PROC;

        app_yolo_post_proc_config->model_id = modelId;
        app_yolo_post_proc_config->param_size = sizeof(kp_app_yolo_post_proc_config_t);
        app_yolo_post_proc_config->set_or_get = 1;

        switch (modelId) {
            case KNERON_YOLOV5S_COCO80_640_640_3:
            case KNERON_YOLOV5S_PersonBottleChairPottedplant4_288_640_3:
            case KNERON_YOLOV5S_PersonBicycleCarMotorcycleBusTruckCatDog8_256_480_3:
                post_proc_params_v5s.prob_thresh = confidenceThreshold;
                post_proc_params_v5s.nms_thresh = nmsThreshold;
                memcpy((void *)app_yolo_post_proc_config->param_data, (void *)&post_proc_params_v5s, sizeof(kp_app_yolo_post_proc_config_t));
                break;

            default:
                print_logs(LL_ERROR, true, "[%s] Model ID: %d, cannot find matched post-process! \n", __FUNCTION__, modelId);
                break;
        }
        goto RETURN;
    }

    /*************************************/
    /**            Inference            **/
    /*************************************/
    kdp2_ipc_app_yolo_inf_header_t* app_yolo_header = (kdp2_ipc_app_yolo_inf_header_t *) buf_addr;

    kp_inference_header_stamp_t* header_stamp = &app_yolo_header->header_stamp;
    header_stamp->magic_type = KDP2_MAGIC_TYPE_INFERENCE;
    header_stamp->total_size = sizeof(kdp2_ipc_app_yolo_inf_header_t) + (uint32_t) (imageWidth * imageHeight * 1.5);
    header_stamp->total_image = 1;
    header_stamp->image_index = 1;
    header_stamp->job_id = KDP2_INF_ID_APP_YOLO;

    app_yolo_header->inf_number = 1;
    app_yolo_header->model_id = modelId;
    app_yolo_header->width = imageWidth;
    app_yolo_header->height = imageHeight;
    app_yolo_header->image_format = KP_IMAGE_FORMAT_YUV420;
    app_yolo_header->model_normalize = KP_NORMALIZE_KNERON;//KP_NORMALIZE_DISABLE;

    // copy image buffer to npu inference buffer
    ret = dma_2d_copy(ptDmaHandle, ptDmaDesc,
                      (void*) image_buffer, imageWidth, imageHeight, imageYStride, imageOffset,
                      (void *) (buf_addr + sizeof(kdp2_ipc_app_yolo_inf_header_t)));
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

    kdp2_ipc_app_yolo_result_t* app_yolo_result = (kdp2_ipc_app_yolo_result_t*) header_stamp;
    kp_app_yolo_result_t* yolo_data = &app_yolo_result->yolo_data;
    *result = *yolo_data;   // copy yolo_data to result

    /****************************/
    /*****     Debug Log    *****/
    /****************************/
    if (verbose) {
        print_logs(LL_DEBUG, true, "[%s] Kenron YOLO v5 Detect Result\n", __FUNCTION__);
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
 * Kneron YOLO v5 result convert
 *
 * @param resultData
 * @param originalWidth
 * @param originalHeight
 * @param inferenceWidth
 * @param inferenceHeight
 */
void kneron_yolov5_result_convert(kp_app_yolo_result_t* resultData,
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