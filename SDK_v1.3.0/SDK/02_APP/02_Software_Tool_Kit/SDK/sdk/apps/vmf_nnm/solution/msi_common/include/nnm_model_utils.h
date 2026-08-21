//
// Created by meimei on 2025/11/26.
//

#ifndef SDK_NNM_MODEL_UTILS_H
#define SDK_NNM_MODEL_UTILS_H

#include "vmf_nnm_fifoq_manager.h"
#include "vmf_nnm_inference_app.h"


/****************************************************/
/**                 NNM Model Info                 **/
/****************************************************/
typedef struct {
    char* modelPath;                        //! Path of NN model file
    unsigned int jobId;                     //! e.g. KDP2_INF_ID_APP_YOLO;
    unsigned int modelId;
    unsigned int inferenceWidth;            //! Inference width
    unsigned int inferenceHeight;           //! Inference height
    unsigned int inferenceStream;           //! Inference stream index
    float confidenceThreshold;              //! Confidence threshold
    float nnmThreshold;                     //! NMS threshold
} NNM_MODEL_INFO_T;


/*****************************************************************************/
/*****                    NNM FIFO QUEUE MANAGER                         *****/
/*****************************************************************************/
/**
 * Initialize nnm fifo queue manager
 *
 * @param eMirrorInitOptT
 * @return  0: Success
 *         -1: Fail
 */
int init_nnm_fifo_queue_manager(int inferenceWidth, int inferenceHeight);

/**
 * Destroy nnm fifo queue manager
 */
void destroy_nnm_fifo_queue_manager();

/**
 * Wakeup nnm fifo queue manager
 *
 * @return  0: Success
 *         -1: Fail
 */
int wakeup_nnm_fifo_queue_manager();


/*****************************************************************************/
/*****                         NNM APPLICATION                           *****/
/*****************************************************************************/
/**
 * Initialize model inference application
 *
 * @return  0: Success
 *         -1: Fail
 */
int init_model_inference_app();

/**
 * Destroy model inference application
 */
void destroy_model_inference_app();

/**
 * Load model
 *
 * @param nefModelPath
 *
 * @return  0: Success
 *         -1: Fail
 */
int load_model(const char* nefModelPath);

/**
 * Destroy model
 *
 * @param jobId
 */
void destroy_model(unsigned int jobId);

#endif //SDK_NNM_MODEL_UTILS_H
