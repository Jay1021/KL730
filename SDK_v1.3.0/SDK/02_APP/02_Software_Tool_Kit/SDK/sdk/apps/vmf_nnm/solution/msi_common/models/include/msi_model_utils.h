//
// Created by meimei on 2025/12/2.
//

#ifndef SDK_MSI_MODEL_UTILS_H
#define SDK_MSI_MODEL_UTILS_H

//
#include "kp_struct.h"
#include "user_utils.h"

#include "../msi_yolo_v8/include/msi_yolo_v8_model.h"

#define MSI_MODEL_BOX_MAX                 500

/****************************************************/
/**                  MODEL TYPE                    **/
/****************************************************/
typedef enum {
    MODEL_NONE = 0,
    KNERON_YOLO_V5,
    MSI_YOLO_V8_S,
} MODEL_TYPE;


/****************************************************/
/**               MSI MODEL Result                 **/
/****************************************************/
typedef struct {
    uint32_t class_count;                               // total class count
    uint32_t box_count;                                 // boxes of all classes
    kp_bounding_box_t boxes[MSI_MODEL_BOX_MAX];         // box information
} __attribute__((aligned(4))) msi_model_result_t;


/**
 * Get model type by model id
 *
 * @param modelID
 *
 * @return [MODEL_TYPE]
 */
MODEL_TYPE getModelType(int modelID);


/**
 * Inference
 *
 * @param modelType
 * @param ptDmaHandle
 * @param ptDmaDesc
 * @param inferenceSsmHandle
 * @param eImageBufMode
 * @param ssm_buf
 * @param imageBuffer
 * @param imageWidth
 * @param imageHeight
 * @param imageYStride
 * @param imageOffset
 * @param modelId
 * @param confidenceThreshold
 * @param nmsThreshold
 * @param result
 * @param verbose
 * @return
 */
int inference(MODEL_TYPE modelType,
              VMF_DMA_HANDLE_T* ptDmaHandle, VMF_DMA_DESCRIPTOR_T* ptDmaDesc,
              SSM_HANDLE_T *inferenceSsmHandle, VMF_SSM_READER_SCHEME eImageBufMode, ssm_buffer_t* ssm_buf,
              unsigned char* imageBuffer, int imageWidth, int imageHeight, int imageYStride, unsigned int imageOffset[3],
              int modelId, float confidenceThreshold, float nmsThreshold,
              msi_model_result_t* result,
              int originalWidth, int originalHeight,
              int verbose);


#endif //SDK_MSI_MODEL_UTILS_H
