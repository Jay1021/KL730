//
// Created by meimei on 2025/11/28.
//

#ifndef SDK_MSI_YOLOV8_MODEL_H
#define SDK_MSI_YOLOV8_MODEL_H

// DMA
#include "vector_dma.h"

// Kneron YOLO v5
#include "demo_customize_inf_single_model.h"
#include "kp_struct.h"
#include "user_utils.h"

// SSM
#include "sync_shared_memory.h"


//#define MSI_YOLO_V8_HEAD_NUM                3
#define MSI_YOLO_V8_MODEL_ID                32769
#define MSI_YOLO_V8_JOB_ID                  4000
#define MSI_YOLO_V8_BOX_MAX                 500


/****************************************************/
/**          MSI YOLO v8 Inference Header          **/
/****************************************************/
typedef struct {
    kp_inference_header_stamp_t header_stamp;

    uint32_t inf_number;
    uint32_t width;
    uint32_t height;
    uint32_t channel;
    uint32_t model_id;
    uint32_t image_format;    // kp_image_format_t
    uint32_t model_normalize; // kp_normalize_mode_t
} __attribute__((aligned(4))) msi_yolo_v8_inference_header_t;


/****************************************************/
/**               MSI YOLO v8 Result               **/
/****************************************************/
typedef struct {
    uint32_t class_count;                               // total class count
    uint32_t box_count;                                 // boxes of all classes
    kp_bounding_box_t boxes[MSI_YOLO_V8_BOX_MAX];       // box information
} __attribute__((aligned(4))) msi_yolo_v8_result_t;


/****************************************************/
/**           MSI YOLO v8 Result Header            **/
/****************************************************/
typedef struct {
    kp_inference_header_stamp_t header_stamp;

    uint32_t inf_number;
    msi_yolo_v8_result_t yolo_data;
} __attribute__((aligned(4))) msi_yolo_v8_result_header_t;


/**
 * MSI YOLO v8 detect
 *
 * @param job_id
 * @param num_input_buf
 * @param inf_input_buf_list
 */
void msi_yolo_v8_detect(int job_id, int num_input_buf, void **inf_input_buf_list);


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
                          int verbose);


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
                                int inferenceWidth, int inferenceHeight);

#endif //SDK_MSI_YOLOV8_MODEL_H
