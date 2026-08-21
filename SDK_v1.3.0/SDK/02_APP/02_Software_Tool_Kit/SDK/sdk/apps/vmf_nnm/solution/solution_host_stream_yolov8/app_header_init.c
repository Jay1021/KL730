#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <mem_broker.h>
#include "kp_struct.h"
#include "model_type.h"
#include "kdp2_inf_app_yolo.h"
#include "demo_customize_inf_single_model.h"
#include "kdp2_host_stream.h"

//#define ENABLE_DBG_LOG

#ifdef ENABLE_DBG_LOG
#define dbg_log(__format__, ...) printf(""__format__, ##__VA_ARGS__)
#else
#define dbg_log(__format__, ...)
#endif

#define MAX_RESULT_BOX              80

static bool _init_config_yolo_params = false;
extern unsigned int g_dwDrawBoxEnable;
extern unsigned int g_dwDrawBoxType;
extern unsigned int g_bVocForceDrawBox;
extern bool g_bSensorEnable;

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

static kp_app_yolo_post_proc_config_t post_proc_params_v5_vd = {
    .prob_thresh = 0.15,
    .nms_thresh = 0.5,
    .max_detection_per_class = 100,
    .anchor_row = 3,
    .anchor_col = 6,
    .stride_size = 3,
    .reserved_size = 0,
    .data = {
        // anchors[3][6]
        7, 8, 16, 12, 11, 26,
        27, 20, 48, 36, 28, 69,
        95, 62, 70, 172, 184, 242,
        // strides[3]
        8, 16, 32,
    },
};

static void print_yolo_result(kp_app_yolo_result_t *yolo_data)
{
    unsigned int i = 0;
    static unsigned int dwResultCounts = 0;

    if (dwResultCounts > MAX_RESULT_BOX)
        dwResultCounts = MAX_RESULT_BOX;

    if (g_dwDrawBoxEnable || g_bVocForceDrawBox) {
        for (i = 0 ; i < dwResultCounts; i++) {
            if (g_atDrawInfo[i].bDrawFlag && !g_dwDrawBoxType && g_dwDrawBoxEnable)
                setup_isp_privacy_mask(0, g_atDrawInfo[i].dwStartX, g_atDrawInfo[i].dwStartY, g_atDrawInfo[i].dwWidth, g_atDrawInfo[i].dwHeight);
        }
        memset(&g_atDrawInfo, 0, sizeof(g_atDrawInfo));
        dwResultCounts = yolo_data->box_count;

        g_dwResultCounts = 0;
        for (i = 0; i < yolo_data->box_count; i++) {
            if (g_dwOnlyPerson) {
                if (yolo_data->boxes[i].class_num != 0)
                    continue;
            }
            calculate_bbox_postion(&g_atDrawInfo[i], yolo_data->boxes[i].x1, yolo_data->boxes[i].y1,
                yolo_data->boxes[i].x2, yolo_data->boxes[i].y2, yolo_data->boxes[i].score, yolo_data->boxes[i].class_num);
            g_atDrawInfo[i].bDrawFlag = true;
            if(!g_dwDrawBoxType && g_dwDrawBoxEnable) {
                setup_isp_privacy_mask(1, g_atDrawInfo[i].dwStartX, g_atDrawInfo[i].dwStartY, g_atDrawInfo[i].dwWidth, g_atDrawInfo[i].dwHeight);
            }
            g_dwResultCounts++;
        }
        if(g_dwResultCounts > MAX_RESULT_BOX) { g_dwResultCounts = MAX_RESULT_BOX; }
    }

    for (i = 0; i < yolo_data->box_count; i++) {
        if (g_dwOnlyPerson) {
            if (yolo_data->boxes[i].class_num != 0)
                continue;
        }

        printf("[%s][%d] [AI coordinate] Count = %d x1 = %f y1 = %f x2 = %f y2 = %f score = %f class_num = %d\n", __func__, i,
            yolo_data->box_count, yolo_data->boxes[i].x1, yolo_data->boxes[i].y1,
            yolo_data->boxes[i].x2, yolo_data->boxes[i].y2, yolo_data->boxes[i].score, yolo_data->boxes[i].class_num);
    }
}

static void print_yolo_custom_result(kp_custom_yolo_result_t *yolo_data)
{
    unsigned int i = 0;
    static unsigned int dwResultCounts = 0;

    if (dwResultCounts > MAX_RESULT_BOX)
        dwResultCounts = MAX_RESULT_BOX;

    if (g_dwDrawBoxEnable || g_bVocForceDrawBox) {
        for (i = 0 ; i < dwResultCounts; i++) {
            if (g_atDrawInfo[i].bDrawFlag && !g_dwDrawBoxType && g_dwDrawBoxEnable)
                setup_isp_privacy_mask(0, g_atDrawInfo[i].dwStartX, g_atDrawInfo[i].dwStartY, g_atDrawInfo[i].dwWidth, g_atDrawInfo[i].dwHeight);
        }
        memset(&g_atDrawInfo, 0, sizeof(g_atDrawInfo));
        dwResultCounts = yolo_data->box_count;

        g_dwResultCounts = 0;
        for (i = 0; i < yolo_data->box_count; i++) {
            if (g_dwOnlyPerson) {
                if (yolo_data->boxes[i].class_num != 0)
                    continue;
            }
            calculate_bbox_postion(&g_atDrawInfo[i], yolo_data->boxes[i].x1, yolo_data->boxes[i].y1,
                                   yolo_data->boxes[i].x2, yolo_data->boxes[i].y2, yolo_data->boxes[i].score, yolo_data->boxes[i].class_num);
            g_atDrawInfo[i].bDrawFlag = true;
            if(!g_dwDrawBoxType && g_dwDrawBoxEnable) {
                setup_isp_privacy_mask(1, g_atDrawInfo[i].dwStartX, g_atDrawInfo[i].dwStartY, g_atDrawInfo[i].dwWidth, g_atDrawInfo[i].dwHeight);
            }
            g_dwResultCounts++;
        }
        if(g_dwResultCounts > MAX_RESULT_BOX) { g_dwResultCounts = MAX_RESULT_BOX; }
    }

    for (i = 0; i < yolo_data->box_count; i++) {
        if (g_dwOnlyPerson) {
            if (yolo_data->boxes[i].class_num != 0)
                continue;
        }

//        printf("[%s][%d] [AI coordinate] Count = %d x1 = %f y1 = %f x2 = %f y2 = %f score = %f class_num = %d\n", __func__, i,
//               yolo_data->box_count, yolo_data->boxes[i].x1, yolo_data->boxes[i].y1,
//               yolo_data->boxes[i].x2, yolo_data->boxes[i].y2, yolo_data->boxes[i].score, yolo_data->boxes[i].class_num);
    }
}

/****************************************************************
 * application header/result callback function (Please override the callback functions for other application verify)
 ****************************************************************/
int app_header_send_inference(uintptr_t buf_addr, bool *bl_run_next_inference, void* arg, unsigned char* image_buffer, VMF_VSRC_SSM_OUTPUT_INFO_T* vsrc_ssm_info)
{
    HOST_STREAM_INIT_OPT_T* pInitOpt=(HOST_STREAM_INIT_OPT_T*)arg;
    unsigned int dwWidth = vsrc_ssm_info->dwWidth;
    unsigned int dwHeight = vsrc_ssm_info->dwHeight;
    int ret = 0;

    kp_image_format_t kp_image_format = KP_IMAGE_FORMAT_YUV420; //The default image format of host_stream/hico_mipi is KP_IMAGE_FORMAT_YUV420.

    if(pInitOpt->dwJobId == KDP2_INF_ID_APP_YOLO)
    {
        if (false == _init_config_yolo_params) {
            /****************************************************************
             * configure application pre/post-processing params
             ****************************************************************/
            _init_config_yolo_params = true;

            kdp2_ipc_app_yolo_post_proc_config_t *app_yolo_post_proc_config = (kdp2_ipc_app_yolo_post_proc_config_t *)buf_addr;
            kp_inference_header_stamp_t *header_stamp = &app_yolo_post_proc_config->header_stamp;

            header_stamp->magic_type = KDP2_MAGIC_TYPE_INFERENCE;
            header_stamp->total_size = sizeof(kdp2_ipc_app_yolo_post_proc_config_t);
            header_stamp->total_image = 1;
            header_stamp->image_index = 1;
            header_stamp->job_id = KDP2_JOB_ID_APP_YOLO_CONFIG_POST_PROC;

            app_yolo_post_proc_config->model_id = pInitOpt->dwModelId;
            app_yolo_post_proc_config->param_size = sizeof(kp_app_yolo_post_proc_config_t);
            app_yolo_post_proc_config->set_or_get = 1;


            switch (pInitOpt->dwModelId)
            {
            case KNERON_YOLOV5S_COCO80_640_640_3:
            case KNERON_YOLOV5S_PersonBottleChairPottedplant4_288_640_3:
            case KNERON_YOLOV5S_PersonBicycleCarMotorcycleBusTruckCatDog8_256_480_3:
                post_proc_params_v5s.prob_thresh = pInitOpt->fThreshold;
                memcpy((void *)app_yolo_post_proc_config->param_data, (void *)&post_proc_params_v5s, sizeof(kp_app_yolo_post_proc_config_t));
                break;
            case KNERON_YOLOV5S0375_PersonBicycleCarMotorcycleBusTruck6_256_352_3:
                post_proc_params_v5_vd.prob_thresh = pInitOpt->fThreshold;
                memcpy((void *)app_yolo_post_proc_config->param_data, (void *)&post_proc_params_v5_vd, sizeof(kp_app_yolo_post_proc_config_t));
                break;
            default:
                // cannot find matched post-proc config
                printf("%s, model_id = %d, cannot find matched post-proc config\n", __func__, pInitOpt->dwModelId);
                break;
            }

            return KP_SUCCESS;
        }

        kdp2_ipc_app_yolo_inf_header_t *app_yolo_header = (kdp2_ipc_app_yolo_inf_header_t *)buf_addr;
        kp_inference_header_stamp_t *header_stamp = &app_yolo_header->header_stamp;
        static int inf_number = 0;
        inf_number = inf_number+1;
        inf_number &= 65535;

        header_stamp->magic_type = KDP2_MAGIC_TYPE_INFERENCE;
        header_stamp->total_size = sizeof(kdp2_ipc_app_yolo_inf_header_t) + (uint32_t)(vsrc_ssm_info->dwWidth*vsrc_ssm_info->dwHeight*1.5);
        header_stamp->total_image = 1;
        header_stamp->image_index = 1;
        header_stamp->job_id = KDP2_INF_ID_APP_YOLO;

        app_yolo_header->inf_number = inf_number;
        app_yolo_header->model_id = pInitOpt->dwModelId;
        app_yolo_header->width = dwWidth;
        app_yolo_header->height = dwHeight;

        app_yolo_header->image_format = kp_image_format;
        app_yolo_header->model_normalize = KP_NORMALIZE_KNERON;//KP_NORMALIZE_DISABLE;
        dbg_log("[SEND] inf_number = %d, dwWidth = %d dwHeight = %d  \n", inf_number, dwWidth, dwHeight);
        //memcpy((void *)(buf_addr + sizeof(kdp2_ipc_app_yolo_inf_header_t)), image_buffer, image_buffer_size);
        ret = dma2d_copy(pInitOpt->ptDmaInfo->ptDmaHandle, pInitOpt->ptDmaInfo->ptDmaDesc, (void *)(buf_addr + sizeof(kdp2_ipc_app_yolo_inf_header_t)), (void*)image_buffer, vsrc_ssm_info);
        if(ret){
            printf("dma2d_copy failed\n");
        }

        //_inference_number++;

        /****************************************************************
         * finish application - close send thead
         ****************************************************************/
        //if (_loop_time <= _inference_number)
        //    *bl_run_next_inference = false;
    }
    else if(pInitOpt->dwJobId == DEMO_KL730_CUSTOMIZE_INF_SINGLE_MODEL_JOB_ID)
    {
        demo_customize_inf_single_model_header_t *pAppSingle = (demo_customize_inf_single_model_header_t *)buf_addr;
        kp_inference_header_stamp_t *header_stamp = &pAppSingle->header_stamp;

        header_stamp->magic_type = KDP2_MAGIC_TYPE_INFERENCE;
        header_stamp->total_size = sizeof(demo_customize_inf_single_model_header_t) + (uint32_t)(vsrc_ssm_info->dwWidth*vsrc_ssm_info->dwHeight*1.5);
        header_stamp->total_image = 1;
        header_stamp->image_index = 0;
        header_stamp->job_id = DEMO_KL730_CUSTOMIZE_INF_SINGLE_MODEL_JOB_ID;

        pAppSingle->width = dwWidth;
        pAppSingle->height = dwHeight;
//        printf("[SEND] dwWidth = %d dwHeight = %d  \n", dwWidth, dwHeight);
//        if (pInitOpt->tSensorConf.pszSensorConfigPath) {
//            g_bSensorEnable = true;
//        }

        //memcpy((void *)(buf_addr + sizeof(demo_customize_inf_single_model_header_t)), image_buffer, image_buffer_size);
        ret = dma2d_copy(pInitOpt->ptDmaInfo->ptDmaHandle, pInitOpt->ptDmaInfo->ptDmaDesc, (void *)(buf_addr + sizeof(demo_customize_inf_single_model_header_t)), (void*)image_buffer, vsrc_ssm_info);
        if(ret){
            printf("dma2d_copy failed\n");
        }
    }
    else
    {
        printf("[%s] Error: Job ID %u\n", __FUNCTION__, pInitOpt->dwJobId);
        return KP_FW_ERROR_UNKNOWN_APP;
    }

    return KP_SUCCESS;
}

int app_header_recv_inference(uintptr_t buf_addr, bool *bl_run_next_inference)
{
    kp_inference_header_stamp_t *header_stamp = (kp_inference_header_stamp_t *)buf_addr;

    if (KDP2_INF_ID_APP_YOLO == header_stamp->job_id) {
        /****************************************************************
         * receive & dump application result
         ****************************************************************/
        if (KP_SUCCESS != header_stamp->status_code) {
            printf("[%s] Error: Run application fail %u\n", __func__, header_stamp->status_code);
            return header_stamp->status_code;
        }

        kdp2_ipc_app_yolo_result_t *app_yolo_result = (kdp2_ipc_app_yolo_result_t *)header_stamp;
        kp_app_yolo_result_t *yolo_data = &app_yolo_result->yolo_data;
        dbg_log("[RECV] inf_number = %d \n", app_yolo_result->inf_number);
        print_yolo_result(yolo_data);
        /****************************************************************
         * finish application - close receive thead
         ****************************************************************/
        //if ((_loop_time - 1) <= app_yolo_result->inf_number)
        //    *bl_run_next_inference = false;
    }
    else if (KDP2_JOB_ID_APP_YOLO_CONFIG_POST_PROC == header_stamp->job_id) {
        /****************************************************************
         * receive pre/post-processing configuration respones
         ****************************************************************/
        if (KP_SUCCESS != header_stamp->status_code) {
            printf("[%s] Error: config post-processing params fail %u\n", __func__, header_stamp->status_code);
            return header_stamp->status_code;
        }

        printf("[%s] config post-processing params success.\n", __func__);
    }
    else if(DEMO_KL730_CUSTOMIZE_INF_SINGLE_MODEL_JOB_ID == header_stamp->job_id)
    {
        // printf("[%s] Job ID %u\n", __FUNCTION__, header_stamp->job_id);
        /****************************************************************
         * receive & dump custom model inference result (Job ID 4000)
         ****************************************************************/
        if (KP_SUCCESS != header_stamp->status_code) {
            printf("[%s] Error: Run custom model fail %u\n", __func__, header_stamp->status_code);
            return header_stamp->status_code;
        }

        // Cast to custom model result structure
        demo_customize_inf_single_model_result_t *custom_result = (demo_customize_inf_single_model_result_t *)header_stamp;
        kp_custom_yolo_result_t *yolo_result = &custom_result->yolo_result;
        
        // Frame counter and statistics for tracking
        static unsigned int frame_count = 0;
        static unsigned int total_detections = 0;
        frame_count++;
        total_detections += yolo_result->box_count;
        
        // Show detailed results every 10 frames or when objects are detected
//        if (yolo_result->box_count > 0 || (frame_count % 10 == 0)) {
//            printf("[INFERENCE_RESULT] ===== YOLO Detection Results =====\n");
//            printf("[INFERENCE_RESULT] Frame: %u | Job ID: %u\n", frame_count, header_stamp->job_id);
//            printf("[INFERENCE_RESULT] Status: SUCCESS\n");
//            printf("[INFERENCE_RESULT] Class Count: %u\n", yolo_result->class_count);
//            printf("[INFERENCE_RESULT] Box Count: %u\n", yolo_result->box_count);
//
//            if (yolo_result->box_count > 0) {
//                printf("[INFERENCE_RESULT] Detected Objects:\n");
//                for (uint32_t i = 0; i < yolo_result->box_count; i++) {
//                    printf("[INFERENCE_RESULT] Box %u: (x1=%.1f, y1=%.1f, x2=%.1f, y2=%.1f) score=%.3f class=%d\n",
//                           i,
//                           yolo_result->boxes[i].x1, yolo_result->boxes[i].y1,
//                           yolo_result->boxes[i].x2, yolo_result->boxes[i].y2,
//                           yolo_result->boxes[i].score, yolo_result->boxes[i].class_num);
//                }
//            } else {
//                printf("[INFERENCE_RESULT] No objects detected in this frame\n");
//            }
//            printf("[INFERENCE_RESULT] =====================================\n");
//        }
        print_yolo_custom_result(yolo_result);
        
        // Show summary every 100 frames
        if (frame_count % 100 == 0) {
            printf("[INFERENCE_SUMMARY] Processed %u frames, Total detections: %u, Average: %.2f detections/frame\n",
                   frame_count, total_detections, (float)total_detections / frame_count);
        }
        // ===============================================
    }
    else {
        printf("[%s] Error: Job ID %u\n", __FUNCTION__, header_stamp->job_id);
        return KP_FW_ERROR_UNKNOWN_APP;
    }

    return KP_SUCCESS;
}

