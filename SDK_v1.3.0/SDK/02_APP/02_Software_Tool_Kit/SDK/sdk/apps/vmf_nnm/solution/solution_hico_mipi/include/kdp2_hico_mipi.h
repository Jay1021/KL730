/*
 *******************************************************************************
 *  Copyright (c) 2010-2022 VATICS(KNERON) Inc. All rights reserved.
 *
 *  +-----------------------------------------------------------------+
 *  | THIS SOFTWARE IS FURNISHED UNDER A LICENSE AND MAY ONLY BE USED |
 *  | AND COPIED IN ACCORDANCE WITH THE TERMS AND CONDITIONS OF SUCH  |
 *  | A LICENSE AND WITH THE INCLUSION OF THE THIS COPY RIGHT NOTICE. |
 *  | THIS SOFTWARE OR ANY OTHER COPIES OF THIS SOFTWARE MAY NOT BE   |
 *  | PROVIDED OR OTHERWISE MADE AVAILABLE TO ANY OTHER PERSON. THE   |
 *  | OWNERSHIP AND TITLE OF THIS SOFTWARE IS NOT TRANSFERRED.        |
 *  |                                                                 |
 *  | THE INFORMATION IN THIS SOFTWARE IS SUBJECT TO CHANGE WITHOUT   |
 *  | ANY PRIOR NOTICE AND SHOULD NOT BE CONSTRUED AS A COMMITMENT BY |
 *  | VATICS(KNERON) INC.                                             |
 *  +-----------------------------------------------------------------+
 *
 *******************************************************************************
 */

/**@addtogroup  HICO_MIPI
 * @{
 * @brief       Kneron application init
 * @copyright   Copyright (C) 2022 Kneron, Inc. All rights reserved.
 */
#ifndef KDP2_APP_HICO_MIPI_H
#define KDP2_APP_HICO_MIPI_H

#include <stdint.h>
#include <stdbool.h>

#include <vector_dma.h>
#include <ssm_info.h>

#include "kp_struct.h"
#include "fec_api.h"

#define JID_START_HICO_MIPI 1000 // job ID to tell FW that this customized command attends to configure camera and hico mipi parameters

#define JID_CAM_0_IMAGE 2000 // job ID for camera sensor 0 image


#define JID_CAM_0_INF_RESULT 3000 // job ID for camera sensor 0 inference result

typedef struct
{
    /* header stamp is necessary for data transfer between host and device */
    kp_inference_header_stamp_t header_stamp;
    uint32_t mode;       // hico_mode_t
    uint32_t sensor_sel; // sensor_selection_t bit fields
    uint32_t app_job_id; // job id for application
} __attribute__((aligned(4))) hico_mipi_config_command_t;

typedef struct
{
    uint32_t img_width;  // in pixel
    uint32_t img_height; // in pixel
    uint32_t img_format; // kp_image_format_t
} __attribute__((aligned(4))) hico_mipi_camera_settings_t;

#define MAX_NUM_SENSOR 4

typedef struct
{
    /* header stamp is necessary for data transfer between host and device */
    kp_inference_header_stamp_t header_stamp;
    uint32_t num_cam_sensors;
    hico_mipi_camera_settings_t cam_settings[MAX_NUM_SENSOR];
} __attribute__((aligned(4))) hico_mipi_config_response_t;
/**
 * @brief describe hico verify configuration
 */

typedef int (*callback_inf)(uintptr_t, bool*, void*, unsigned char*, VMF_VSRC_SSM_OUTPUT_INFO_T*);
typedef int (*callback_recv)(uintptr_t, bool*);

typedef struct
{
    VMF_DMA_HANDLE_T* ptDmaHandle;
    VMF_DMA_DESCRIPTOR_T* ptDmaDesc;
} DMA_INFO_T;

typedef struct
{
    FEC_INIT_T tSensorConf;

    unsigned int dwOnlyPerson;          //! Flag of drawing only person box
    unsigned int dwEisEnable;           //! Enable EIS

    //! NNM host settings
    char* pszModelPath;                 //! Path of NN model file
    unsigned int dwJobId;           //e.g. KDP2_INF_ID_APP_YOLO;
    unsigned int dwModelId;
    float fThreshold;               // for post process

    unsigned int dwImageWidth;      //! Input image width
    unsigned int dwImageHeight;     //! Input image height

    //char* pszImageName;
    float fFps;                     // feed image fps

    DMA_INFO_T* ptDmaInfo;    //DMAInitOpt
} HICO_MIPI_INIT_OPT_T;

DMA_INFO_T* dma2d_init();
void dma2d_release(DMA_INFO_T* dma_info);
int dma2d_copy(VMF_DMA_HANDLE_T* dma_handle, VMF_DMA_DESCRIPTOR_T* dma_desc, void* dest, void* source, VMF_VSRC_SSM_OUTPUT_INFO_T* vsrc_ssm_info);

/**
 * @brief init hico mipi
 *
 * @return int refer to KP_API_RETURN_CODE in kp_struct.h
 */
int kdp2_hico_mipi_init(void);

void kdp2_hico_mipi_usb_wakeup();
void kdp2_hico_mipi_camera_wakeup();

#endif  //KDP2_APP_HICO_MIPI_H
