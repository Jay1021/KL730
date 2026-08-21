//
// Created by meimei on 2025/12/2.
//

#include <string.h>

#include "include/msi_model_utils.h"
#include "kneron_yolo_v5/include/kneron_yolov5_model.h"
#include "msi_yolo_v8/include/msi_yolo_v8_model.h"
#include "../../msi_common/log/include/log.h"

#include "model_type.h"


/**
 * Get model type by model id
 *
 * @param modelID
 *
 * @return [MODEL_TYPE]
 */
MODEL_TYPE getModelType(int modelID) {
    switch (modelID) {
        case KNERON_YOLOV5S_COCO80_640_640_3:
        case KNERON_YOLOV5S_PersonBottleChairPottedplant4_288_640_3:
        case KNERON_YOLOV5S_PersonBicycleCarMotorcycleBusTruckCatDog8_256_480_3:
            return KNERON_YOLO_V5;

        case MSI_YOLO_V8_MODEL_ID:
            return MSI_YOLO_V8_S;

        default:
            print_logs(LL_ERROR, true, "[%s] Get model type failed. Not support model id: %d\n", __FUNCTION__, modelID);
            return MODEL_NONE;
    }
}


/**
 * MSI YOLO result convert
 *
 * @param resultData
 * @param originalWidth
 * @param originalHeight
 * @param inferenceWidth
 * @param inferenceHeight
 */
void msi_yolo_result_convert(msi_model_result_t* resultData,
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
              int verbose) {

    int ret = -1;
    switch (modelType) {
        case KNERON_YOLO_V5:
            kp_app_yolo_result_t kenronYoloV5Result;
            ret = inference_kneron_yolov5(ptDmaHandle, ptDmaDesc,
                                              inferenceSsmHandle, eImageBufMode, ssm_buf,
                                              imageBuffer, imageWidth, imageHeight,
                                              imageYStride, imageOffset,
                                              modelId, confidenceThreshold, nmsThreshold,
                                              &kenronYoloV5Result,
                                              verbose);
            if (ret != KP_SUCCESS)
                goto RETURN;

            memcpy(result, &kenronYoloV5Result, sizeof(kp_app_yolo_result_t));
            break;

        case MSI_YOLO_V8_S:
            msi_yolo_v8_result_t msiYoloV8Result;
            ret = msi_yolo_v8_inference(ptDmaHandle, ptDmaDesc,
                                        inferenceSsmHandle, eImageBufMode, ssm_buf,
                                        imageBuffer, imageWidth, imageHeight,
                                        imageYStride, imageOffset,
                                        modelId, confidenceThreshold, nmsThreshold,
                                        &msiYoloV8Result,
                                        verbose);
            if (ret != KP_SUCCESS)
                goto RETURN;

            memcpy(result, &msiYoloV8Result, sizeof(msi_yolo_v8_result_t));
            break;

        case MODEL_NONE:
            print_logs(LL_ERROR, true, "[%s] Not support model type: %d\n", __FUNCTION__, modelType);
            goto RETURN;
            break;
    }

    // result location convert
    msi_yolo_result_convert(result,
                            originalWidth, originalHeight,
                            imageWidth, imageHeight);

    RETURN:
    return ret;
}