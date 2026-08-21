#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <mem_broker.h>
#include <vector_dma.h>
#include <ssm_info.h>
#include "kp_struct.h"
#include "kdp2_inf_app_yolo.h"

#include "kdp2_hico_mipi.h"

/****************************************************************
 * application header/result callback function (Please override the callback functions for other application verify)
 ****************************************************************/
int app_header_send_inference(uintptr_t buf_addr, bool *bl_run_next_inference, void* arg, unsigned char* image_buffer, VMF_VSRC_SSM_OUTPUT_INFO_T* vsrc_ssm_info)
{
    HICO_MIPI_INIT_OPT_T* pInitOpt=(HICO_MIPI_INIT_OPT_T*)arg;
    int ret = 0;

    if(pInitOpt->dwJobId == KDP2_INF_ID_APP_YOLO)
    {
        kdp2_ipc_app_yolo_inf_header_t *app_yolo_header = (kdp2_ipc_app_yolo_inf_header_t *)buf_addr;
        kp_inference_header_stamp_t *header_stamp = &app_yolo_header->header_stamp;

        //printf("vsrc_ssm_info: dwWidth = %d dwHeight = %d \n", vsrc_ssm_info->dwWidth, vsrc_ssm_info->dwHeight);
        header_stamp->magic_type = KDP2_MAGIC_TYPE_INFERENCE;
        header_stamp->total_size = sizeof(kdp2_ipc_app_yolo_inf_header_t) + (uint32_t)(vsrc_ssm_info->dwWidth*vsrc_ssm_info->dwHeight*1.5);
        header_stamp->total_image = 1;
        header_stamp->image_index = 1;
        header_stamp->job_id = KDP2_INF_ID_APP_YOLO;

        app_yolo_header->inf_number = 0;
        app_yolo_header->model_id = pInitOpt->dwModelId;
        app_yolo_header->width = pInitOpt->dwImageWidth;
        app_yolo_header->height = pInitOpt->dwImageHeight;
        //printf("INF: dwWidth = %d dwHeight = %d \n", pInitOpt->dwImageWidth, pInitOpt->dwImageHeight);
        app_yolo_header->image_format = KP_IMAGE_FORMAT_YUV420;
        app_yolo_header->model_normalize = KP_NORMALIZE_KNERON;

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
    if(header_stamp->job_id == KDP2_INF_ID_APP_YOLO) {
        /****************************************************************
         * receive & dump application result
         ****************************************************************/
        if (KP_SUCCESS != header_stamp->status_code) {
            printf("[%s] Error: Run application fail %u\n", __func__, header_stamp->status_code);
            return header_stamp->status_code;
        }

        kdp2_ipc_app_yolo_result_t *app_yolo_result = (kdp2_ipc_app_yolo_result_t *)header_stamp;
        kp_app_yolo_result_t *yolo_data = &app_yolo_result->yolo_data;

        //printf("[%s] inference number: %u\n", __func__, app_yolo_result->inf_number);
        for (unsigned int i = 0; i < yolo_data->box_count; i++) {
            printf("[%s] [%d] [dwCount = %d x1 = %f y1 = %f x2 = %f y2 = %f score = %f class_num = %d]\n", __func__, i, yolo_data->box_count, yolo_data->boxes[i].x1,
            yolo_data->boxes[i].y1, yolo_data->boxes[i].x2, yolo_data->boxes[i].y2, yolo_data->boxes[i].score, yolo_data->boxes[i].class_num);
        }

        /****************************************************************
         * finish application - close receive thead
         ****************************************************************/
        //if ((_loop_time - 1) <= app_yolo_result->inf_number)
        //    *bl_run_next_inference = false;
    }
    else {
        printf("[%s] Error: Job ID %u\n", __FUNCTION__, header_stamp->job_id);
        return KP_FW_ERROR_UNKNOWN_APP;
    }

    return KP_SUCCESS;
}

