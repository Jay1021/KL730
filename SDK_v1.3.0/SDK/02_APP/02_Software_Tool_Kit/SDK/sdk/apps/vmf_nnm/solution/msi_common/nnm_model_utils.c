//
// Created by meimei on 2025/11/26.
//

#include "include/nnm_model_utils.h"
#include "log/include/log.h"
#include "include/file_utils.h"
#include "models/msi_yolo_v8/include/msi_yolo_v8_model.h"

#include "../app_flow/include/kdp2_inf_app_yolo.h"
#include "../app_flow/include/yolov8_model.h"

#include "vmf_nnm_fifoq_manager.h"
#include "vmf_nnm_inference_app.h"

#define IMAGE_BUFFER_COUNT      3
#define RESULT_BUFFER_COUNT     3
#define RESULT_BUFFER_SIZE      512 * 1024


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
int init_nnm_fifo_queue_manager(int inferenceWidth, int inferenceHeight) {
    int imageBufferSize = inferenceWidth * inferenceHeight * 2;
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "=====>   Initialize NNM FIFO Queue Manager   <=====\n");
    print_logs(LL_INFO, true, "  inference width: %d, height: %d\n", inferenceWidth, inferenceHeight);
    print_logs(LL_INFO, true, "  image buffer count: %d\n", IMAGE_BUFFER_COUNT);
    print_logs(LL_INFO, true, "  image buffer size: %d\n", imageBufferSize);
    print_logs(LL_INFO, true, "  result buffer count: %d\n", RESULT_BUFFER_COUNT);
    print_logs(LL_INFO, true, "  result buffer size: %d\n", RESULT_BUFFER_SIZE);

    // initialize
    int ret = VMF_NNM_Fifoq_Manager_Init();
    if (ret == 0) {
        print_logs(LL_SUCCESS, true, "Initialize nnm fifo queue manager succeeded.\n");
    } else {
        print_logs(LL_ERROR, true, "Initialize nnm fifo queue manager failed!!!\n");
    }

    // allocate buffer
    ret = VMF_NNM_Fifoq_Manager_Allocate_Buffer(IMAGE_BUFFER_COUNT,
                                                imageBufferSize,
                                                RESULT_BUFFER_COUNT,
                                                RESULT_BUFFER_SIZE);
    if (ret == 0) {
        print_logs(LL_SUCCESS, true, "NNM fifo queue allocate buffer succeeded.\n");
    } else {
        print_logs(LL_ERROR, true, "NNM fifo queue allocate buffer failed!!!\n");
    }

    print_logs(LL_INFO, true, "===================================================\n");
    return ret;
}

/**
 * Destroy nnm fifo queue manager
 */
void destroy_nnm_fifo_queue_manager() {
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "=====>   Destroy NNM FIFO Queue Manager   <=====\n");

    // destroy nnm fifo queue manager
    int ret = VMF_NNM_Fifoq_Manager_Destroy();
    if (ret == 0) {
        print_logs(LL_SUCCESS, true, "Destroy nnm fifo queue manager succeeded.\n");
    } else {
        print_logs(LL_ERROR, true, "Destroy nnm fifo queue manager failed (%d)!!!\n", ret);
    }

    // release nnm fifo queue buffer
    print_logs(LL_INFO, true, "Release nnm fifo queue manager all buffer [VMF_NNM_Fifoq_Manager_Release_All_Buffer]...\n");
    VMF_NNM_Fifoq_Manager_Release_All_Buffer();
    print_logs(LL_INFO, true, "Release nnm fifo queue manager all buffer finish!!!\n");

    print_logs(LL_INFO, true, "================================================\n");
}

/**
 * Wakeup nnm fifo queue manager
 *
 * @return  0: Success
 *         -1: Fail
 */
int wakeup_nnm_fifo_queue_manager() {
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "=====>   Wakeup NNM FIFO Queue Manager   <=====\n");

    // wakeup nnm fifo queue manager
    int ret = VMF_NNM_Fifoq_Manager_Wakeup();
    if (ret == 0) {
        print_logs(LL_SUCCESS, true, "Wakeup nnm fifo queue manager succeeded.\n");
    } else {
        print_logs(LL_ERROR, true, "Wakeup nnm fifo queue manager failed (%d)!!!\n", ret);
    }

    print_logs(LL_INFO, true, "===============================================\n");
    return ret;
}


/*****************************************************************************/
/*****                         NNM APPLICATION                           *****/
/*****************************************************************************/
/**
 * Model application function
 *
 * @param num_input_buf
 * @param inf_input_buf_list
 */
void model_app_function(int num_input_buf, void** inf_input_buf_list) {
    kp_inference_header_stamp_t *header_stamp = (kp_inference_header_stamp_t *) inf_input_buf_list[0];
    unsigned int job_id = header_stamp->job_id;

    if (0 >= num_input_buf) {
        print_logs(LL_ERROR, true, "No input buffer for app function\n");
        return;
    }

    switch (job_id) {
        case KDP2_INF_ID_APP_YOLO:
            kdp2_app_yolo_inference(job_id, num_input_buf, (void**)inf_input_buf_list);
            break;

        case YOLO_V8_MODEL_JOB_ID:
            msi_yolo_v8_detect(job_id, num_input_buf, (void**)inf_input_buf_list);
            break;

        default:
            VMF_NNM_Fifoq_Manager_Status_Code_Enqueue(job_id, KP_FW_ERROR_UNKNOWN_APP);
            print_logs(LL_ERROR, true, "Unsupported job id: %d \n", job_id);
            break;
    }
}

/**
 * Initialize model inference application
 *
 * @return  0: Success
 *         -1: Fail
 */
int init_model_inference_app() {
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "=====>   Initialize Model Inference Application   <=====\n");

    int ret = VMF_NNM_Inference_App_Init(model_app_function);
    if (ret == 0) {
        print_logs(LL_SUCCESS, true, "Initialize model inference application [VMF_NNM_Inference_App_Init] succeeded.\n");
    } else {
        print_logs(LL_ERROR, true, "Initialize model inference application [VMF_NNM_Inference_App_Init] failed (%d)!!!\n", ret);
    }

    print_logs(LL_INFO, true, "========================================================\n");
    return ret;
}

/**
 * Destroy model inference application
 */
void destroy_model_inference_app() {
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "=====>   Destroy Model Inference Application   <=====\n");

    int ret = VMF_NNM_Inference_App_Destroy();
    if (ret == 0) {
        print_logs(LL_SUCCESS, true, "Destroy model inference application [VMF_NNM_Inference_App_Destroy] succeeded.\n");
    } else {
        print_logs(LL_ERROR, true, "Destroy model inference application [VMF_NNM_Inference_App_Destroy] failed (%d)!!!\n", ret);
    }

    print_logs(LL_INFO, true, "=====================================================\n");
}

/**
 * Load model
 *
 * @param nefModelPath
 *
 * @return  0: Success
 *         -1: Fail
 */
int load_model(const char* nefModelPath) {
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "=====>   Load Model   <=====\n");
    print_logs(LL_INFO, true, "Model path: %s\n", nefModelPath);

    int ret = 0;
    if (file_exists(nefModelPath)) {
        print_logs(LL_INFO, true, "Start load model...\n");
        ret = VMF_NNM_Load_Model_From_File(nefModelPath);
        if (ret == 0) {
            print_logs(LL_SUCCESS, true, "Load model succeeded.\n");
        } else {
            print_logs(LL_ERROR, true, "Load model failed (%d)!!!\n", ret);
        }

    } else {
        print_logs(LL_ERROR, true, "Model is not exist!!!\n");
        ret = -1;
    }

    print_logs(LL_INFO, true, "============================\n");
    return ret;
}

/**
 * Destroy model
 *
 * @param jobId
 */
void destroy_model(unsigned int jobId) {
    switch (jobId) {
        case KDP2_INF_ID_APP_YOLO:
            kdp2_app_yolo_inference_deinit();
            break;

        default:
            print_logs(LL_ERROR, true, "Unsupported job id: %d \n", jobId);
            break;
    }
}