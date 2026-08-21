#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/stat.h>
#include <signal.h>
#include <pthread.h>
#include <sys/time.h>

#include <mem_broker.h>
#include <msgbroker/msg_broker.h>
#include <video_source.h>
#include <video_bind.h>
#include <video_buf.h>
#include <video_encoder.h>
#include <video_display.h>
#include <sync_shared_memory.h>
#include <ssm_info.h>
#include <vmf_log.h>
#include <vector_dma.h>
#include <iniparser/iniparser.h>
#include <linux/videodev2.h>
#include "vmf_nnm_inference_app.h"
#include "vmf_nnm_fifoq_manager.h"
#include "vmf_nnm_ipc_cmd.h"

#include "application_init.h"

#include "kdp2_host_stream.h"
#include "kp_struct.h"
#include "kdp2_inf_app_yolo.h"
#include "fec_api.h"

//#define ENABLE_DBG_LOG

#ifdef ENABLE_DBG_LOG
#define dbg_log(__format__, ...) printf("[kp host_stream]"__format__, ##__VA_ARGS__)
#else
#define dbg_log(__format__, ...)
#endif

#define VENC_VSRC_PIN       "vsrc_ssm"                  //! VMF_VSRC Output pin
#define VENC_VSRC_C_PIN     "vsrc_ssm_c_0"              //! VMF_VSRC Customer Output pin
#define VENC_VSRC_B_PIN     "vsrc_ssm_b_0"              //! VMF_VSRC Draw Box Customer Output pin
#define VENC_RESOURCE_DIR   "./Resource/"               //! directory contains ISP, AE, AWB, AutoScene sub directory
#define VENC_CMD_FIFO       "/tmp/venc/c0/command.fifo" //! communicate with rtsps, vrec, etc.
#define SRB_DEFAULT_PREFIX  "venc_srb"

extern FECDefValue gFecDefValue;

/**
 * @struct  YUV_BUFF_INFO_T
 * @brief   The structure for YUV_BUFF_INFO_T
 */
typedef struct
{
    unsigned char *pcYuvBuff;
    unsigned int dwWidth;
    unsigned int dwHeight;
} YUV_BUFF_INFO_T;

/**
 * @struct  POINT_INFO_T
 * @brief   The structure for POINT_INFO_T
 */
typedef struct
{
    unsigned int dwX;
    unsigned int dwY;
}POINT_INFO_T;

/**
 * @struct  DRAW_LINE_INFO_T
 * @brief   The structure for DRAW_LINE_INFO_T
 */
typedef struct
{
    POINT_INFO_T tStartPoint;
    POINT_INFO_T tEndPoint;
    unsigned int dwLineWidth;
} DRAW_LINE_INFO_T;

void ssm_clear_header(unsigned char*, unsigned int, void*);

/********************************************************************************************/
static void *g_pm_buf = NULL;
static VMF_BIND_CONTEXT_T* g_ptBind = NULL;
static unsigned int g_dwInitBind = 0;

VMF_SRC_CONNECT_INFO_T connect_info;
VMF_LAYOUT_T g_tLayout;
SSM_HANDLE_T *gptSsmHandle = NULL;
VMF_VSRC_HANDLE_T* g_ptVsrcHandle = NULL;
float g_fWidthRatio = 1.0;
float g_fHeightRatio = 1.0;
//EIS_T g_tEis;

unsigned int g_dwDrawBoxType = 0; //! 0: isp primary mask, 1: dma
static unsigned int g_dwDrawOnResize = 0;

int g_iTerminate = 0;
bool _blRecvRunning = true;
bool _blResultRunning = true;

static bool _enable_inf_droppable = false;

static VMF_VDISP_HANDLE_T* g_ptDisplayHandle;
static unsigned int g_dwRoiX = 0, g_dwRoiY = 0;

DMA_INFO_T* dma2d_init()
{
    DMA_INFO_T* dma_info;
    dma_info = (DMA_INFO_T*)MemBroker_GetMemory(sizeof(DMA_INFO_T), VMF_ALIGN_TYPE_DEFAULT);
    if (NULL == dma_info) {
        printf("dma2d_init MemBroker_GetMemory failed\n");
        return NULL;
    }
    dma_info->ptDmaHandle = VMF_DMA_Init(1,128);
    if (NULL == dma_info->ptDmaHandle) {
        if(dma_info)
            MemBroker_FreeMemory(dma_info);
        printf("dma2d_init failed\n");
        return NULL;
    }
    VMF_DMA_2DCF_INIT_T init;
    memset(&init, 0, sizeof(VMF_DMA_2DCF_INIT_T));
    init.dwProcessCbCr = 1;
    dma_info->ptDmaDesc = VMF_DMA_Descriptor_Create(DMA_2D, &init);
    if (NULL == dma_info->ptDmaDesc) {
        if(dma_info->ptDmaHandle)
            VMF_DMA_Release(dma_info->ptDmaHandle);
        if(dma_info)
            MemBroker_FreeMemory(dma_info);
        printf("dma_desc init failed\n");
    }
    return dma_info;
}

void dma2d_release(DMA_INFO_T* dma_info)
{
    VMF_DMA_Descriptor_Destroy(dma_info->ptDmaDesc);
    VMF_DMA_Release(dma_info->ptDmaHandle);
    MemBroker_FreeMemory(dma_info);
}

int dma2d_copy(VMF_DMA_HANDLE_T* dma_handle, VMF_DMA_DESCRIPTOR_T* dma_desc, void* dest, void* source, VMF_VSRC_SSM_OUTPUT_INFO_T* vsrc_ssm_info)
{
    int ret = 0;
    VMF_DMA_ADDR_T dma_addr;
    memset(&dma_addr, 0, sizeof(VMF_DMA_ADDR_T));
    //MemBroker_CacheCopyBack(source, vsrc_ssm_info->dwWidth * vsrc_ssm_info->dwHeight * 1.5);//Reading source data from ssm buffer doesn't need using CacheCopyBack.
    dma_addr.dwCopyWidth = vsrc_ssm_info->dwWidth;
    dma_addr.dwCopyHeight = vsrc_ssm_info->dwHeight;
    dma_addr.pbySrcYPhysAddr = (unsigned char*)MemBroker_GetPhysAddr(source) + vsrc_ssm_info->dwOffset[0];
    dma_addr.pbySrcCbPhysAddr = (unsigned char*)MemBroker_GetPhysAddr(source) + vsrc_ssm_info->dwOffset[1];
    dma_addr.pbySrcCrPhysAddr = (unsigned char*)MemBroker_GetPhysAddr(source) + vsrc_ssm_info->dwOffset[2];
    dma_addr.dwSrcStride = vsrc_ssm_info->dwYStride;

    dma_addr.pbyDstYPhysAddr = (unsigned char*)MemBroker_GetPhysAddr(dest);
    dma_addr.pbyDstCbPhysAddr = dma_addr.pbyDstYPhysAddr + vsrc_ssm_info->dwWidth* vsrc_ssm_info->dwHeight;
    dma_addr.pbyDstCrPhysAddr = dma_addr.pbyDstCbPhysAddr + vsrc_ssm_info->dwWidth* vsrc_ssm_info->dwHeight/4;
    dma_addr.dwDstStride = vsrc_ssm_info->dwWidth;
    MemBroker_CacheFlush(dest, vsrc_ssm_info->dwWidth * vsrc_ssm_info->dwHeight * 1.5);
    ret |= VMF_DMA_Descriptor_Update_Addr(dma_desc, &dma_addr);
    ret |= VMF_DMA_Setup(dma_handle, &dma_desc, 1);
    ret |= VMF_DMA_Process(dma_handle);
    return ret;
}

int voc_dma2d_copy(VMF_DMA_HANDLE_T* dma_handle, VMF_DMA_DESCRIPTOR_T* dma_desc, void* dest, void* source, VMF_VSRC_SSM_OUTPUT_INFO_T* vsrc_ssm_info)
{
    int ret = 0;
    VMF_DMA_ADDR_T dma_addr;
    memset(&dma_addr, 0, sizeof(VMF_DMA_ADDR_T));
    dma_addr.dwCopyWidth = vsrc_ssm_info->dwWidth;
    dma_addr.dwCopyHeight = vsrc_ssm_info->dwHeight;
    dma_addr.pbySrcYPhysAddr = (unsigned char*)MemBroker_GetPhysAddr(source) + vsrc_ssm_info->dwOffset[0];
    dma_addr.pbySrcCbPhysAddr = (unsigned char*)MemBroker_GetPhysAddr(source) + vsrc_ssm_info->dwOffset[1];
    dma_addr.pbySrcCrPhysAddr = (unsigned char*)MemBroker_GetPhysAddr(source) + vsrc_ssm_info->dwOffset[2];
    dma_addr.dwSrcStride = vsrc_ssm_info->dwYStride;
    dma_addr.pbyDstYPhysAddr = (unsigned char*)MemBroker_GetPhysAddr(dest) + vsrc_ssm_info->dwOffset[0];
    dma_addr.pbyDstCbPhysAddr = (unsigned char*)MemBroker_GetPhysAddr(dest) + vsrc_ssm_info->dwOffset[1];
    dma_addr.pbyDstCrPhysAddr = (unsigned char*)MemBroker_GetPhysAddr(dest) + vsrc_ssm_info->dwOffset[2];
    dma_addr.dwDstStride = vsrc_ssm_info->dwYStride;
    MemBroker_CacheFlush(dest + vsrc_ssm_info->dwOffset[0], (vsrc_ssm_info->dwYSize * 3) >> 1);
    ret |= VMF_DMA_Descriptor_Update_Addr(dma_desc, &dma_addr);
    ret |= VMF_DMA_Setup(dma_handle, &dma_desc, 1);
    ret |= VMF_DMA_Process(dma_handle);
    return ret;
}

/******************************* Local functions Implementation ************************************/
void calculate_rs_size(unsigned int dwInferenceWidth, unsigned int dwInferenceHeight, unsigned int dwDrawWidth, unsigned int dwDrawHeight, float *pWidthRatio, float *pHeightRatio, unsigned int dwKeepRatio)
{
    float fWidthRatio = 1.0, fHeightRatio = 1.0;
    unsigned int dwRsWidth, dwRsHeight = 0;

    if (dwKeepRatio) {
        if ((dwDrawWidth == dwInferenceWidth) && (dwDrawHeight == dwInferenceHeight)) {
            dwRsWidth = dwInferenceWidth;
            dwRsHeight = dwInferenceHeight;
        } else {
            fWidthRatio = (float)dwInferenceWidth / (float)dwDrawWidth;
            if ((dwDrawHeight * fWidthRatio) <= dwInferenceHeight) { // Padding bottom
                dwRsWidth = dwInferenceWidth;
                dwRsHeight = (int)(dwDrawHeight * fWidthRatio);
            } else {
                fHeightRatio = (float)dwInferenceHeight / (float)dwDrawHeight;
                dwRsWidth = (int)(dwDrawWidth * fHeightRatio);
                dwRsHeight = dwInferenceHeight;
            }
        }
    } else {
        dwRsWidth = dwInferenceWidth;
        dwRsHeight = dwInferenceHeight;
    }

    if ((dwRsHeight % 2) != 0)
        dwRsHeight = dwRsHeight - 1;

    dwRsWidth = VMF_16_ALIGN(dwRsWidth);
    *pWidthRatio = (float)dwRsWidth / (float)dwDrawWidth;
    *pHeightRatio = (float)dwRsHeight / (float)dwDrawHeight;
    printf("Inference: (%u,%u) DrawScreen: (%u, %u) Resize: (%u, %u) Ratio: (%.3f, %.3f)\n",
        dwInferenceWidth, dwInferenceHeight, dwDrawWidth, dwDrawHeight,
        dwRsWidth, dwRsHeight, *pWidthRatio, *pHeightRatio);
}

void calculate_bbox_postion(DETECT_INFO *ptResults, float fLeftX, float fTopY, float fRightX, float fBottomY, float fScore, int iClass)
{
    ptResults->dwStartX = g_dwRoiX + (unsigned int)(fLeftX / g_fWidthRatio);
    ptResults->dwStartY = g_dwRoiY + (unsigned int)(fTopY / g_fHeightRatio);
    ptResults->dwWidth = (unsigned int)((fRightX - fLeftX) / g_fWidthRatio);
    ptResults->dwHeight = (unsigned int)((fBottomY - fTopY) / g_fHeightRatio);
    ptResults->fScore = fScore;
    ptResults->dwClass = iClass;
}

void setup_isp_privacy_mask(unsigned int dwEnable, unsigned int dwStartX, unsigned int dwStartY, unsigned int dwWidth, unsigned int dwHeight)
{
    VMF_ISP_OPTION_T tIspOption;
    VMF_ISP_PM_CONFIG_T tIspPmOpt;

    if (dwWidth == 0 || dwHeight == 0)
        return ;

    memset(&tIspOption, 0, sizeof(VMF_ISP_OPTION_T));
    memset(&tIspPmOpt, 0, sizeof(VMF_ISP_PM_CONFIG_T));
    tIspOption.option_flag = ISP_OPTION_PRIVACY_MASK_SETTINGS;
    tIspOption.adwData[0] = (unsigned long)&tIspPmOpt;

    unsigned int dwPmMapStride = 0, dwPmMaskSize = 0, dwFirstSet = 0;
    unsigned int dwInWidth = g_tLayout.dwVideoWidth;
    unsigned int dwInHeight = g_tLayout.dwVideoHeight;
    unsigned char *pcTmpMaskBuffer = NULL;

    tIspPmOpt.bEnable = dwEnable;
    tIspPmOpt.abyColorYUV[0] = 75;
    tIspPmOpt.abyColorYUV[1] = 37;
    tIspPmOpt.abyColorYUV[2] = 66;

    dwPmMapStride = (dwInWidth + 15) >> 4;	//2*2 block use 1bit represetation, and minimum byte unit
    dwPmMapStride = (dwPmMapStride + 15) & (~15);	//ISP PM need align to 16
    dwPmMaskSize = dwPmMapStride * (dwInHeight >> 1);
    tIspPmOpt.dwMaskStride = dwPmMapStride;
    if (g_dwDrawOnResize) {
        tIspPmOpt.bMainMaskDisable = 1;
        tIspPmOpt.bResizeMaskDisable = 0;
    } else {
        tIspPmOpt.bMainMaskDisable = 0;
        tIspPmOpt.bResizeMaskDisable = 1;
    }
    if (dwStartX + dwWidth >= dwInWidth)
        dwWidth = dwInWidth - dwStartX -1;
    if (dwStartY + dwHeight >= dwInHeight)
        dwHeight = dwInHeight - dwStartY -1;

    unsigned int dwPmx = dwStartX >> 1;
    unsigned int dwPmxE = (dwStartX + dwWidth) >> 1;
    unsigned int dwPmxByte = dwPmx / 8;
    unsigned int dwPmxEByte = dwPmxE / 8;
    unsigned int dwPmy = dwStartY >> 1;
    unsigned int dwPmyE = (dwStartY + dwHeight) >> 1;
    unsigned int dwPmyByte = dwPmy / 8;
    unsigned int dwPmyEByte = dwPmyE / 8;
    unsigned char ucLineS = 0x00, ucLineE = 0x00, ucLineM = 0x00;

    if (dwEnable == 1) {
        ucLineS = 0x03;
        ucLineE = 0xC0;
        ucLineM = 0xFF;
    }

    if (g_pm_buf == NULL) {
        g_pm_buf = MemBroker_GetMemory(sizeof(unsigned char)*dwPmMaskSize, VMF_ALIGN_TYPE_DEFAULT);
        if (g_pm_buf == NULL) {
            printf("[%s] malloc failed \n", __func__);
            return ;
        }
        memset(g_pm_buf, 0, dwPmMaskSize);
        dwFirstSet = 1;
    }
    tIspPmOpt.pMaskBuffer = (unsigned char*)g_pm_buf;
    if ((dwPmxEByte < dwPmxByte) || (dwPmyEByte < dwPmyByte)) {
        printf("[%s] range failed \n", __func__);
        MemBroker_FreeMemory(g_pm_buf);
        g_pm_buf = NULL;
        return;
    }

    //upper line
    pcTmpMaskBuffer = (unsigned char*)(tIspPmOpt.pMaskBuffer + tIspPmOpt.dwMaskStride * dwPmy);
    if ( pcTmpMaskBuffer != NULL ) {
        memset(pcTmpMaskBuffer + dwPmxByte, ucLineM, dwPmxEByte - dwPmxByte + 1);
        MemBroker_CacheCopyBack(pcTmpMaskBuffer + dwPmxByte, dwPmxEByte - dwPmxByte + 1);
    }
    pcTmpMaskBuffer = (unsigned char*)(tIspPmOpt.pMaskBuffer + tIspPmOpt.dwMaskStride * (dwPmy + 1));
    if ( pcTmpMaskBuffer != NULL ) {
        memset(pcTmpMaskBuffer + dwPmxByte, ucLineM, dwPmxEByte - dwPmxByte + 1);
        MemBroker_CacheCopyBack(pcTmpMaskBuffer + dwPmxByte, dwPmxEByte - dwPmxByte + 1);
    }

    //lower line
    pcTmpMaskBuffer = (unsigned char*)(tIspPmOpt.pMaskBuffer + tIspPmOpt.dwMaskStride * dwPmyE);
    if ( pcTmpMaskBuffer != NULL ) {
        memset(pcTmpMaskBuffer + dwPmxByte, ucLineM, dwPmxEByte - dwPmxByte + 1);
        MemBroker_CacheCopyBack(pcTmpMaskBuffer + dwPmxByte, dwPmxEByte - dwPmxByte + 1);
    }

    pcTmpMaskBuffer = (unsigned char*)(tIspPmOpt.pMaskBuffer + tIspPmOpt.dwMaskStride * (dwPmyE - 1));
    if ( pcTmpMaskBuffer != NULL ) {
        memset(pcTmpMaskBuffer + dwPmxByte, ucLineM, dwPmxEByte - dwPmxByte + 1);
        MemBroker_CacheCopyBack(pcTmpMaskBuffer + dwPmxByte, dwPmxEByte - dwPmxByte + 1);
    }

    //edge
    for (unsigned int i = dwPmy + 1; i <= dwPmyE - 1 ;i++) {
        pcTmpMaskBuffer = (unsigned char*)(tIspPmOpt.pMaskBuffer + tIspPmOpt.dwMaskStride * i);
        if (dwEnable == 1) {
            pcTmpMaskBuffer[dwPmxByte] |= ucLineS;
            pcTmpMaskBuffer[dwPmxEByte] |= ucLineE;
        } else {
            pcTmpMaskBuffer[dwPmxByte] = ucLineS;
            pcTmpMaskBuffer[dwPmxEByte] = ucLineE;
        }
    }

    if (dwFirstSet == 1) {
        if (VMF_VSRC_ConfigISP(g_ptVsrcHandle, 0, 0, &tIspOption) != 0) {   //only one stream, only one layer of isp config , only one isp.
            printf("[%s] VMF_VSRC_ConfigISP failed\n", __func__);
        }
    } else {
        if ( g_pm_buf != NULL ) {
            MemBroker_CacheCopyBack(g_pm_buf, sizeof(unsigned char) * dwPmMaskSize);
        }
    }
}

static void release_video_source(VMF_VSRC_HANDLE_T* ptVsrcHandle)
{
    VMF_VSRC_Stop(ptVsrcHandle);
    VMF_VSRC_Release(ptVsrcHandle);
}

/* This function is called after video source is initialized and first video frame is captured in buffer */
static void vsrc_init_callback(unsigned int width, unsigned int height)
{
    memset(&g_tLayout, 0, sizeof(VMF_LAYOUT_T));
    g_tLayout.dwCanvasWidth = width;
    g_tLayout.dwCanvasHeight = height;
    g_tLayout.dwVideoPosX = 0;
    g_tLayout.dwVideoPosY = 0;
    g_tLayout.dwVideoWidth = width;
    g_tLayout.dwVideoHeight = height;
    printf("[CAMERA_CHECK] Camera is ACTIVE - First frame captured! Resolution: %dx%d\n", width, height);
    dbg_log("vsrc_init_callback(): width:%d, height:%d \n", width, height);
}

void set_eis(VMF_EIS_INIT_T* ptEisInit)
{
    EIS_T* ptEis = &(gFecDefValue.tEis);

    if (!ptEisInit) {
        printf("[%s] Err: eis init is null.\n", __func__);
        return;
    }

    ptEisInit->pszLensCurveNodesPath = ptEis->pszCurveNodesPath;
    ptEisInit->pszLogPath = NULL;
    ptEisInit->fGyroDataGain = ptEis->fGyroDataGain;
    ptEisInit->dwGridSection = ptEis->dwGridSection;
    ptEisInit->dwMaxGridSection = (ptEis->dwMaxGridSection >= ptEis->dwGridSection)?ptEis->dwMaxGridSection:ptEis->dwGridSection;
    ptEisInit->fCropRatio = ptEis->fCropRatio;
    ptEisInit->dwImageType = ptEis->dwImageType;
    ptEisInit->dwProcessMode = ptEis->dwProcessMode;
    ptEisInit->dwCoordinateTransform[0] = ptEis->dwCoordinateTransform[0];
    ptEisInit->dwCoordinateTransform[1] = ptEis->dwCoordinateTransform[1];
    ptEisInit->dwCoordinateTransform[2] = ptEis->dwCoordinateTransform[2];
    ptEisInit->sqwTimeOffset = ptEis->sqwTimeOffset;
    ptEisInit->bImageRotate180 = ptEis->bImageRotate180;
    ptEisInit->sdwReadoutTimeOffset = ptEis->sdwReadoutTimeOffset;
    ptEisInit->fReadoutTimeRatio = ptEis->fReadoutTimeRatio;
    ptEisInit->bForceOriRs = ptEis->bForceOriRs;
    memcpy(&ptEisInit->tGyroConfig, &ptEis->tGyroConfig, sizeof(VMF_VSRC_GYRO_CONFIG_T));
}

static int init_video_source(HOST_STREAM_INIT_OPT_T* pHostStreamInit)
{
    VMF_VSRC_INITOPT_T tVsrcInitOpt;
    VMF_VSRC_FRONTEND_CONFIG_T tVsrcFrontendConfig;

    memset(&tVsrcInitOpt, 0, sizeof(VMF_VSRC_INITOPT_T));
    memset(&tVsrcFrontendConfig, 0, sizeof(VMF_VSRC_FRONTEND_CONFIG_T));

    if (pHostStreamInit->tSensorConf.dwFecMode != 0) {
        if (loadCalibrateConfig(&pHostStreamInit->tSensorConf, &tVsrcFrontendConfig) == -1) {
            printf("[%s] Err: no calibrate config\n", __func__);
            return -1;
        }
        if (loadFECConfig(&pHostStreamInit->tSensorConf, &tVsrcFrontendConfig) == -1) {
            printf("[%s] Err: no fec config\n", __func__);
            return -1;
        }
    } else {
        if (loadFECConfig(&pHostStreamInit->tSensorConf, &tVsrcFrontendConfig) == -1) {
            printf("[%s] Err: no fec config\n", __func__);
            return -1;
        }
    }
    tVsrcFrontendConfig.tFecInitConfig.eFecMethod = VMF_FEC_METHOD_GTR;
    //! Fusion or Normal mode
    if (pHostStreamInit->tSensorConf.pszFusionConfigPath) {
        tVsrcFrontendConfig.dwSensorConfigCount = 2;
        tVsrcFrontendConfig.apszSensorConfig[0] = pHostStreamInit->tSensorConf.pszSensorConfigPath;
        tVsrcFrontendConfig.apszSensorConfig[1] = pHostStreamInit->tSensorConf.pszFusionConfigPath;
        tVsrcInitOpt.eAppMode = VMF_VSRC_APP_MODE_FUSION;
        printf("[%s] Fusion Mode\n", __func__);
    } else {
        tVsrcFrontendConfig.dwSensorConfigCount = 1;
        tVsrcFrontendConfig.apszSensorConfig[0] = pHostStreamInit->tSensorConf.pszSensorConfigPath;
        tVsrcInitOpt.eAppMode = VMF_VSRC_APP_MODE_NORMAL;
        printf("[%s] Normal Mode\n", __func__);
    }

    tVsrcInitOpt.dwFrontConfigCount = 1;
    tVsrcInitOpt.ptFrontConfig = &tVsrcFrontendConfig;
    tVsrcInitOpt.pszAutoSceneConfig = pHostStreamInit->tSensorConf.pszAutoSceneConfigPath;
    tVsrcInitOpt.pszOutPinPrefix = VENC_VSRC_PIN;

    tVsrcInitOpt.fnInitCallback = vsrc_init_callback;
    tVsrcInitOpt.pszResourceDir = VENC_RESOURCE_DIR;
    tVsrcInitOpt.tEngConfig.dwIfpOutDataType = 1;
    tVsrcInitOpt.tEngConfig.dwIspOutDataType = 1;

    //! Fill EIS configuration
    if (pHostStreamInit->dwEisEnable == 1) {
        tVsrcFrontendConfig.tFecInitConfig.ptEisInit = calloc(1, sizeof(VMF_EIS_INIT_T));
        if (!tVsrcFrontendConfig.tFecInitConfig.ptEisInit) {
            printf("[%s] calloc VMF_EIS_INIT_T fail.\n", __func__);
            pHostStreamInit->dwEisEnable = 0;
        } else {
            set_eis(tVsrcFrontendConfig.tFecInitConfig.ptEisInit);
            if ( tVsrcFrontendConfig.tFecInitConfig.ptEisInit->dwGridSection > 1 ) {
                // Using dma to draw box
                g_dwDrawBoxType = 1;
            }
        }
    }

    g_ptVsrcHandle = VMF_VSRC_Init(&tVsrcInitOpt);
    if (!g_ptVsrcHandle) {
        printf("[%s] VMF_VSRC_Init failed!\n", __func__);
        return -1;
    }
    printf("[CAMERA_CHECK] Video source initialized successfully\n");

    if (VMF_VSRC_Start(g_ptVsrcHandle, NULL) != 0) {
        printf("[%s] VMF_VSRC_Start failed!\n", __func__);
        printf("[CAMERA_CHECK] Camera activation FAILED - VMF_VSRC_Start error\n");
        release_video_source(g_ptVsrcHandle);
        return -1;
    }
    printf("[CAMERA_CHECK] Camera activation SUCCESS - VMF_VSRC_Start completed\n");

    return setup_fec_mode(g_ptVsrcHandle, &g_tLayout, (FEC_MODE)pHostStreamInit->tSensorConf.dwFecMode, pHostStreamInit->dwEisEnable);
}

static int set_video_data(VMF_VDISP_INITOPT_T *ptVideoInit, HOST_STREAM_INIT_OPT_T* pHostStreamInit)
{
    if (!ptVideoInit || !pHostStreamInit) {
        printf("%s failed \n", __func__);
        return -1;
    }

    ptVideoInit->atLayInfo[VMF_VDISP_L0].dwFormat = v4l2_fourcc('Y', 'M', '1', '2');
    ptVideoInit->atLayInfo[VMF_VDISP_L0].dwWidth  = pHostStreamInit->dwVocWidth;
    ptVideoInit->atLayInfo[VMF_VDISP_L0].dwHeight = pHostStreamInit->dwVocHeight;
    ptVideoInit->atLayInfo[VMF_VDISP_L0].dwStride = VMF_64_ALIGN(pHostStreamInit->dwVocWidth);

    ptVideoInit->eFrameMode = VMF_VDISP_FRAME_NORMAL;
    ptVideoInit->eVocID = pHostStreamInit->dwVocID;

    return 0;
}

void set_data_to_yuv(unsigned char* pucYBuff, unsigned int dwWidth, unsigned int dwHeight, POINT_INFO_T tDrawPoint, int iColor)
{
    unsigned int dwOffsetY = 0, dwOffsetU = 0, dwOffsetV = 0, dwPlaneSize = 0;

    dwHeight = VMF_16_ALIGN(dwHeight);
    dwPlaneSize = ((dwWidth * dwHeight) >> 2);
    dwOffsetY = tDrawPoint.dwY * dwWidth + tDrawPoint.dwX;
    dwOffsetU =  dwWidth * dwHeight + (((tDrawPoint.dwY >> 1) * dwWidth) >> 1) + (tDrawPoint.dwX >> 1);
    dwOffsetV = dwOffsetU + dwPlaneSize ;

    if (iColor) {
        pucYBuff[dwOffsetY] = 0x00;
        pucYBuff[dwOffsetU] = 0x00;
        pucYBuff[dwOffsetV] = 0xFF;
    } else {
        pucYBuff[dwOffsetY] = 0xFF;
        pucYBuff[dwOffsetU] = 0x00;
        pucYBuff[dwOffsetV] = 0x00;
    }
}

void draw_line(YUV_BUFF_INFO_T *ptYuvBuffInfo, DRAW_LINE_INFO_T *ptDrawLineInfo, int iColor)
{
    unsigned char *pucBuffY = NULL;
    unsigned int x0 = 0, y0 = 0;
    unsigned int x1 = 0, y1 = 0;
    unsigned int dx = 0, dy = 0;
    int xstep = 0, ystep = 0, nstep = 0, eps = 0;

    if (!ptYuvBuffInfo || !ptYuvBuffInfo->pcYuvBuff)
        return;

    x0 = ptDrawLineInfo->tStartPoint.dwX,
    y0 = ptDrawLineInfo->tStartPoint.dwY;
    x1 = ptDrawLineInfo->tEndPoint.dwX;
    y1 = ptDrawLineInfo->tEndPoint.dwY;

    if (ptDrawLineInfo->dwLineWidth == 0)
        ptDrawLineInfo->dwLineWidth = 1;

    x0 = (x0 >= ptYuvBuffInfo->dwWidth) ? (x0 - ptDrawLineInfo->dwLineWidth) : x0;
    x1 = (x1 >= ptYuvBuffInfo->dwWidth) ? (x1 - ptDrawLineInfo->dwLineWidth) : x1;
    y0 = (y0 >= ptYuvBuffInfo->dwHeight) ? (y0 - ptDrawLineInfo->dwLineWidth) : y0;
    y1 = (y1 >= ptYuvBuffInfo->dwHeight) ? (y1 - ptDrawLineInfo->dwLineWidth) : y1;

    dx = (x0 > x1) ? (x0 - x1) : (x1 - x0);
    dy = (y0 > y1) ? (y0 - y1) : (y1 - y0);

    xstep = (x0 < x1) ? 1 : -1;
    ystep = (y0 < y1) ? 1 : -1;

    POINT_INFO_T draw_point;
    draw_point.dwX = x0;
    draw_point.dwY = y0;

    pucBuffY = ptYuvBuffInfo->pcYuvBuff;

    if (dx > dy) {
        while (nstep <= (int)dx) {
            set_data_to_yuv(pucBuffY, ptYuvBuffInfo->dwWidth, ptYuvBuffInfo->dwHeight, draw_point, iColor);
            eps += dy;
            if ((eps << 1) >= (int)dx) {
                draw_point.dwY += ystep;
                eps -= dx;
            }
            draw_point.dwX += xstep;
            nstep++;
        }
    } else {
        while (nstep <= (int)dy) {
            set_data_to_yuv(pucBuffY, ptYuvBuffInfo->dwWidth, ptYuvBuffInfo->dwHeight, draw_point, iColor);
            eps += dx;
            if ((eps << 1) >= (int)dy) {
                draw_point.dwX += xstep;
                eps -= dy;
            }
            draw_point.dwY += ystep;
            nstep++;
        }
    }
}

void draw_rect(YUV_BUFF_INFO_T* yuvBuffInfo, DETECT_INFO *ptDetInfo, int iColor)
{
    DRAW_LINE_INFO_T drawLineInfo;
    int iLineEndX = 0, iLineEndY = 0;
    int iStartX = 0, iStartY = 0, iWidth = 0, iHeight = 0;

    iStartX = (int)ptDetInfo->dwStartX;
    iStartY = (int)ptDetInfo->dwStartY;
    iWidth = (int)ptDetInfo->dwWidth;
    iHeight = (int)ptDetInfo->dwHeight;

    iLineEndX = iStartX + iWidth;
    if (iLineEndX > (int)yuvBuffInfo->dwWidth)
        iLineEndX = (int)yuvBuffInfo->dwWidth;

    iLineEndY = iStartY + iHeight;
    if (iLineEndY > (int)yuvBuffInfo->dwHeight)
        iLineEndY = (int)yuvBuffInfo->dwHeight;

    drawLineInfo.dwLineWidth = 1;
    drawLineInfo.tStartPoint.dwX = iStartX;
    drawLineInfo.tStartPoint.dwY = iStartY;
    drawLineInfo.tEndPoint.dwX = iLineEndX;
    drawLineInfo.tEndPoint.dwY = iStartY;
    draw_line(yuvBuffInfo, &drawLineInfo, iColor);

    drawLineInfo.tStartPoint.dwX = iStartX;
    drawLineInfo.tStartPoint.dwY = iLineEndY;
    drawLineInfo.tEndPoint.dwX = iLineEndX;
    drawLineInfo.tEndPoint.dwY = iLineEndY;
    draw_line(yuvBuffInfo, &drawLineInfo, iColor);

    drawLineInfo.tStartPoint.dwX = iStartX;
    drawLineInfo.tStartPoint.dwY = iStartY;
    drawLineInfo.tEndPoint.dwX = iStartX;
    drawLineInfo.tEndPoint.dwY = iLineEndY;
    draw_line(yuvBuffInfo, &drawLineInfo, iColor);

    drawLineInfo.tStartPoint.dwX = iLineEndX;
    drawLineInfo.tStartPoint.dwY = iStartY;
    drawLineInfo.tEndPoint.dwX = iLineEndX;
    drawLineInfo.tEndPoint.dwY = iLineEndY;
    draw_line(yuvBuffInfo, &drawLineInfo, iColor);
}

void* kdp2_host_stream_draw_box(void *arg)
{
    HOST_STREAM_INIT_OPT_T* pHostStreamInit = (HOST_STREAM_INIT_OPT_T*)arg;
    unsigned int i = 0;
    YUV_BUFF_INFO_T tYuvInfo;
    SSM_WRITER_INIT_OPTION_T ssm_opt;
    SSM_HANDLE_T* ptSsmWriterHandle = NULL;
    SSM_HANDLE_T* ptSsmReaderHandle = NULL;
    SSM_BUFFER_T tWriterSsmBuffer, tReaderSsmBuffer;
    VMF_VSRC_SSM_OUTPUT_INFO_T vsrc_ssm_reader_info, vsrc_ssm_writer_info;

    VMF_DMA_HANDLE_T* hDma = NULL;
    VMF_DMA_ADDR_T dma_addr;
    VMF_DMA_2DCF_INIT_T Dma2DInit;
    VMF_DMA_DESCRIPTOR_T* ptDma2DDesc = NULL;

    unsigned int dwWidth = pHostStreamInit->tVEncoder[0].dwWidth;
    unsigned int dwHeight = pHostStreamInit->tVEncoder[0].dwHeight;
    char szVsrcPinName[32];

    memset(&ssm_opt, 0, sizeof(SSM_WRITER_INIT_OPTION_T));
    memset(&vsrc_ssm_writer_info, 0, sizeof(VMF_VSRC_SSM_OUTPUT_INFO_T));

    if (!pHostStreamInit->dwNnmSource) {
        if (g_tLayout.dwVideoWidth == dwWidth && g_tLayout.dwVideoHeight == dwHeight) {
            ptSsmReaderHandle = SSM_Reader_Init(VENC_VSRC_PIN"_0");
        } else {
            snprintf(szVsrcPinName, 32, "vsrc_ssm_0_%d_%d", dwWidth, dwHeight);
            ptSsmReaderHandle = SSM_Reader_Init(szVsrcPinName);
        }
    } else {
        ptSsmReaderHandle = SSM_Reader_Init(pHostStreamInit->pszSsmName);
    }
    if (!ptSsmReaderHandle) {
        printf("ERROR: %s() SSM_Reader_Init failed.\n", __func__);
        goto CUSTOMER_RELEASE;
    }

    SSM_Reader_ReturnReceiveBuff(ptSsmReaderHandle, &tReaderSsmBuffer);
    VMF_VSRC_SSM_GetInfo(tReaderSsmBuffer.buffer, &vsrc_ssm_reader_info);
    memcpy(&vsrc_ssm_writer_info, &vsrc_ssm_reader_info, sizeof(VMF_VSRC_SSM_OUTPUT_INFO_T));

    if (pHostStreamInit->dwNnmSource) {
        dwWidth = vsrc_ssm_reader_info.dwWidth;
        dwHeight = vsrc_ssm_reader_info.dwHeight;
    }
    ssm_opt.name = VENC_VSRC_B_PIN;
    ssm_opt.buf_size = ((dwWidth * VMF_16_ALIGN(dwHeight) * 3) >> 1) + VMF_MAX_SSM_HEADER_SIZE;
    ssm_opt.alignment = VMF_ALIGN_TYPE_DEFAULT;
    ssm_opt.pUserData = &vsrc_ssm_writer_info;
    ssm_opt.fp_setup_buffer = ssm_clear_header;
    ptSsmWriterHandle = SSM_Writer_Init(&ssm_opt);
    if (!ptSsmWriterHandle) {
        printf("ERROR: %s() SSM_Writer_Init failed.\n", __func__);
        goto CUSTOMER_RELEASE;
    }
    memset(&tWriterSsmBuffer, 0, sizeof(SSM_BUFFER_T));
    SSM_Writer_SendGetBuff(ptSsmWriterHandle, &tWriterSsmBuffer);

    memset(&Dma2DInit, 0, sizeof(VMF_DMA_2DCF_INIT_T));
    Dma2DInit.dwProcessCbCr = 1;
    Dma2DInit.dwSrcFormatFlag = vsrc_ssm_reader_info.dwType;
    ptDma2DDesc = VMF_DMA_Descriptor_Create(DMA_2D, &Dma2DInit);
    if (!ptDma2DDesc) {
        printf("ERROR: %s() VMF_DMA_Descriptor_Create failed.\n", __func__);
        goto CUSTOMER_RELEASE;
    }

    hDma = VMF_DMA_Init(1,128);
    if (!hDma) {
        printf("ERROR: %s() VMF_DMA_Init failed.\n", __func__);
        goto CUSTOMER_RELEASE;
    }

    while (!g_iTerminate) {
        SSM_Reader_ReturnReceiveBuff(ptSsmReaderHandle, &tReaderSsmBuffer);
        VMF_VSRC_SSM_GetInfo(tReaderSsmBuffer.buffer, &vsrc_ssm_reader_info);

        memcpy(tWriterSsmBuffer.buffer, tReaderSsmBuffer.buffer, sizeof(VMF_FRAME_INFO_T));
        memset(&dma_addr, 0, sizeof(VMF_DMA_ADDR_T));

        dma_addr.dwCopyWidth = dwWidth;
        dma_addr.dwCopyHeight = dwHeight;
        dma_addr.pbySrcYPhysAddr = tReaderSsmBuffer.buffer_phys_addr + vsrc_ssm_reader_info.dwOffset[0];
        dma_addr.pbySrcCbPhysAddr = tReaderSsmBuffer.buffer_phys_addr + vsrc_ssm_reader_info.dwOffset[1];
        dma_addr.pbySrcCrPhysAddr = tReaderSsmBuffer.buffer_phys_addr + vsrc_ssm_reader_info.dwOffset[2];
        dma_addr.dwSrcStride = vsrc_ssm_reader_info.dwYStride;

        dma_addr.pbyDstYPhysAddr = tWriterSsmBuffer.buffer_phys_addr + VMF_MAX_SSM_HEADER_SIZE;
        dma_addr.pbyDstCbPhysAddr = dma_addr.pbyDstYPhysAddr  + vsrc_ssm_reader_info.dwYSize;
        dma_addr.pbyDstCrPhysAddr = dma_addr.pbyDstCbPhysAddr + vsrc_ssm_reader_info.dwUVSize;
        dma_addr.dwDstStride = vsrc_ssm_reader_info.dwYStride;
        VMF_DMA_Descriptor_Update_Addr(ptDma2DDesc, &dma_addr);

        if (0 != VMF_DMA_Setup(hDma, &ptDma2DDesc, 1)) {
            printf("ERROR: %s() VMF_DMA_Setup failed.\n", __func__);
            goto CUSTOMER_RELEASE;
        }
        VMF_DMA_Process(hDma);

        if (g_dwResultCounts != 0) {
            tYuvInfo.pcYuvBuff = tWriterSsmBuffer.buffer + VMF_MAX_SSM_HEADER_SIZE;;
            tYuvInfo.dwWidth = dwWidth;
            tYuvInfo.dwHeight = dwHeight;
            for (i = 0 ; i < g_dwResultCounts ; i++) {
                draw_rect(&tYuvInfo, &g_atDrawInfo[i], 1);
            }
            MemBroker_CacheFlush(tWriterSsmBuffer.buffer + VMF_MAX_SSM_HEADER_SIZE, sizeof(char) * ((vsrc_ssm_reader_info.dwYSize * 3) >> 1));
        }
        SSM_Writer_SendGetBuff(ptSsmWriterHandle, &tWriterSsmBuffer);
    }

CUSTOMER_RELEASE:
    if (hDma)
        VMF_DMA_Release(hDma);

    if (ptDma2DDesc)
        VMF_DMA_Descriptor_Destroy(ptDma2DDesc);

    if (ptSsmReaderHandle) {
        SSM_Reader_ReturnBuff(ptSsmReaderHandle, &tReaderSsmBuffer);
        SSM_Release(ptSsmReaderHandle);
    }

    if (ptSsmWriterHandle)
        SSM_Release(ptSsmWriterHandle);

    return NULL;
}

int init_video_display(HOST_STREAM_INIT_OPT_T* pHostStreamInit)
{
    VMF_VDISP_INITOPT_T tDisplayOpt;
    memset(&tDisplayOpt, 0, sizeof(VMF_VDISP_INITOPT_T));
    set_video_data(&tDisplayOpt, pHostStreamInit);
    if (pHostStreamInit->dwVocWidth != pHostStreamInit->tVEncoder[0].dwWidth ||
        pHostStreamInit->dwVocHeight != pHostStreamInit->tVEncoder[0].dwHeight) {
        printf("[WARNING] voc resolution doesn't match main stream!! (%ux%u)!=(%ux%u)\n", pHostStreamInit->tVEncoder[0].dwWidth, pHostStreamInit->tVEncoder[0].dwHeight, pHostStreamInit->dwVocWidth, pHostStreamInit->dwVocHeight);
    }

    g_ptDisplayHandle = VMF_VDISP_Init(&tDisplayOpt);
    if (!g_ptDisplayHandle) {
        printf("%s init vdisp failed \n", __func__);
        return -1;
    }
    VMF_VDISP_Set_SramSize(g_ptDisplayHandle, 640, 320, 320, 0, 0, 0, 0, 0, 0, 0, 0, 16);
    return 0;
}

static VMF_BIND_CONTEXT_T* init_bind(void* hVideoSource)
{
    //! init video bind
    VMF_BIND_INITOPT_T tBindOpt;
    memset(&tBindOpt, 0, sizeof(VMF_BIND_INITOPT_T));
    tBindOpt.dwSrcOutputIndex = 0;
    tBindOpt.ptSrcHandle = hVideoSource;
    tBindOpt.pfnQueryFunc = (VMF_BIND_QUERY_FUNC) VMF_VSRC_GetInfo;
    tBindOpt.pfnIspFunc = (VMF_BIND_CONFIG_ISP_FUNC) VMF_VSRC_ConfigISP;
    return VMF_BIND_Init(&tBindOpt);
}

static void release_bind(VMF_BIND_CONTEXT_T* pBind)
{
    VMF_BIND_Release(pBind);
}

static int Custom_Roi_BIND_Request(VMF_BIND_CONTEXT_T* ptContext, unsigned int dwWidth, unsigned int dwHeight,
    unsigned int dwStride __attribute__((unused)), float fFps __attribute__((unused)), VMF_SRC_CONNECT_INFO_T* ptConnectInfo)
{
    if (!ptContext) {
        return -1;
    }

    ptConnectInfo->bConnectIfp = 0;
    ptConnectInfo->bDisableSharedOsd = 0;
    ptConnectInfo->bUnregister = 0;
    ptConnectInfo->bUseResizedSrc = 0;
    ptConnectInfo->dwDataType = 0;
    ptConnectInfo->dwSrcWidth = dwWidth;
    ptConnectInfo->dwSrcHeight = dwHeight;
    ptConnectInfo->dwSrcYStride = dwWidth;
    ptConnectInfo->dwSrcUVStride = ptConnectInfo->dwSrcYStride>>1;
    memcpy(ptConnectInfo->szSrcPin, VENC_VSRC_C_PIN, strlen(VENC_VSRC_C_PIN));

    return 0;
}

static int Custom_Main_BIND_Request(VMF_BIND_CONTEXT_T* ptContext, unsigned int dwWidth, unsigned int dwHeight,
    unsigned int dwStride __attribute__((unused)), float fFps __attribute__((unused)), VMF_SRC_CONNECT_INFO_T* ptConnectInfo)
{
    if (!ptContext) {
        return -1;
    }

    ptConnectInfo->bConnectIfp = 0;
    ptConnectInfo->bDisableSharedOsd = 0;
    ptConnectInfo->bUnregister = 0;
    ptConnectInfo->bUseResizedSrc = 0;
    ptConnectInfo->dwDataType = 0;
    ptConnectInfo->dwSrcWidth = dwWidth;
    ptConnectInfo->dwSrcHeight = dwHeight;
    ptConnectInfo->dwSrcYStride = dwWidth;
    ptConnectInfo->dwSrcUVStride = ptConnectInfo->dwSrcYStride>>1;
    memcpy(ptConnectInfo->szSrcPin, VENC_VSRC_B_PIN, strlen(VENC_VSRC_B_PIN));
    return 0;
}

static int init_output_srb(const char* pcName, unsigned int dwBufNumber, unsigned int dwBufSize, VMF_VENC_OUT_SRB_T** pptVencOutputSRB)
{
    VMF_VENC_OUT_SRB_INITOPT_T tSrbInitOpt;
    memset(&tSrbInitOpt, 0, sizeof(VMF_VENC_OUT_SRB_INITOPT_T));

    tSrbInitOpt.pszSrbName = pcName;
    tSrbInitOpt.dwSrbNum = dwBufNumber;
    tSrbInitOpt.dwSrbSize = dwBufSize;

    if (0 != VMF_VENC_OUT_SRB_Init(pptVencOutputSRB, &tSrbInitOpt)) {
        printf("[%s] VMF_VENC_OUT_SRB_Init failed!!\n", __func__);
        return -1;
    }

    return 0;
}

static void release_video_encoder(VMF_VENC_HANDLE_T* ptVencHandle, VMF_VENC_OUT_SRB_T** pptVencOutputSRB)
{
    printf("[VIDEO_ENCODER] Releasing video encoder and SRB buffers\n");
    VMF_VENC_Release(ptVencHandle);
    VMF_VENC_OUT_SRB_Release(pptVencOutputSRB);
    printf("[VIDEO_ENCODER] Video encoder resources released\n");
}

static VMF_VENC_HANDLE_T* init_video_encoder(VEncoder tStream, VMF_VENC_OUT_SRB_T* ptVencOutputSRB,
    bool bKeepRatio, VMF_BIND_CONTEXT_T *ptBind, unsigned int dwBindMode)
{
    VMF_VENC_HANDLE_T* ptVencHandle = NULL;
    VMF_VENC_CONFIG_T tVencConfig;
    VMF_H4E_CONFIG_T tH4e_config = {
        VMF_H264ENC_HIGH,               // eProfile
        tStream.dwQp,                   // Qp
        tStream.dwBitrate,              // Bitrate
        tStream.fFps,                   // Fps
        tStream.dwGop,                  // Gop
        tStream.dwMinIQp,               // MinIQp
        tStream.dwMaxIQp,               // MaxIQp
        tStream.dwMinPQp,               // MinPQp
        tStream.dwMaxPQp,               // MaxPQp
        0,
    };

    VMF_H5E_CONFIG_T tH5e_config = {
        VMF_H265ENC_MAIN,               // eProfile
        tStream.dwQp,                   // Qp
        tStream.dwBitrate,              // Bitrate
        tStream.fFps,                   // Fps
        tStream.dwGop,                  // Gop
        tStream.dwMinIQp,               // MinIQp
        tStream.dwMaxIQp,               // MaxIQp
        tStream.dwMinPQp,               // MinPQp
        tStream.dwMaxPQp,               // MaxPQp
        2,                              // I frame type  0: Non-IRAP 1: CRA 2: IDR
    };

    VMF_JE_CONFIG_T tJe_config = {
        tStream.dwQp,                   // Qp
        0,                              // EnableThumbnail
        0,                              // ThumbnailQp
        0,                              // JfifHdr
        tStream.dwBitrate,              // Bitrate
        tStream.fFps                    // Fps
    };

    memset(&tVencConfig, 0, sizeof(VMF_VENC_CONFIG_T));
    tVencConfig.dwEncWidth = tStream.dwWidth;
    tVencConfig.dwEncHeight = tStream.dwHeight;
    tVencConfig.bConnectIfp = 0;
    printf("[%s] enc :%d, %d \n", __func__, tStream.dwWidth, tStream.dwHeight);
    switch (tStream.eCodecType) {
        case VMF_VENC_CODEC_TYPE_H264:
            tVencConfig.eCodecType = VMF_VENC_CODEC_TYPE_H264;
            tVencConfig.pCodecConfig = &tH4e_config;
            break;

        case VMF_VENC_CODEC_TYPE_H265:
            tVencConfig.eCodecType = VMF_VENC_CODEC_TYPE_H265;
            tVencConfig.pCodecConfig = &tH5e_config;
            break;

        case VMF_VENC_CODEC_TYPE_MJPG:
            tVencConfig.eCodecType = VMF_VENC_CODEC_TYPE_MJPG;
            tVencConfig.pCodecConfig = &tJe_config;
            break;

        default:
            printf("[%s] Invalid Codec Type\n", __func__);
            return NULL;
    }

    VMF_VENC_OUT_SRB_Setup_Config(&tVencConfig, tVencConfig.eCodecType, tVencConfig.pCodecConfig, ptVencOutputSRB);

    tVencConfig.pBind = ptBind;
    if (dwBindMode == 1) {
        tVencConfig.fnSrcConnectFunc = (VMF_SRC_CONNECT_FUNC) Custom_Roi_BIND_Request;
        printf("[VIDEO_ENCODER] Using ROI bind mode for encoder %dx%d\n", tStream.dwWidth, tStream.dwHeight);
    } else if(dwBindMode == 2) {
        tVencConfig.fnSrcConnectFunc = (VMF_SRC_CONNECT_FUNC) Custom_Main_BIND_Request;
        printf("[VIDEO_ENCODER] Using Main bind mode for encoder %dx%d\n", tStream.dwWidth, tStream.dwHeight);
    } else {
        tVencConfig.fnSrcConnectFunc = (VMF_SRC_CONNECT_FUNC) VMF_BIND_Request;
        tVencConfig.bKeepRatio = bKeepRatio;
        printf("[VIDEO_ENCODER] Using standard bind mode for encoder %dx%d, KeepRatio: %s\n", 
               tStream.dwWidth, tStream.dwHeight, bKeepRatio ? "Yes" : "No");
    }
    
    printf("[VIDEO_ENCODER] Initializing video encoder - Resolution: %dx%d, Codec: %s, Bitrate: %d, FPS: %.1f\n", 
           tStream.dwWidth, tStream.dwHeight, 
           (tStream.eCodecType == VMF_VENC_CODEC_TYPE_H264) ? "H264" : 
           (tStream.eCodecType == VMF_VENC_CODEC_TYPE_H265) ? "H265" : "MJPEG",
           tStream.dwBitrate, tStream.fFps);
    
    ptVencHandle = VMF_VENC_Init(&tVencConfig);
    if (!ptVencHandle) {
        printf("[%s] VMF_VENC_Init() failed\n", __func__);
        printf("[VIDEO_ENCODER] Video encoder initialization FAILED for resolution %dx%d\n", tStream.dwWidth, tStream.dwHeight);
        return NULL;
    }
    printf("[VIDEO_ENCODER] Video encoder initialized successfully - Resolution: %dx%d\n", tStream.dwWidth, tStream.dwHeight);

    VMF_VENC_ProduceStreamHdr(ptVencHandle);
    printf("[VIDEO_ENCODER] Stream header generated for encoder %dx%d\n", tStream.dwWidth, tStream.dwHeight);

    return ptVencHandle;
}

static int init_output_scm(const char* pcName, unsigned int dwBufSize, VMF_VENC_OUT_SCM_T** pptVencOutputSCM)
{
	VMF_VENC_OUT_SCM_INITOPT_T tScmInitOpt;
    memset(&tScmInitOpt, 0, sizeof(VMF_VENC_OUT_SCM_INITOPT_T));
    tScmInitOpt.szScmName = pcName;
    tScmInitOpt.dwChkSize = dwBufSize/3;
    tScmInitOpt.dwBufSize = dwBufSize;
    tScmInitOpt.bBlock = 1;
    tScmInitOpt.bLimit = 1;
    if (0 != VMF_VENC_OUT_SCM_Init(pptVencOutputSCM, &tScmInitOpt)) {
        printf("[%s] VMF_VENC_OUT_SCM_Init failed!!\n", __func__);
        return -1;
    }
    return 0;
}

static void release_video_encoder_scm(VMF_VENC_HANDLE_T* ptVencHandle, VMF_VENC_OUT_SCM_T** pptVencOutputSCM)
{
    printf("[VIDEO_ENCODER_SCM] Releasing SCM video encoder and buffers\n");
    VMF_VENC_Release(ptVencHandle);
    VMF_VENC_OUT_SCM_Release(pptVencOutputSCM);
    printf("[VIDEO_ENCODER_SCM] SCM video encoder resources released\n");
}

static VMF_VENC_HANDLE_T* init_video_encoder_scm(VEncoder tStream, VMF_VENC_OUT_SCM_T* ptVencOutputSCM,
    bool bKeepRatio, VMF_BIND_CONTEXT_T *ptBind, unsigned int dwBindMode)
{
    VMF_VENC_HANDLE_T* ptVencHandle = NULL;
    VMF_VENC_CONFIG_T tVencConfig;
    VMF_H4E_CONFIG_T tH4e_config = {
        VMF_H264ENC_HIGH,               // eProfile
        tStream.dwQp,                   // Qp
        tStream.dwBitrate,              // Bitrate
        tStream.fFps,                   // Fps
        tStream.dwGop,                  // Gop
        tStream.dwMinIQp,               // MinIQp
        tStream.dwMaxIQp,               // MaxIQp
        tStream.dwMinPQp,               // MinPQp
        tStream.dwMaxPQp,               // MaxPQp
        0,
    };

    VMF_H5E_CONFIG_T tH5e_config = {
        VMF_H265ENC_MAIN,               // eProfile
        tStream.dwQp,                   // Qp
        tStream.dwBitrate,              // Bitrate
        tStream.fFps,                   // Fps
        tStream.dwGop,                  // Gop
        tStream.dwMinIQp,               // MinIQp
        tStream.dwMaxIQp,               // MaxIQp
        tStream.dwMinPQp,               // MinPQp
        tStream.dwMaxPQp,               // MaxPQp
        2,                              // I frame type  0: Non-IRAP 1: CRA 2: IDR
    };

    VMF_JE_CONFIG_T tJe_config = {
        tStream.dwQp,					// Qp
        0,								// EnableThumbnail
        0,								// ThumbnailQp
        0,								// JfifHdr
        tStream.dwBitrate,				// Bitrate
        tStream.fFps					// Fps
    };

    memset(&tVencConfig, 0, sizeof(VMF_VENC_CONFIG_T));
    tVencConfig.dwEncWidth = tStream.dwWidth;
    tVencConfig.dwEncHeight = tStream.dwHeight;
    tVencConfig.bConnectIfp = 0;
    printf("[%s] enc :%d, %d \n", __func__, tStream.dwWidth, tStream.dwHeight);
    switch (tStream.eCodecType) {
        case VMF_VENC_CODEC_TYPE_H264:
            tVencConfig.eCodecType = VMF_VENC_CODEC_TYPE_H264;
            tVencConfig.pCodecConfig = &tH4e_config;
            break;

        case VMF_VENC_CODEC_TYPE_H265:
            tVencConfig.eCodecType = VMF_VENC_CODEC_TYPE_H265;
            tVencConfig.pCodecConfig = &tH5e_config;
            break;

        case VMF_VENC_CODEC_TYPE_MJPG:
            tVencConfig.eCodecType = VMF_VENC_CODEC_TYPE_MJPG;
            tVencConfig.pCodecConfig = &tJe_config;
            break;

        default:
            printf("[%s] Invalid Codec Type\n", __func__);
            return NULL;
    }

    VMF_VENC_OUT_SCM_Setup_Config(&tVencConfig, tVencConfig.eCodecType, tVencConfig.pCodecConfig, ptVencOutputSCM);

    tVencConfig.pBind = ptBind;
    if (dwBindMode == 1) {
        tVencConfig.fnSrcConnectFunc = (VMF_SRC_CONNECT_FUNC) Custom_Roi_BIND_Request;
        printf("[VIDEO_ENCODER_SCM] Using ROI bind mode for SCM encoder %dx%d\n", tStream.dwWidth, tStream.dwHeight);
    } else if(dwBindMode == 2) {
        tVencConfig.fnSrcConnectFunc = (VMF_SRC_CONNECT_FUNC) Custom_Main_BIND_Request;
        printf("[VIDEO_ENCODER_SCM] Using Main bind mode for SCM encoder %dx%d\n", tStream.dwWidth, tStream.dwHeight);
    } else {
        tVencConfig.fnSrcConnectFunc = (VMF_SRC_CONNECT_FUNC) VMF_BIND_Request;
        tVencConfig.bKeepRatio = bKeepRatio;
        printf("[VIDEO_ENCODER_SCM] Using standard bind mode for SCM encoder %dx%d, KeepRatio: %s\n", 
               tStream.dwWidth, tStream.dwHeight, bKeepRatio ? "Yes" : "No");
    }
    
    printf("[VIDEO_ENCODER_SCM] Initializing SCM video encoder - Resolution: %dx%d, Codec: %s, Bitrate: %d, FPS: %.1f\n", 
           tStream.dwWidth, tStream.dwHeight, 
           (tStream.eCodecType == VMF_VENC_CODEC_TYPE_H264) ? "H264" : 
           (tStream.eCodecType == VMF_VENC_CODEC_TYPE_H265) ? "H265" : "MJPEG",
           tStream.dwBitrate, tStream.fFps);
    
    ptVencHandle = VMF_VENC_Init(&tVencConfig);
    if (!ptVencHandle) {
        printf("[%s] VMF_VENC_Init() failed\n", __func__);
        printf("[VIDEO_ENCODER_SCM] SCM video encoder initialization FAILED for resolution %dx%d\n", tStream.dwWidth, tStream.dwHeight);
        return NULL;
    }
    printf("[VIDEO_ENCODER_SCM] SCM video encoder initialized successfully - Resolution: %dx%d\n", tStream.dwWidth, tStream.dwHeight);

    VMF_VENC_ProduceStreamHdr(ptVencHandle);
    printf("[VIDEO_ENCODER_SCM] SCM stream header generated for encoder %dx%d\n", tStream.dwWidth, tStream.dwHeight);

    return ptVencHandle;
}

void ssm_clear_header(unsigned char* virt_addr, unsigned int buf_size, void* pUserData)
{
    VMF_VSRC_SSM_OUTPUT_INFO_T* vsrc_ssm_writer_info = (VMF_VSRC_SSM_OUTPUT_INFO_T*) pUserData;

    if (buf_size > VMF_MAX_SSM_HEADER_SIZE)
        memset(virt_addr, 0, VMF_MAX_SSM_HEADER_SIZE);

    VMF_VSRC_SSM_SetInfo(virt_addr, vsrc_ssm_writer_info);
}

static void msg_callback(MsgContext *ptMsgContext, void *pUserData)
{
    HOST_STREAM_INIT_OPT_T *pHostStreamInit = (HOST_STREAM_INIT_OPT_T*)pUserData;
    printf("ptMsgContext->pszHost=%s, ptMsgContext->pszCmd=%s \n", ptMsgContext->pszHost, ptMsgContext->pszCmd);

    if (!strncasecmp(ptMsgContext->pszHost, "encoder", 7)) {
        int stream_num = atoi((ptMsgContext->pszHost+7));
        printf("[streamer_msg] msg_context->host= %s, number: %d\n", ptMsgContext->pszHost, stream_num);

        if (!strcasecmp(ptMsgContext->pszCmd, "start")) {
            printf("[VIDEO_ENCODER] Received START command for encoder%d (count: %d->%d)\n", 
                   stream_num, pHostStreamInit->tVEncoder[stream_num].dwAliveCount, 
                   pHostStreamInit->tVEncoder[stream_num].dwAliveCount + 1);
            if (++pHostStreamInit->tVEncoder[stream_num].dwAliveCount == 1) {
                VMF_VENC_Start(pHostStreamInit->tVEncoder[stream_num].ptHandle);
                printf("[VIDEO_ENCODER] Video encoder%d STARTED - Now encoding and streaming\n", stream_num);
            }
        } else if (!strcasecmp(ptMsgContext->pszCmd, "stop")) {
            if (pHostStreamInit->tVEncoder[stream_num].dwAliveCount) {
                printf("[VIDEO_ENCODER] Received STOP command for encoder%d (count: %d->%d)\n", 
                       stream_num, pHostStreamInit->tVEncoder[stream_num].dwAliveCount, 
                       pHostStreamInit->tVEncoder[stream_num].dwAliveCount - 1);
                if (--pHostStreamInit->tVEncoder[stream_num].dwAliveCount == 0) {
                    VMF_VENC_Stop(pHostStreamInit->tVEncoder[stream_num].ptHandle);
                    printf("[VIDEO_ENCODER] Video encoder%d STOPPED - No longer encoding\n", stream_num);
                }
            }
        } else if (!strcasecmp(ptMsgContext->pszCmd, "forceCI")) {
            printf("[VIDEO_ENCODER] Force I-frame header generation for encoder%d\n", stream_num);
            VMF_VENC_ProduceStreamHdr(pHostStreamInit->tVEncoder[stream_num].ptHandle);
        } else if (!strcasecmp(ptMsgContext->pszCmd, "forceIntra")) {
            printf("[VIDEO_ENCODER] Force I-frame for encoder%d\n", stream_num);
            VMF_VENC_SetIntra(pHostStreamInit->tVEncoder[stream_num].ptHandle);
        }
    } else if (!strcasecmp(ptMsgContext->pszHost, "live_vdisp")) {
        if (g_dwVocEnable) {
            if (!strcasecmp(ptMsgContext->pszCmd, "mirror")) {
                unsigned int bMirrorEn = *(unsigned int *) ptMsgContext->pbyData;
                VMF_VDISP_SetMirror(g_ptDisplayHandle, bMirrorEn);
            }
            if (!strcasecmp(ptMsgContext->pszCmd, "flip")) {
                unsigned int bFlipEn = *(unsigned int *) ptMsgContext->pbyData;
                VMF_VDISP_SetFlip(g_ptDisplayHandle, bFlipEn);
            }
        }
    } else if ( !strcasecmp(ptMsgContext->pszHost, SR_MODULE_NAME) ) {
        if ( !strcasecmp(ptMsgContext->pszCmd, SUSPEND_CMD) ) {
            pthread_mutex_lock(&pHostStreamInit->tSuspendpMutex);
            pHostStreamInit->bSuspend = 1;
            pthread_mutex_unlock(&pHostStreamInit->tSuspendpMutex);

            for (unsigned int i=0;i<pHostStreamInit->dwEncodeStreamCount;i++) {
                VMF_VENC_Suspend(pHostStreamInit->tVEncoder[i].ptHandle);
            }
            VMF_VSRC_Suspend(g_ptVsrcHandle);
            VMF_NNM_Fifoq_Manager_Suspend();

            if (!pHostStreamInit->dwVocEnable)
                MsgBroker_SuspendAckMsg();
        } else if ( !strcasecmp(ptMsgContext->pszCmd, RESUME_CMD) ) {
            VMF_VSRC_Resume(g_ptVsrcHandle);
            for (unsigned int i=0;i<pHostStreamInit->dwEncodeStreamCount;i++) {
                VMF_VENC_Resume(pHostStreamInit->tVEncoder[i].ptHandle);
            }
            VMF_NNM_Fifoq_Manager_Resume();

            pthread_mutex_lock(&pHostStreamInit->tSuspendpMutex);
            pHostStreamInit->bSuspend = 0;
            pthread_cond_signal(&pHostStreamInit->tSuspendCond);
            pthread_mutex_unlock(&pHostStreamInit->tSuspendpMutex);
        }
    }

    if (ptMsgContext->bHasResponse)
        ptMsgContext->dwDataSize = 0;
}

void *kdp2_host_video_thread(void *arg)
{
    HOST_STREAM_INIT_OPT_T* pHostStreamInit = (HOST_STREAM_INIT_OPT_T*)arg;
    MsgBroker_RegisterMsg(VENC_CMD_FIFO);
    MsgBroker_Run(VENC_CMD_FIFO, msg_callback, pHostStreamInit, &g_iTerminate);
    MsgBroker_UnRegisterMsg();
    return NULL;
}

void* kdp2_host_roi_image_thread(void *arg)
{
    HOST_STREAM_INIT_OPT_T* pHostStreamInit = (HOST_STREAM_INIT_OPT_T*)arg;

    unsigned int dwRoiImageWidth = pHostStreamInit->tVEncoder[pHostStreamInit->dwInferenceStream].dwWidth;
    unsigned int dwRoiImageHeight = pHostStreamInit->tVEncoder[pHostStreamInit->dwInferenceStream].dwHeight;
    unsigned int dwRoiStartX = pHostStreamInit->dwRoiX;
    unsigned int dwRoiStartY = pHostStreamInit->dwRoiY;

    //! init ssm reader & writer
    SSM_WRITER_INIT_OPTION_T ssm_opt;
    SSM_HANDLE_T *ptSsmWriterHandle = NULL, *ptSsmReaderHandle = NULL;
    SSM_BUFFER_T tWriterSsmBuffer, tReaderSsmBuffer;
    VMF_VSRC_SSM_OUTPUT_INFO_T vsrc_ssm_reader_info, vsrc_ssm_writer_info;

    //! init DMA hander, 2D descriptor
    VMF_DMA_HANDLE_T* hDma = NULL;
    VMF_DMA_ADDR_T dma_addr;
    VMF_DMA_2DCF_INIT_T Dma2DInit;
    VMF_DMA_DESCRIPTOR_T* ptDma2DDesc = NULL;

    // memset the uninitialized data structures here to avoid UNINIT case warned by Coverity.
    memset(&ssm_opt, 0, sizeof(SSM_WRITER_INIT_OPTION_T));
    memset(&tWriterSsmBuffer, 0, sizeof(SSM_BUFFER_T));
    memset(&vsrc_ssm_writer_info, 0, sizeof(VMF_VSRC_SSM_OUTPUT_INFO_T));
    memset(&vsrc_ssm_reader_info, 0, sizeof(VMF_VSRC_SSM_OUTPUT_INFO_T));
    memset(&Dma2DInit, 0, sizeof(VMF_DMA_2DCF_INIT_T));

    vsrc_ssm_writer_info.dwYStride = dwRoiImageWidth;
    vsrc_ssm_writer_info.dwYSize = vsrc_ssm_writer_info.dwYStride*dwRoiImageHeight;
    vsrc_ssm_writer_info.dwUVSize = vsrc_ssm_writer_info.dwYSize>>2;
    vsrc_ssm_writer_info.dwOffset[0] = VMF_MAX_SSM_HEADER_SIZE;
    vsrc_ssm_writer_info.dwOffset[1] = vsrc_ssm_writer_info.dwOffset[0] + vsrc_ssm_writer_info.dwYSize;
    vsrc_ssm_writer_info.dwOffset[2] = vsrc_ssm_writer_info.dwOffset[1] + vsrc_ssm_writer_info.dwUVSize;
    vsrc_ssm_writer_info.dwWidth = dwRoiImageWidth;
    vsrc_ssm_writer_info.dwHeight = dwRoiImageHeight;

    ssm_opt.name = VENC_VSRC_C_PIN;
    ssm_opt.buf_size = dwRoiImageWidth*dwRoiImageHeight*3/2 + VMF_MAX_SSM_HEADER_SIZE;
    ssm_opt.alignment = VMF_ALIGN_TYPE_DEFAULT;
    ssm_opt.pUserData = &vsrc_ssm_writer_info;
    ssm_opt.fp_setup_buffer = ssm_clear_header;
    ptSsmWriterHandle = SSM_Writer_Init(&ssm_opt);
    if (!ptSsmWriterHandle) {
        printf("%s() failed, SSM_Reader_Init failed!\n", __func__);
        goto EXIT_ROI_IMAGE_THREAD;
    }
    SSM_Writer_SendGetBuff(ptSsmWriterHandle, &tWriterSsmBuffer);

    ptSsmReaderHandle = SSM_Reader_Init(VENC_VSRC_PIN"_0");
    if (!ptSsmReaderHandle) {
        printf("%s() failed, SSM_Reader_Init failed!\n", __func__);
        goto EXIT_ROI_IMAGE_THREAD;
    }
    SSM_Reader_ReturnReceiveBuff(ptSsmReaderHandle, &tReaderSsmBuffer);
    VMF_VSRC_SSM_GetInfo(tReaderSsmBuffer.buffer, &vsrc_ssm_reader_info);
    if ((vsrc_ssm_reader_info.dwWidth < (dwRoiImageWidth+dwRoiStartX)) ||
        (vsrc_ssm_reader_info.dwHeight < (dwRoiImageHeight+dwRoiStartY))) {
        printf("%s() failed, ROI window w %u h %u larger than main stream w %u h %u! \n",
            __func__, dwRoiImageWidth+dwRoiStartX, dwRoiImageHeight+dwRoiStartY, vsrc_ssm_reader_info.dwWidth, vsrc_ssm_reader_info.dwHeight);;
        goto EXIT_ROI_IMAGE_THREAD;
    }

    //create a DMA Descriptor with specified DMA mode
    Dma2DInit.dwProcessCbCr = 1;
    Dma2DInit.dwSrcFormatFlag = vsrc_ssm_reader_info.dwType;
    ptDma2DDesc = VMF_DMA_Descriptor_Create(DMA_2D, &Dma2DInit);
    if (!ptDma2DDesc) {
        printf("%s() failed, VMF_DMA_Descriptor_Create failed!\n", __func__);
        goto EXIT_ROI_IMAGE_THREAD;
    }

    //initilizing a DMA handle
    hDma = VMF_DMA_Init(1,128);
    if (!hDma) {
        printf("%s() failed, VMF_DMA_Init failed!\n", __func__);
        goto EXIT_ROI_IMAGE_THREAD;
    }

    dwRoiStartX = VMF_16_ALIGN(dwRoiStartX);
    dwRoiStartY = VMF_8_ALIGN(dwRoiStartY);

    while (!g_iTerminate)
    {
        SSM_Reader_ReturnReceiveBuff(ptSsmReaderHandle, &tReaderSsmBuffer);
        VMF_VSRC_SSM_GetInfo(tReaderSsmBuffer.buffer, &vsrc_ssm_reader_info);

        memcpy(tWriterSsmBuffer.buffer, tReaderSsmBuffer.buffer, sizeof(VMF_FRAME_INFO_T));

        /*2D DMA*/
        //update source and destination address
        memset(&dma_addr, 0, sizeof(VMF_DMA_ADDR_T));
        dma_addr.dwCopyWidth = dwRoiImageWidth;
        dma_addr.dwCopyHeight = dwRoiImageHeight;
        dma_addr.pbySrcYPhysAddr = tReaderSsmBuffer.buffer_phys_addr + vsrc_ssm_reader_info.dwOffset[0] + dwRoiStartY*vsrc_ssm_reader_info.dwYStride + dwRoiStartX;
        dma_addr.pbySrcCbPhysAddr = tReaderSsmBuffer.buffer_phys_addr + vsrc_ssm_reader_info.dwOffset[1] + dwRoiStartY*vsrc_ssm_reader_info.dwYStride/4 + dwRoiStartX/2;
        dma_addr.pbySrcCrPhysAddr = tReaderSsmBuffer.buffer_phys_addr + vsrc_ssm_reader_info.dwOffset[2] + dwRoiStartY*vsrc_ssm_reader_info.dwYStride/4 + dwRoiStartX/2;
        dma_addr.dwSrcStride = vsrc_ssm_reader_info.dwYStride;

        dma_addr.pbyDstYPhysAddr = tWriterSsmBuffer.buffer_phys_addr + VMF_MAX_SSM_HEADER_SIZE;
        dma_addr.pbyDstCbPhysAddr = dma_addr.pbyDstYPhysAddr  + dwRoiImageWidth* dwRoiImageHeight;
        dma_addr.pbyDstCrPhysAddr = dma_addr.pbyDstCbPhysAddr + dwRoiImageWidth* dwRoiImageHeight/4;
        dma_addr.dwDstStride = dwRoiImageWidth;
        VMF_DMA_Descriptor_Update_Addr(ptDma2DDesc, &dma_addr);

        if ( 0 != VMF_DMA_Setup(hDma, &ptDma2DDesc, 1)) {
            fprintf(stderr, "VMF_DMA_Setup failed!\n");
        }

        //start processing
        VMF_DMA_Process(hDma);

        SSM_Writer_SendGetBuff(ptSsmWriterHandle, &tWriterSsmBuffer);
    }

EXIT_ROI_IMAGE_THREAD:

    //free DMA handle
    if (hDma)
        VMF_DMA_Release(hDma);
    //free DMA descriptor
    if (ptDma2DDesc)
        VMF_DMA_Descriptor_Destroy(ptDma2DDesc);

    if (ptSsmReaderHandle) {
        SSM_Reader_ReturnBuff(ptSsmReaderHandle, &tReaderSsmBuffer);
        SSM_Release(ptSsmReaderHandle);
    }
    if (ptSsmWriterHandle) {
        SSM_Release(ptSsmWriterHandle);
    }
    return NULL;
}

void calculate_voc_bbox(DETECT_INFO ptSrcResults, DETECT_INFO *ptDstResults, float fWidthRatio, float fHeightRatio)
{
    ptDstResults->dwStartX = ptSrcResults.dwStartX * fWidthRatio;
    ptDstResults->dwStartY = ptSrcResults.dwStartY * fHeightRatio;
    ptDstResults->dwWidth  = ptSrcResults.dwWidth * fWidthRatio;
    ptDstResults->dwHeight = ptSrcResults.dwHeight * fHeightRatio;
}

void *kdp2_host_voc_thread(void *arg)
{
    printf("\n");
    printf("============ kdp2_host_voc_thread ============\n");
    printf("==============================================\n");
    printf("\n");

    HOST_STREAM_INIT_OPT_T* pHostStreamInit = (HOST_STREAM_INIT_OPT_T*)arg;
    VMF_VIDEO_BUF_T abuf[VMF_VIDEO_DISPLAY_MIN_QUEUE_SIZE];
    ssm_handle_t *ptSsmHandle = NULL;
    unsigned int q_idx = 0;
    ssm_buffer_t ssm_buf[VMF_VIDEO_DISPLAY_MIN_QUEUE_SIZE];
    VMF_VSRC_SSM_OUTPUT_INFO_T vsrc_ssm_reader_info;
    int ret;
    VMF_SRC_CONNECT_INFO_T tSrcConnectInfo;
    YUV_BUFF_INFO_T tYuvInfo;
    DETECT_INFO tDrawInfo;
    unsigned int i = 0;
    float fWidthRatio = 1.0;
    float fHeightRatio = 1.0;
    unsigned int bDrawBoxFlag = pHostStreamInit->bVocForceDrawBox;
    DMA_INFO_T* ptDmaInfo = NULL;
    unsigned int bUseDMACopy = 0;
    unsigned char* pCopyBuffer = NULL;
    unsigned char* pDispBuffer = NULL;

    memset(abuf, 0, sizeof(VMF_VIDEO_BUF_T)*VMF_VIDEO_DISPLAY_MIN_QUEUE_SIZE);
    memset(ssm_buf, 0, sizeof(ssm_buffer_t)*VMF_VIDEO_DISPLAY_MIN_QUEUE_SIZE);
    memset(&tSrcConnectInfo, 0, sizeof(VMF_SRC_CONNECT_INFO_T));
    memset(&vsrc_ssm_reader_info, 0, sizeof(VMF_VSRC_SSM_OUTPUT_INFO_T));
    memset(&tDrawInfo, 0, sizeof(DETECT_INFO));

    if (NULL == pHostStreamInit->pszVocSsmName) {
        printf("[%s] Voc ssm name cannot be empty!!\n", __func__);
        return NULL;
    }

    //! init ssm reader
    if (g_dwDrawBoxType && strcmp(pHostStreamInit->pszVocSsmName, "vsrc_ssm_0") == 0 && pHostStreamInit->bDrawBoxEnable) {
        ptSsmHandle = SSM_Reader_Init(VENC_VSRC_B_PIN);
        if( pHostStreamInit->bDrawBoxEnable ){
            bDrawBoxFlag = 0;
        }
    } else {
        ptSsmHandle = SSM_Reader_Init(pHostStreamInit->pszVocSsmName);
        if(strcmp(pHostStreamInit->pszVocSsmName, "vsrc_ssm_0") == 0){
            if( pHostStreamInit->bDrawBoxEnable && pHostStreamInit->dwDrawOnResize == 0 ){
                bDrawBoxFlag = 0;
            } else {
                bUseDMACopy = 1;
            }
        } else {
            if( pHostStreamInit->bDrawBoxEnable && pHostStreamInit->dwDrawOnResize ){
                bDrawBoxFlag = 0;
            } else {
                bUseDMACopy = 1;
            }
        }
    }
    if (NULL == ptSsmHandle) {
        printf("[%s] Voc ssm reader init failed!!\n", __func__);
        return NULL;
    }

    //request memory
    //! The video display device uses "triple-buffering mechanism"
    //! You need to prepare three buffers at least.
    if (init_video_display(pHostStreamInit) < 0) {
        SSM_Release(ptSsmHandle);
        printf("[%s] init_video_display failed!!\n", __func__);
        return NULL;
    }

    if(bUseDMACopy){
        ptDmaInfo = dma2d_init();
        if(ptDmaInfo == NULL){
            printf("[%s] DMA init failed!!\n", __func__);
            bUseDMACopy = 0;
        }
        if (0 != SSM_Reader_ReturnReceiveBuff(ptSsmHandle, &ssm_buf[q_idx])) {
            printf("%s error \n", __func__);
            bUseDMACopy = 0;
        } else {
            VMF_VSRC_SSM_GetInfo(ssm_buf[q_idx].buffer, &vsrc_ssm_reader_info);
            pCopyBuffer = (unsigned char*)MemBroker_GetMemory(sizeof(char) * ((vsrc_ssm_reader_info.dwYSize * 3) >> 1) + vsrc_ssm_reader_info.dwOffset[0], VMF_ALIGN_TYPE_DEFAULT);
            if (NULL == pCopyBuffer) {
                printf("Copied Buffer MemBroker_GetMemory failed, allocate: %lu\n", sizeof(char) * ((vsrc_ssm_reader_info.dwYSize * 3) >> 1) + vsrc_ssm_reader_info.dwOffset[0]);
                bUseDMACopy = 0;
            }
        }
    }

    if( bDrawBoxFlag ){
        calculate_rs_size(pHostStreamInit->dwVocWidth, pHostStreamInit->dwVocHeight, g_tLayout.dwVideoWidth, g_tLayout.dwVideoHeight,
                    &fWidthRatio, &fHeightRatio, 0);
    }

    if (-1 == VMF_VDISP_All_Setting_Reset(g_ptDisplayHandle)) {
        printf("[%s] Some of VDISP effects reset failed!!\n", __func__);
    }

    //! Currently, the video display device shows "blue screen" with text overlay on the third frame buffer.
    while (true == _blResultRunning) {

        pthread_mutex_lock(&pHostStreamInit->tSuspendpMutex);
        if (pHostStreamInit->bSuspend) {
            VMF_VDISP_Stop(g_ptDisplayHandle);
            SSM_Reader_ReturnBuff(ptSsmHandle, &ssm_buf[q_idx]);
            q_idx = 0;
            MsgBroker_SuspendAckMsg();
            pthread_cond_wait(&pHostStreamInit->tSuspendCond, &pHostStreamInit->tSuspendpMutex);
        }
        pthread_mutex_unlock(&pHostStreamInit->tSuspendpMutex);

        if (0 != SSM_Reader_ReturnReceiveBuff(ptSsmHandle, &ssm_buf[q_idx])) {
            printf("%s error \n", __func__);
        } else {
            VMF_VSRC_SSM_GetInfo(ssm_buf[q_idx].buffer, &vsrc_ssm_reader_info);

            pDispBuffer = ssm_buf[q_idx].buffer;
            if(bUseDMACopy){
                ret = voc_dma2d_copy(ptDmaInfo->ptDmaHandle, ptDmaInfo->ptDmaDesc, (void *)pCopyBuffer, (void*)ssm_buf[q_idx].buffer, &vsrc_ssm_reader_info);
                if(ret){
                    printf("voc_dma2d_copy failed\n");
                    bUseDMACopy = 0;
                } else {
                    pDispBuffer = pCopyBuffer;
                }
            }

            if (g_dwResultCounts > 0 && bDrawBoxFlag ) {
                tYuvInfo.pcYuvBuff = pDispBuffer + VMF_MAX_SSM_HEADER_SIZE;
                tYuvInfo.dwWidth = pHostStreamInit->dwVocWidth;
                tYuvInfo.dwHeight = pHostStreamInit->dwVocHeight;
                for (i = 0 ; i < g_dwResultCounts ; i++) {
                    calculate_voc_bbox(g_atDrawInfo[i], &tDrawInfo, fWidthRatio, fHeightRatio);
                    draw_rect(&tYuvInfo, &tDrawInfo, 1);
                }
                MemBroker_CacheFlush(pDispBuffer + VMF_MAX_SSM_HEADER_SIZE, sizeof(char) * ((vsrc_ssm_reader_info.dwYSize * 3) >> 1));
            }
            abuf[q_idx].apbyVirtAddr[0] = pDispBuffer + vsrc_ssm_reader_info.dwOffset[0];
            abuf[q_idx].apbyVirtAddr[1] = pDispBuffer + vsrc_ssm_reader_info.dwOffset[1];
            abuf[q_idx].apbyVirtAddr[2] = pDispBuffer + vsrc_ssm_reader_info.dwOffset[2];
            abuf[q_idx].apbyPhysAddr[0] = MemBroker_GetPhysAddr(pDispBuffer) + vsrc_ssm_reader_info.dwOffset[0];
            abuf[q_idx].apbyPhysAddr[1] = MemBroker_GetPhysAddr(pDispBuffer) + vsrc_ssm_reader_info.dwOffset[1];
            abuf[q_idx].apbyPhysAddr[2] = MemBroker_GetPhysAddr(pDispBuffer) + vsrc_ssm_reader_info.dwOffset[2];

            VMF_VDISP_ProcessOneFrame(g_ptDisplayHandle, &abuf[q_idx], &q_idx);
        }
        usleep(1000);
    }

    for (int i = 0; i < VMF_VIDEO_DISPLAY_MIN_QUEUE_SIZE; ++i)
        SSM_Reader_ReturnBuff(ptSsmHandle, &ssm_buf[i]);

    if(ptDmaInfo) {
        dma2d_release(ptDmaInfo);
    }

    if (pCopyBuffer) {
        MemBroker_FreeMemory(pCopyBuffer);
        pCopyBuffer = NULL;
    }

    SSM_Release(ptSsmHandle);
    VMF_VDISP_Release(g_ptDisplayHandle);
    return NULL;
}

void *kdp2_host_stream_image_thread(void *arg)
{
    HOST_STREAM_INIT_OPT_T* pHostStreamInit = (HOST_STREAM_INIT_OPT_T*)arg;

    dbg_log("[%s] starting ..\n", __FUNCTION__);

    struct timespec tGetTime,tGetTime1,tGetTime2;
    double dLoopUsedTime = 0, fpsTime = 1000000 / pHostStreamInit->fFps;
    int dwCount = 0;
    float spend = 0.0, sleepTime = 0.0;
    kp_inference_header_stamp_t *header_stamp = NULL;
    uintptr_t buf_addr = 0;      // contains a inference image or a command
    uintptr_t phy_buf_addr = 0;  // contains a inference image or a command
    int buf_size = 0;           // buffer size should bigger than inference image size
    int sts = 0;
    pthread_t task_draw_box_handle;

    //Video source initialization
    unsigned int dwInferenceWidth = pHostStreamInit->tVEncoder[pHostStreamInit->dwInferenceStream].dwWidth;
    unsigned int dwInferenceHeight = pHostStreamInit->tVEncoder[pHostStreamInit->dwInferenceStream].dwHeight;
    ssm_handle_t *ptSsmHandle = NULL;
    ssm_buffer_t ssm_buf;
    const unsigned int getyuv_retry_cnt = 500;
    unsigned int wait_cnt = 0;
    char azReaderSsmName[64];
    char tmpName[30] = {0};

    g_dwDrawOnResize = pHostStreamInit->dwDrawOnResize;
    VMF_SSM_READER_SCHEME eImageBufMode = (VMF_SSM_READER_SCHEME)pHostStreamInit->dwGetImageBufMode;

    if(!pHostStreamInit->dwNnmSource){
        if (init_video_source(pHostStreamInit)) {
            dbg_log("init_video_source failed!!\n");
            goto EXIT_MIPI_IMAGE_THREAD;
        }
        /* initializing the binder associated with the video source */
        if ((g_ptBind = init_bind(g_ptVsrcHandle)) == NULL) {
            dbg_log("init_bind failed!!\n");
            release_video_source(g_ptVsrcHandle);
            goto EXIT_MIPI_IMAGE_THREAD;
        }
        g_dwInitBind = 1;

        if (((dwInferenceWidth == g_tLayout.dwVideoWidth) && (dwInferenceHeight == g_tLayout.dwVideoHeight)) || (pHostStreamInit->bRoiEnable)) {
            g_fWidthRatio = 1.0;
            g_fHeightRatio = 1.0;
        } else {
            calculate_rs_size(dwInferenceWidth, dwInferenceHeight, g_tLayout.dwVideoWidth, g_tLayout.dwVideoHeight,
                        &g_fWidthRatio, &g_fHeightRatio, pHostStreamInit->tVEncoder[pHostStreamInit->dwInferenceStream].dwKeepRatio);
        }

        for (unsigned int i=0; i < pHostStreamInit->dwEncodeStreamCount; i++) {
            snprintf(tmpName, 30, SRB_DEFAULT_PREFIX"_%d", i+1);
            if (pHostStreamInit->eMemType == SCM) {
                if (init_output_scm(tmpName, pHostStreamInit->tVEncoder[i].dwEncodeBufferSize, &pHostStreamInit->tVEncoder[i].ptSCM)) {
                    printf("ERROR: init_output_scm() fail .\n");
                    goto EXIT_MIPI_IMAGE_THREAD;
                }
                if (g_dwDrawBoxType && pHostStreamInit->bDrawBoxEnable && i == 0) {
                    if ((pHostStreamInit->tVEncoder[i].ptHandle = init_video_encoder_scm(pHostStreamInit->tVEncoder[i], pHostStreamInit->tVEncoder[i].ptSCM, pHostStreamInit->tVEncoder[i].dwKeepRatio, g_ptBind, 2)) == NULL) {
                        printf("ERROR: init_video_encoder_scm() fail .\n");
                        goto EXIT_MIPI_IMAGE_THREAD;
                    }
                    pthread_create(&task_draw_box_handle, NULL, kdp2_host_stream_draw_box, pHostStreamInit);
                    pthread_setname_np(task_draw_box_handle, "inf_drawbox");
                } else {
                    if ((pHostStreamInit->tVEncoder[i].ptHandle = init_video_encoder_scm(pHostStreamInit->tVEncoder[i], pHostStreamInit->tVEncoder[i].ptSCM, pHostStreamInit->tVEncoder[i].dwKeepRatio, g_ptBind, 0)) == NULL) {
                        printf("ERROR: init_video_encoder_scm() fail .\n");
                        goto EXIT_MIPI_IMAGE_THREAD;
                    }
                }
            } else {
                if (init_output_srb(tmpName, pHostStreamInit->tVEncoder[i].dwEncodeBufferAmount, pHostStreamInit->tVEncoder[i].dwEncodeBufferSize, &pHostStreamInit->tVEncoder[i].ptSRB)){
                    printf("ERROR: init_output_srb() fail .\n");
                    goto EXIT_MIPI_IMAGE_THREAD;
                }
                if (g_dwDrawBoxType && pHostStreamInit->bDrawBoxEnable && i == 0) {
                    if ((pHostStreamInit->tVEncoder[i].ptHandle = init_video_encoder(pHostStreamInit->tVEncoder[i], pHostStreamInit->tVEncoder[i].ptSRB, pHostStreamInit->tVEncoder[i].dwKeepRatio, g_ptBind, 2)) == NULL) {
                        printf("ERROR: init_video_encoder() fail .\n");
                        goto EXIT_MIPI_IMAGE_THREAD;
                    }
                    pthread_create(&task_draw_box_handle, NULL, kdp2_host_stream_draw_box, pHostStreamInit);
                    pthread_setname_np(task_draw_box_handle, "inf_drawbox");
                } else {
                    if ((pHostStreamInit->tVEncoder[i].ptHandle = init_video_encoder(pHostStreamInit->tVEncoder[i], pHostStreamInit->tVEncoder[i].ptSRB, pHostStreamInit->tVEncoder[i].dwKeepRatio, g_ptBind, 0)) == NULL) {
                        printf("ERROR: init_video_encoder() fail .\n");
                        goto EXIT_MIPI_IMAGE_THREAD;
                    }
                }
            }
        }

        if (pHostStreamInit->bRoiEnable)
            snprintf(azReaderSsmName, 64, VENC_VSRC_C_PIN);
        else {
            if (pHostStreamInit->dwInferenceStream == 0) {
                snprintf(azReaderSsmName, 64, "vsrc_ssm_0");
            } else {
                if (pHostStreamInit->tVEncoder[pHostStreamInit->dwInferenceStream].dwKeepRatio) {
                    snprintf(azReaderSsmName, 64, "vsrc_ssm_0_%d_%d_k", dwInferenceWidth, dwInferenceHeight);
                } else {
                    snprintf(azReaderSsmName, 64, "vsrc_ssm_0_%d_%d", dwInferenceWidth, dwInferenceHeight);
                }
            }
            pHostStreamInit->dwRoiX = 0;
            pHostStreamInit->dwRoiY = 0;
        }
        gptSsmHandle = ptSsmHandle = SSM_Reader_Init(azReaderSsmName);   //! 1:inter-process , 0:intra-process
    } else {
        if (pHostStreamInit->bDrawBoxEnable) {
            pthread_create(&task_draw_box_handle, NULL, kdp2_host_stream_draw_box, pHostStreamInit);
            pthread_setname_np(task_draw_box_handle, "inf_drawbox");
            g_dwDrawBoxType = 1;
        }
        gptSsmHandle = ptSsmHandle = SSM_Reader_Init(pHostStreamInit->pszSsmName);   //! 1:inter-process , 0:intra-process
    }
    if (!ptSsmHandle) {
        dbg_log("%s() failed, SSM_Reader_Init failed!\n", __func__);
    }
    //! wait for video source being ready.
    memset(&ssm_buf, 0, sizeof(ssm_buffer_t));
    printf("[CAMERA_CHECK] Waiting for camera to be ready...\n");
    while (SSM_Reader_ReturnReceiveNewestBuff(ptSsmHandle, &ssm_buf, eImageBufMode) < 0) {
        //usleep(100000); // 0.1 sec, SSM_Reader_ReturnReceiveBuff block wait
        if (wait_cnt % 100 == 0) {
            printf("[CAMERA_CHECK] Still waiting for camera... (attempt %d/%d)\n", wait_cnt, getyuv_retry_cnt);
        }
        if ((getyuv_retry_cnt < wait_cnt++) || (false == _blRecvRunning)) {
            printf("[CAMERA_CHECK] Camera activation TIMEOUT - Failed to get video frames after %d attempts\n", wait_cnt);
            printf("%s err: get video yuv failed, exit\n", __func__);
            goto EXIT_MIPI_IMAGE_THREAD;
        }
    }
    printf("[CAMERA_CHECK] Camera is READY - Video frames are being received!\n");

    // run infinitely
    while (true == _blRecvRunning) {
        if (dwCount == 0) {
            clock_gettime(CLOCK_MONOTONIC, &tGetTime);
            dLoopUsedTime = tGetTime.tv_sec * 1000000 + (tGetTime.tv_nsec/1000);
        }
        clock_gettime(CLOCK_MONOTONIC, &tGetTime1);
        // take a free buffer to receive a inf image or a command
        if (true == VMF_NNM_Fifoq_Manager_Get_Fifoq_Allocated()) {
            sts = VMF_NNM_Fifoq_Manager_Image_Get_Free_Buffer(&buf_addr, &phy_buf_addr, &buf_size, -1, _enable_inf_droppable);

            if (KP_FW_FIFOQ_ACCESS_FAILED_125 == sts)
                continue;
            else if (KP_SUCCESS != sts)
                goto EXIT_MIPI_IMAGE_THREAD;
        } else {
            printf("[%s] Error: FIFO queue is not allocated.\n", __FUNCTION__);
            goto EXIT_MIPI_IMAGE_THREAD;
        }

        dbg_log("[%s] free queue --> buf 0x%X size %d\n", __FUNCTION__, buf_addr, buf_size);

        SSM_Reader_ReturnReceiveNewestBuff(ptSsmHandle, &ssm_buf, eImageBufMode);//VMF_SSM_READER_BLOCK / VMF_SSM_READER_NONBLOCK
        VMF_VSRC_SSM_OUTPUT_INFO_T vsrc_ssm_info;
        VMF_VSRC_SSM_GetInfo(ssm_buf.buffer, &vsrc_ssm_info);
        if (!ssm_buf.buffer) {
            printf("[%s] ssm_buf.buffer = %p, EXIT_MIPI_IMAGE_THREAD \n", __func__, ssm_buf.buffer);
            printf("[CAMERA_CHECK] Camera DISCONNECTED - No buffer received from camera\n");
            goto EXIT_MIPI_IMAGE_THREAD;
        }

        if(vsrc_ssm_info.dwWidth != dwInferenceWidth || vsrc_ssm_info.dwHeight != dwInferenceHeight) {
            printf("[%s] Error: Inference image resolution (%d x %d) is different from video source resolution (%d x %d), please set correct resolution in host_stream.ini/stream.ini.\n", __FUNCTION__, dwInferenceWidth, dwInferenceHeight, vsrc_ssm_info.dwWidth, vsrc_ssm_info.dwHeight);
            printf("[CAMERA_CHECK] Camera resolution mismatch detected!\n");
            goto EXIT_MIPI_IMAGE_THREAD;
        }
        
        // Log camera status every 100 frames to confirm continuous operation
        if (dwCount % 100 == 0 && dwCount > 0) {
            printf("[CAMERA_CHECK] Camera operational - Frame %d processed (Resolution: %dx%d)\n", 
                   dwCount, vsrc_ssm_info.dwWidth, vsrc_ssm_info.dwHeight);
        }

        sts = app_hdr_send_inf_cb(buf_addr, &_blRecvRunning, (void*)pHostStreamInit, ssm_buf.buffer, &vsrc_ssm_info);
        if (KP_SUCCESS != sts) {
            printf("[%s] Error: callback function error (%d)\n", __FUNCTION__, sts);
            goto EXIT_MIPI_IMAGE_THREAD;
        }

        header_stamp = (kp_inference_header_stamp_t *)buf_addr;

        if (header_stamp->magic_type == KDP2_MAGIC_TYPE_INFERENCE) {
            if (header_stamp->total_size > (uint32_t)buf_size) {
                printf("[%s] Error: Inference image size (%d) is bigger than buffer size (%d)\n", __FUNCTION__, header_stamp->total_size, buf_size);
                goto EXIT_MIPI_IMAGE_THREAD;
            }

            dbg_log("[%s] buf 0x%x -- > inference queue\n", __FUNCTION__, buf_addr);
            sts = VMF_NNM_Fifoq_Manager_Image_Enqueue(header_stamp->total_image, header_stamp->image_index, buf_addr, phy_buf_addr, buf_size, 0, false);
            if (KP_FW_FIFOQ_ACCESS_FAILED_125 == sts)
                continue;
            else if (KP_SUCCESS != sts)
                goto EXIT_MIPI_IMAGE_THREAD;
        } else {
            printf("[%s] Error: Invalid magic type %u\n", __FUNCTION__, header_stamp->magic_type);
            sts = VMF_NNM_Fifoq_Manager_Image_Put_Free_Buffer(buf_addr, phy_buf_addr, buf_size, 0);
            if (KP_FW_FIFOQ_ACCESS_FAILED_125 == sts)
                continue;
            else if (KP_SUCCESS != sts)
                goto EXIT_MIPI_IMAGE_THREAD;
        }
        clock_gettime(CLOCK_MONOTONIC, &tGetTime2);
        spend = tGetTime2.tv_sec * 1000000 + (tGetTime2.tv_nsec/1000) - tGetTime1.tv_sec * 1000000 - (tGetTime1.tv_nsec/1000);
        sleepTime = fpsTime - spend;
        if ((sleepTime < 0.0) || (sleepTime > 1000000))
            sleepTime = 0.0;

        usleep(sleepTime);

        dwCount++;
        if (dwCount == 10) {
            clock_gettime(CLOCK_MONOTONIC, &tGetTime);
            dLoopUsedTime = tGetTime.tv_sec * 1000000 + (tGetTime.tv_nsec/1000) - dLoopUsedTime;
            printf("[%s] %f fps !!!\n",__FUNCTION__, 10000000 / dLoopUsedTime);
            dbg_log("sleepTime = %.3f us, fpsTime = %.3f us\n", sleepTime, fpsTime);
            dwCount = 0;
        }
    }

EXIT_MIPI_IMAGE_THREAD:
    printf("[CAMERA_CHECK] Camera thread exiting - Camera will be deactivated\n");
    dbg_log("[%s] exit ..\n", __FUNCTION__);

    if (ptSsmHandle) {
        SSM_Reader_ReturnBuff(ptSsmHandle, &ssm_buf);
        SSM_Release(ptSsmHandle);
        printf("[CAMERA_CHECK] Camera SSM handle released\n");
    }
    if (!pHostStreamInit->dwNnmSource) {
        for (unsigned int i=0; i < pHostStreamInit->dwEncodeStreamCount; i++) {
            if (pHostStreamInit->eMemType == SCM)
                release_video_encoder_scm(pHostStreamInit->tVEncoder[i].ptHandle, &pHostStreamInit->tVEncoder[i].ptSCM);
            else
                release_video_encoder(pHostStreamInit->tVEncoder[i].ptHandle, &pHostStreamInit->tVEncoder[i].ptSRB);
        }

        if (g_ptBind)
            release_bind(g_ptBind);

        if (g_ptVsrcHandle) {
            printf("[CAMERA_CHECK] Releasing video source - Camera fully deactivated\n");
            release_video_source(g_ptVsrcHandle);
        }
    }

    dbg_log("[%s] exit ..\n", __FUNCTION__);
    return NULL;
}

void *kdp2_host_update_result_thread(void *arg)
{
    HOST_STREAM_INIT_OPT_T* pHostStreamInit = (HOST_STREAM_INIT_OPT_T*)arg;
    uintptr_t buf_addr = 0;
    uintptr_t phy_buf_addr = 0;
    int buf_size = 0;
    int sts = 0;

    dbg_log("[%s] starting ..\n", __FUNCTION__);
    if (app_hdr_recv_inf_cb == NULL) {
        printf("[%s] recv_inf_cb is NULL \n", __FUNCTION__);
        goto EXIT_UPDATE_RESULT_THREAD;
    }

    g_dwRoiX = pHostStreamInit->dwRoiX;
    g_dwRoiY = pHostStreamInit->dwRoiY;
    g_dwDrawBoxEnable = pHostStreamInit->bDrawBoxEnable;
    g_dwOnlyPerson = pHostStreamInit->dwOnlyPerson;
    g_bVocForceDrawBox = pHostStreamInit->bVocForceDrawBox;

    while (true == _blResultRunning) {
        // get result data from queue blocking wait
        int ret = VMF_NNM_Fifoq_Manager_Result_Dequeue(&buf_addr, &phy_buf_addr, &buf_size, -1);

        if (KP_FW_FIFOQ_ACCESS_FAILED_125 == ret) {
            continue;
        } else if (KP_SUCCESS != ret) {
            printf("[%s] Error: FIFO queue error %d.\n", __FUNCTION__, sts);
            goto EXIT_UPDATE_RESULT_THREAD;
        }

        //dbg_log("[%s] buf 0x%x len %d -- usb --> host\n", __FUNCTION__, buf_addr, header_stamp->total_size);
        sts = app_hdr_recv_inf_cb(buf_addr, &_blResultRunning); //printf result
        if (KP_SUCCESS != sts) {
            printf("[%s] Error: callback function error (%d)\n", __FUNCTION__, sts);
            goto EXIT_UPDATE_RESULT_THREAD;
        }

        // return free buf back to queue
        ret = VMF_NNM_Fifoq_Manager_Result_Put_Free_Buffer(buf_addr, phy_buf_addr, buf_size, -1);
        if (KP_FW_FIFOQ_ACCESS_FAILED_125 == ret) {
            continue;
        } else if (KP_SUCCESS != ret) {
            goto EXIT_UPDATE_RESULT_THREAD;
        }
    }

EXIT_UPDATE_RESULT_THREAD:
    if (NULL != g_pm_buf) {
        MemBroker_FreeMemory(g_pm_buf);
        g_pm_buf = NULL;
    }

    dbg_log("[%s] exit ..\n", __FUNCTION__);
    return NULL;
}