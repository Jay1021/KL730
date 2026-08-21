//
// Created by meimei on 2025/11/26.
//

#ifndef SDK_YOLOV5_MODEL_H
#define SDK_YOLOV5_MODEL_H

// DMA
#include "vector_dma.h"

// Kneron YOLO v5
#include "kdp2_inf_app_yolo.h"

// SSM
#include "sync_shared_memory.h"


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
                            int verbose);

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
                                  int inferenceWidth, int inferenceHeight);

#endif //SDK_YOLOV5_MODEL_H
