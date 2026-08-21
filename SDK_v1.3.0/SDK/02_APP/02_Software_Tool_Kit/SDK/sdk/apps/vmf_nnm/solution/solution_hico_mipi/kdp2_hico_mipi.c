#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <signal.h>
#include <pthread.h>
#include <sys/time.h>

#include <mem_broker.h>
#include <vmf/video_source.h>
#include <vmf/video_bind.h>
#include <video_buf.h>

#include <sync_shared_memory.h>
#include <ssm_info.h>
#include <vmf_log.h>
#include <vector_dma.h>

#include "vmf_nnm_inference_app.h"
#include "vmf_nnm_usbd_hal.h"
#include "vmf_nnm_ipc_cmd.h"

#include "kdp2_hico_mipi.h"
#include "application_init.h"

#include "vmf_nnm_fifoq_manager.h"
#include "kp_struct.h"

#include "fec_api.h"
//#define ENABLE_DBG_LOG

#ifdef ENABLE_DBG_LOG
#define dbg_log(__format__, ...) printf("[kp hico_mipi]"__format__, ##__VA_ARGS__)
#else
#define dbg_log(__format__, ...)
#endif


#define VENC_VSRC_PIN     "vsrc_ssm"					//! VMF_VSRC Output pin
#define VENC_OUTPUT_PIN   "venc_srb_1"					//! VMF_VideoEnc Output pin
#define VENC_RESOURCE_DIR  "./Resource/"                //! directory contains ISP, AE, AWB, AutoScene sub directory

VMF_SRC_CONNECT_INFO_T connect_info;
VMF_LAYOUT_T g_tLayout;
VMF_VSRC_HANDLE_T* g_ptVsrcHandle = NULL;

/******************************* Local functions declaration ************************************/
static void vsrc_init_callback(unsigned int width, unsigned int height);
static void release_video_source(VMF_VSRC_HANDLE_T* hVsrc);

static VMF_BIND_CONTEXT_T* init_bind(void* hVideoSource);
static void release_bind(VMF_BIND_CONTEXT_T* pBind);

/********************************************************************************************/

static pthread_mutex_t _mutex_usb_connect = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t _cond_usb_connect= PTHREAD_COND_INITIALIZER;

static pthread_mutex_t _mutex_camera_connect = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t _cond_camera_connect = PTHREAD_COND_INITIALIZER;

static pthread_mutex_t _mutex_usb_send_data = PTHREAD_MUTEX_INITIALIZER;

bool _blRecvRunning = true;
bool _blResultRunning = true;
bool _blUsbCmdRunning = true;

ssm_handle_t *gptSsmHandle = NULL;
//EIS_T g_tEis;
static bool _enable_inf_droppable = false;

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

void kdp2_hico_mipi_usb_wakeup()
{
    pthread_cond_broadcast(&_cond_usb_connect);
}

void kdp2_hico_mipi_camera_wakeup()
{
    pthread_cond_broadcast(&_cond_camera_connect);
}

void usb_link_status_callback(VMF_NNM_Usbd_Hal_Link_Status link_status_p)
{
    //TODO: useless?
    //USB connection is checked by "connected" variable
    switch (link_status_p) {
    case VMF_NNM_USBD_HAL_STATUS_DISCONNECTED:
        printf("USB is diconnected\n");
        break;
    case VMF_NNM_USBD_HAL_STATUS_CONFIGURED:
        printf("USB is connected\n");
        pthread_cond_broadcast(&_cond_usb_connect);
        break;
    }
    return;
}

bool usb_user_control_callback(VMF_NNM_Usbd_Hal_Setup_Packet_T *setup)
{
    bool bRet = false;

    switch (setup->bRequest) {
    case KDP2_CONTROL_REBOOT:
        //TODO: should release hardware resource by thread handling ...
        printf("HICO control bRequest = 0x%x (%s)\n", setup->bRequest, "do reboot");

        kill(getpid(),SIGINT);
        sleep(1);
        break;
    case KDP2_CONTROL_SHUTDOWN:
        //TODO
        printf("control bRequest = 0x%x (%s)\n", setup->bRequest, "do shutdown");
        //power_manager_shutdown();
        break;
    case KDP2_CONTROL_FIFOQ_RESET: {
        printf("control bRequest = 0x%x (%s)\n", setup->bRequest, "do fifoq reset");

        bRet = true;
        break;
    }
    case KDP2_CONTROL_REBOOT_SYSTEM: {
        printf("control bRequest = 0x%x (%s)\n", setup->bRequest, "do entire system reboot");
        system("reboot");
        break;
    }
    default:
        bRet = false;
        break;
    }

    return bRet;
}


/******************************* Local functions Implementation ************************************/
static void release_video_source(VMF_VSRC_HANDLE_T* hVsrc)
{
	VMF_VSRC_Stop(hVsrc);
	VMF_VSRC_Release(hVsrc);
}

// static void setup_spec(VMF_VSRC_SPEC_CONFIG_T* ptSpec)
// {
// 	ptSpec->bEnableSpec = 1;
// 	ptSpec->dwIspMode = VMF_ISP_MODE_FEC_C;

// 	ptSpec->tIfpEncSpec.bEncH264 = 1;
// 	ptSpec->tIfpEncSpec.bEncH265 = 0;
// 	ptSpec->tIfpEncSpec.bEncJPEG = 1;

// 	ptSpec->tIspEncSpec.bEncH264 = 1;
// 	ptSpec->tIspEncSpec.bEncH265 = 0;
// 	ptSpec->tIspEncSpec.bEncJPEG = 1;
// }

// static void setup_fec(VMF_FEC_ORIG_CONFIG_T *ptOrgConfig)
// {
// 	ptOrgConfig->eAppType = VMF_FEC_APP_CEIL;
// 	ptOrgConfig->fZoom = 1.0;
// }

static int init_video_source(HICO_MIPI_INIT_OPT_T* pHicoMipiInit)
{
    VMF_VSRC_INITOPT_T tVsrcInitOpt;
    VMF_VSRC_FRONTEND_CONFIG_T tVsrcFrontendConfig;

    memset(&tVsrcInitOpt, 0, sizeof(VMF_VSRC_INITOPT_T));
    memset(&tVsrcFrontendConfig, 0, sizeof(VMF_VSRC_FRONTEND_CONFIG_T));

    if (pHicoMipiInit->tSensorConf.dwFecMode != 0) {
        if (loadCalibrateConfig(&pHicoMipiInit->tSensorConf, &tVsrcFrontendConfig) == -1) {
            printf("[%s] Err: no calibrate config\n", __func__);
            return -1;
        }
        if (loadFECConfig(&pHicoMipiInit->tSensorConf, &tVsrcFrontendConfig) == -1) {
            printf("[%s] Err: no fec config\n", __func__);
            return -1;
        }
    } else {
        if (loadFECConfig(&pHicoMipiInit->tSensorConf, &tVsrcFrontendConfig) == -1) {
            printf("[%s] Err: no fec config\n", __func__);
            return -1;
        }
    }
    tVsrcFrontendConfig.tFecInitConfig.eFecMethod = VMF_FEC_METHOD_GTR;
    //! Fusion or Normal mode
    if (pHicoMipiInit->tSensorConf.pszFusionConfigPath) {
        tVsrcFrontendConfig.dwSensorConfigCount = 2;
        tVsrcFrontendConfig.apszSensorConfig[0] = pHicoMipiInit->tSensorConf.pszSensorConfigPath;
        tVsrcFrontendConfig.apszSensorConfig[1] = pHicoMipiInit->tSensorConf.pszFusionConfigPath;
        tVsrcInitOpt.eAppMode = VMF_VSRC_APP_MODE_FUSION;
        printf("[%s] Fusion Mode\n", __func__);
    } else {
        tVsrcFrontendConfig.dwSensorConfigCount = 1;
        tVsrcFrontendConfig.apszSensorConfig[0] = pHicoMipiInit->tSensorConf.pszSensorConfigPath;
        tVsrcInitOpt.eAppMode = VMF_VSRC_APP_MODE_NORMAL;
        printf("[%s] Normal Mode\n", __func__);
    }

    tVsrcInitOpt.dwFrontConfigCount = 1;
    tVsrcInitOpt.ptFrontConfig = &tVsrcFrontendConfig;
    tVsrcInitOpt.pszAutoSceneConfig = pHicoMipiInit->tSensorConf.pszAutoSceneConfigPath;
    tVsrcInitOpt.pszOutPinPrefix = VENC_VSRC_PIN;

    tVsrcInitOpt.fnInitCallback = vsrc_init_callback;
    tVsrcInitOpt.pszResourceDir = VENC_RESOURCE_DIR;
    tVsrcInitOpt.tEngConfig.dwIfpOutDataType = 1;
    tVsrcInitOpt.tEngConfig.dwIspOutDataType = 1;

    //! Fill EIS configuration
    if (pHicoMipiInit->dwEisEnable == 1) {
        tVsrcFrontendConfig.tFecInitConfig.ptEisInit = calloc(1, sizeof(VMF_EIS_INIT_T));
        if (!tVsrcFrontendConfig.tFecInitConfig.ptEisInit) {
            printf("[%s] calloc VMF_EIS_INIT_T fail.\n", __func__);
            pHicoMipiInit->dwEisEnable = 0;
        } else {
            // set_eis(tVsrcFrontendConfig.tFecInitConfig.ptEisInit);
            // if ( tVsrcFrontendConfig.tFecInitConfig.ptEisInit->dwGridSection > 1 ) {
            //     // Using dma to draw box
            //     g_dwDrawBoxType = 1;
            // }
        }
    }

    g_ptVsrcHandle = VMF_VSRC_Init(&tVsrcInitOpt);
    if (!g_ptVsrcHandle) {
        printf("[%s] VMF_VSRC_Init failed!\n", __func__);
        return -1;
    }

    if (VMF_VSRC_Start(g_ptVsrcHandle, NULL) != 0) {
        printf("[%s] VMF_VSRC_Start failed!\n", __func__);
        release_video_source(g_ptVsrcHandle);
        return -1;
    }

    return setup_fec_mode(g_ptVsrcHandle, &g_tLayout, (FEC_MODE)pHicoMipiInit->tSensorConf.dwFecMode, pHicoMipiInit->dwEisEnable);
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
	dbg_log("vsrc_init_callback(): width:%d, height:%d \n", width, height);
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


void *kdp2_hico_mipi_image_thread(void *arg)
{
    HICO_MIPI_INIT_OPT_T* pHicoMipiInit=(HICO_MIPI_INIT_OPT_T*)arg;

    dbg_log("[%s] starting ..\n", __FUNCTION__);

    struct timespec tGetTime,tGetTime1,tGetTime2;
    double dLoopUsedTime = 0, fpsTime = 1000000 / pHicoMipiInit->fFps;
    int dwCount = 0;
    float spend = 0.0, sleepTime = 0.0;

    kp_inference_header_stamp_t *header_stamp = NULL;
    uintptr_t buf_addr; // contains a inference image or a command
    uintptr_t phy_buf_addr; // contains a inference image or a command
    int buf_size;      // buffer size should bigger than inference image size
    int sts = 0;

    struct timespec timeout;
    int wait_sts = 0;

// WAIT_FOR_CONNECTION:
    pthread_mutex_lock(&_mutex_usb_connect);
    clock_gettime(CLOCK_MONOTONIC, &timeout);
    timeout.tv_sec += 5 * 60;
    wait_sts = pthread_cond_timedwait(&_cond_usb_connect, &_mutex_usb_connect, &timeout);
    pthread_mutex_unlock(&_mutex_usb_connect);

    if (0 != wait_sts) {
        // TODO: Reboot
    } else if (false == _blRecvRunning) {
        return NULL;
    }

    ssm_handle_t  	*ptSsmHandle = NULL;
	ssm_buffer_t	ssm_buf;
    const unsigned int    getyuv_retry_cnt = 500;
    unsigned int    wait_cnt = 0;

    pthread_mutex_lock(&_mutex_camera_connect);
    wait_sts = pthread_cond_wait(&_cond_camera_connect, &_mutex_camera_connect);
    pthread_mutex_unlock(&_mutex_camera_connect);

    printf("[%s] connect_info.szSrcPin:%s, strlen = %zd\n", __func__, connect_info.szSrcPin, strlen(connect_info.szSrcPin));
    if(strlen(connect_info.szSrcPin) > 0) {
        gptSsmHandle = ptSsmHandle = SSM_Reader_Init(connect_info.szSrcPin);						//! 1:inter-process , 0:intra-process
        if (!ptSsmHandle) {
            dbg_log("%s() failed, SSM_Reader_Init failed!\n", __func__);
        }
        memset(&ssm_buf, 0, sizeof(ssm_buffer_t));
        while (SSM_Reader_ReturnReceiveBuff(ptSsmHandle, &ssm_buf) < 0) {
            //usleep(100000); // 0.1 sec, SSM_Reader_ReturnReceiveBuff block wait
            if (getyuv_retry_cnt < wait_cnt++) {
                printf("%s err: get video yuv failed, retry %d times, exit\n", __func__, getyuv_retry_cnt);
                goto FUNC_OUT;
            }
        }
    }

    // run infinitely
    while (true == _blRecvRunning)
    {
        if (dwCount == 0) {
            clock_gettime(CLOCK_MONOTONIC, &tGetTime);
            dLoopUsedTime = tGetTime.tv_sec * 1000000 + (tGetTime.tv_nsec/1000);
        }
        clock_gettime(CLOCK_MONOTONIC, &tGetTime1);
        // take a free buffer to receive a inf image or a command
        if (true == VMF_NNM_Fifoq_Manager_Get_Fifoq_Allocated()) {
            sts = VMF_NNM_Fifoq_Manager_Image_Get_Free_Buffer(&buf_addr, &phy_buf_addr, &buf_size, -1, _enable_inf_droppable);

            if (KP_FW_FIFOQ_ACCESS_FAILED_125 == sts) {
                continue;
            } else if (KP_SUCCESS != sts) {
                goto FUNC_OUT;
            }
        }
        else {
            printf("[%s] Error: FIFO queue is not allocated.\n", __FUNCTION__);
            goto FUNC_OUT;
        }

        dbg_log("[%s] free queue --> buf 0x%X size %d\n", __FUNCTION__, buf_addr, buf_size);

        //SSM_Reader_ReturnReceiveBuff(ptSsmHandle, &ssm_buf) ;
        SSM_Reader_ReturnReceiveNewestBuff(ptSsmHandle, &ssm_buf, VMF_SSM_READER_BLOCK);//VMF_SSM_READER_BLOCK / VMF_SSM_READER_NONBLOCK
        VMF_VSRC_SSM_OUTPUT_INFO_T vsrc_ssm_info;
        VMF_VSRC_SSM_GetInfo(ssm_buf.buffer, &vsrc_ssm_info);
        if(!ssm_buf.buffer) {
            printf("[%s] ssm_buf.buffer = %p, EXIT_MIPI_IMAGE_THREAD \n", __func__, ssm_buf.buffer);
            goto FUNC_OUT;
        }

        sts = app_hdr_send_inf_cb(buf_addr, &_blRecvRunning, (void*)pHicoMipiInit, ssm_buf.buffer, &vsrc_ssm_info);
        if (KP_SUCCESS != sts) {
            printf("[%s] Error: callback function error (%d)\n", __FUNCTION__, sts);
            goto FUNC_OUT;
        }

        header_stamp = (kp_inference_header_stamp_t *)buf_addr;

        if (header_stamp->magic_type == KDP2_MAGIC_TYPE_INFERENCE)
        {
            header_stamp->job_id = JID_CAM_0_IMAGE;//JID_CAM_0_IMAGE for host
            header_stamp->status_code = KP_SUCCESS;

            dbg_log("[%s] VMF_NNM_Usbd_Hal_Bulk_Send buf 0x%x -- > host\n", __FUNCTION__, buf_addr);
            pthread_mutex_lock(&_mutex_usb_send_data);
            VMF_NNM_Usbd_Hal_Bulk_Send(VMF_NNM_USB_ENDPOINT_DATA_IN, (void *)buf_addr, header_stamp->total_size, 2 * 1000);
            pthread_mutex_unlock(&_mutex_usb_send_data);
            dbg_log("[%s] buf 0x%x -- > inference queue\n", __FUNCTION__, buf_addr);

            if (true == _blRecvRunning) {
                header_stamp->job_id = pHicoMipiInit->dwJobId;//e.g. KDP2_INF_ID_APP_YOLO
                VMF_NNM_Fifoq_Manager_Image_Enqueue(header_stamp->total_image, header_stamp->image_index, buf_addr, phy_buf_addr, buf_size, 0, false);
            }
        }
        else
        {
            VMF_NNM_Fifoq_Manager_Image_Put_Free_Buffer(buf_addr, phy_buf_addr, buf_size, 0);
        }

        clock_gettime(CLOCK_MONOTONIC, &tGetTime2);
        spend = tGetTime2.tv_sec * 1000000 + (tGetTime2.tv_nsec/1000) - tGetTime1.tv_sec * 1000000 - (tGetTime1.tv_nsec/1000);
        sleepTime = fpsTime - spend;
        if((sleepTime < 0.0) || (sleepTime > 1000000))
            sleepTime = 0.0;

        usleep(sleepTime);

        dwCount++;
        if (dwCount == 10) {
            clock_gettime(CLOCK_MONOTONIC, &tGetTime);
            dLoopUsedTime = tGetTime.tv_sec * 1000000 + tGetTime.tv_nsec - (dLoopUsedTime/1000);
            printf("[%s] %f fps !!!\n",__FUNCTION__, 10000000 / dLoopUsedTime);
            dbg_log("sleepTime = %.3f us, fpsTime = %.3f us\n", sleepTime, fpsTime);
            dwCount = 0;
        }
    }

FUNC_OUT:
    dbg_log("[%s] exit ..\n", __FUNCTION__);
    if(ptSsmHandle) {
        SSM_Reader_ReturnBuff(ptSsmHandle, &ssm_buf);
	    SSM_Release(ptSsmHandle);
    }

    return NULL;
}

// this thread receive the command from host SW
void *kdp2_hico_mipi_usb_cmd_thread(void *arg)
{
    HICO_MIPI_INIT_OPT_T* pHicoMipiInit=(HICO_MIPI_INIT_OPT_T*)arg;

    printf("[%s] start !\n", __FUNCTION__);
    uint32_t cmd_buffer_size = 20 * 1024;
    uintptr_t cmd_buf = (uintptr_t)malloc(cmd_buffer_size);
    struct timespec timeout;
    int wait_sts = 0;
    // wait until usb connection is established
    //osThreadFlagsWait(FLAG_WAIT_USB_CONNECTION, osFlagsWaitAny, osWaitForever);
// WAIT_FOR_CONNECTION:
    pthread_mutex_lock(&_mutex_usb_connect);
    clock_gettime(CLOCK_REALTIME, &timeout);
    timeout.tv_sec += 5 * 60;
    wait_sts = pthread_cond_timedwait(&_cond_usb_connect, &_mutex_usb_connect, &timeout);
    pthread_mutex_unlock(&_mutex_usb_connect);

    if (0 != wait_sts) {
        // TODO: Reboot
    } else if (false == _blUsbCmdRunning) {
        free((void *)cmd_buf);
        return NULL;
    }

    printf("[%s] FLAG_WAIT_USB_CONNECTION OK !\n", __FUNCTION__);
	VMF_BIND_CONTEXT_T*  ptBind = NULL;

    while (true == _blUsbCmdRunning) {
        uint32_t txLen = sizeof(hico_mipi_config_command_t);//cmd_buffer_size;//sizeof(hico_mipi_config_command_t);//cmd_buffer_size;

        VMF_NNM_Usbd_Hal_Status usb_sts = VMF_NNM_Usbd_Hal_Bulk_Receive(VMF_NNM_USB_ENDPOINT_DATA_OUT, (uint32_t *)cmd_buf, &txLen, 0);
        if (usb_sts != VMF_NNM_USBD_HAL_STATUS_OK) // KDRV_STATUS_USBD_TRANSFER_TERMINATED or KDRV_STATUS_USBD_TRANSFER_DISCONNECTED
        {
            printf("[%s] bulk receive is terminated, sts %d\n", __FUNCTION__, usb_sts);
            sleep(1);
            continue;
        }

        printf("[%s] usb recv addr 0x%x len %d\n", __FUNCTION__, (unsigned int)cmd_buf, txLen);

        kp_inference_header_stamp_t *header_stamp = (kp_inference_header_stamp_t *)cmd_buf;

        if (header_stamp->magic_type == KDP2_MAGIC_TYPE_COMMAND) // standard KDP2 commands
        {
            // borrow image fifo to handle KDP2 commands as well
            printf("[%s] handle kdp2 command = 0x%x\n", __FUNCTION__, header_stamp->job_id);
            // handle kdp2 commands ...
            if( KDP2_CONTROL_REBOOT == VMF_NNM_Handle_Plus_Command(cmd_buf)) {
                printf("stop command, _blRecvRunning = false \n");
                _blUsbCmdRunning = false;
            }
            continue;
        }
        else if (header_stamp->magic_type == KDP2_MAGIC_TYPE_CUSTOMIZED) // customized commands
        {
            // customized command to configure mipi camera
            if (header_stamp->job_id == JID_START_HICO_MIPI)
            {

                pthread_mutex_lock(&_mutex_camera_connect);

                printf("[%s] start_camera\n", __FUNCTION__);

                unsigned int resize_w = pHicoMipiInit->dwImageWidth;
                unsigned int resize_h = pHicoMipiInit->dwImageHeight;

	            if (init_video_source(pHicoMipiInit)) {
		            dbg_log("init_video_source failed!!\n");

                    pthread_mutex_unlock(&_mutex_camera_connect);
		            goto RELEASE_VIDEO;
	            }
                /* initializing the binder associated with the video source */
                if ((ptBind = init_bind(g_ptVsrcHandle)) == NULL) {
                    dbg_log("init_bind failed!!\n");

                    pthread_mutex_unlock(&_mutex_camera_connect);
                    goto RELEASE_VIDEO;
                }
                //! Get connect info
                VMF_BIND_Request(ptBind, resize_w, resize_h, resize_w, 0, &connect_info);  //! get default (captured) size of YUV

                pthread_cond_signal(&_cond_camera_connect);
                pthread_mutex_unlock(&_mutex_camera_connect);

                printf("[%s] configuration command received\n", __FUNCTION__);
                hico_mipi_config_response_t hico_mipi_resp;

                hico_mipi_resp.header_stamp.magic_type = KDP2_MAGIC_TYPE_CUSTOMIZED;
                hico_mipi_resp.header_stamp.job_id = JID_CAM_0_IMAGE;
                hico_mipi_resp.header_stamp.status_code = KP_SUCCESS;
                hico_mipi_resp.header_stamp.total_size = sizeof(hico_mipi_resp);
                hico_mipi_resp.num_cam_sensors = 1;

                //hico_mipi_cmd->mode;
                //hico_mipi_cmd->app_job_id;
                hico_mipi_resp.cam_settings[0].img_width = pHicoMipiInit->dwImageWidth;
                hico_mipi_resp.cam_settings[0].img_height = pHicoMipiInit->dwImageHeight;
                hico_mipi_resp.cam_settings[0].img_format = KP_IMAGE_FORMAT_YUV420;

                pthread_mutex_lock(&_mutex_usb_send_data);
                VMF_NNM_Usbd_Hal_Status usb_sts = VMF_NNM_Usbd_Hal_Bulk_Send(VMF_NNM_USB_ENDPOINT_DATA_IN, (void *)&hico_mipi_resp, sizeof(hico_mipi_resp), 0);
                pthread_mutex_unlock(&_mutex_usb_send_data);
                if (usb_sts != VMF_NNM_USBD_HAL_STATUS_OK) // KDRV_STATUS_USBD_TRANSFER_TERMINATED or KDRV_STATUS_USBD_TRANSFER_DISCONNECTED
                {
                    printf("error ! usbd_hal_bulk_send() ret = %d\n", usb_sts);
                    //return;
                }
            }
            else
            {
                dbg_log("[%s] error !!! wrong job_id = %d\n", __FUNCTION__, header_stamp->job_id);
            }
        }
        else
        {
            printf("[%s] error ! buffer begin with incorrect magic_type 0x%x, txLen %d\n", __FUNCTION__, header_stamp->magic_type, txLen);
        }
    }

RELEASE_VIDEO:
    if(ptBind)
        release_bind(ptBind);

    if(g_ptVsrcHandle)
	    release_video_source(g_ptVsrcHandle);

    if((void*)cmd_buf)
        free((void*)cmd_buf);
    dbg_log("[%s] exit ..\n", __FUNCTION__);
    return NULL;
}

void *kdp2_hico_update_result_thread(void *arg)
{
    (void)arg;
    uintptr_t buf_addr = 0;
    uintptr_t phy_buf_addr = 0;
    int buf_size = 0;
    int sts = 0;
    bool blRunning_dbg = false;

    dbg_log("[%s] starting ..\n", __FUNCTION__);
    if(app_hdr_recv_inf_cb == NULL) {
        printf("[%s] recv_inf_cb is NULL \n", __FUNCTION__);
        goto EXIT_UPDATE_RESULT_THREAD;
    }

    while (true == _blResultRunning) {
        dbg_log("[%s] VMF_NNM_Fifoq_Manager_Result_Dequeue\n", __FUNCTION__);
        // get result data from queue blocking wait
        int ret = VMF_NNM_Fifoq_Manager_Result_Dequeue(&buf_addr, &phy_buf_addr, &buf_size, -1);

        if (KP_FW_FIFOQ_ACCESS_FAILED_125 == ret) {
            continue;
        } else if (KP_SUCCESS != ret) {
            printf("[%s] Error: FIFO queue error %d.\n", __FUNCTION__, sts);
            goto EXIT_UPDATE_RESULT_THREAD;
        }

        kp_inference_header_stamp_t *header_stamp = (kp_inference_header_stamp_t *)buf_addr;
        //printf("header_stamp->status_code = %d \n", header_stamp->status_code);
        dbg_log("[%s] buf 0x%x len %d -- usb --> host\n", __FUNCTION__, buf_addr, header_stamp->total_size);
        sts = app_hdr_recv_inf_cb(buf_addr, &_blResultRunning); //printf result
        if (KP_SUCCESS != sts) {
            printf("[%s] Error: callback function error (%d)\n", __FUNCTION__, sts);
            goto EXIT_UPDATE_RESULT_THREAD;
        }

        // kp inference debug code
        if (blRunning_dbg && ((KDP2_MAGIC_TYPE_CHECKPOINT_DATA != header_stamp->magic_type) &&
                              (KDP2_MAGIC_TYPE_CHECKPOINT_DATA_V2 != header_stamp->magic_type))) {
            // send a signal notify the end of dbg process
            kp_inference_header_stamp_t dbg_ending;
            dbg_ending.magic_type = KDP2_MAGIC_TYPE_CHECKPOINT_DATA_V2;
            dbg_ending.total_size = sizeof(kp_inference_header_stamp_t);
            dbg_ending.job_id = 0;
            dbg_ending.status_code = KP_SUCCESS;
            pthread_mutex_lock(&_mutex_usb_send_data);
            VMF_NNM_Usbd_Hal_Bulk_Send(VMF_NNM_USB_ENDPOINT_DATA_IN, (void *)&dbg_ending, dbg_ending.total_size, 0/*2*1000*/);
            pthread_mutex_unlock(&_mutex_usb_send_data);
            blRunning_dbg = false;
        }

        header_stamp->job_id = JID_CAM_0_INF_RESULT;
        // send result to the host, blocking wait
        dbg_log("[%s] VMF_NNM_Usbd_Hal_Bulk_Send result \n", __FUNCTION__);
        pthread_mutex_lock(&_mutex_usb_send_data);
        VMF_NNM_Usbd_Hal_Status usb_sts = VMF_NNM_Usbd_Hal_Bulk_Send(VMF_NNM_USB_ENDPOINT_DATA_IN, (void *)buf_addr, header_stamp->total_size, 2 * 1000);
        pthread_mutex_unlock(&_mutex_usb_send_data);
        dbg_log("[%s] VMF_NNM_Usbd_Hal_Bulk_Send result ok\n", __FUNCTION__);
        if (usb_sts != VMF_NNM_USBD_HAL_STATUS_OK) // KDRV_STATUS_USBD_TRANSFER_TERMINATED or KDRV_STATUS_USBD_TRANSFER_DISCONNECTED
        {
            dbg_log("[%s] bulk send is terminated, sts %d\n", __FUNCTION__, usb_sts);
            if (false == _blResultRunning) {
                break;
            }
        }

        // kp inference debug code
        if ((KDP2_MAGIC_TYPE_CHECKPOINT_DATA == header_stamp->magic_type) ||
            (KDP2_MAGIC_TYPE_CHECKPOINT_DATA_V2 == header_stamp->magic_type)) {
            blRunning_dbg = true;
            header_stamp->status_code = 1; // to let ncpu go on
            continue;
        }

        // return free buf back to queue
        VMF_NNM_Fifoq_Manager_Result_Put_Free_Buffer(buf_addr, phy_buf_addr, buf_size, -1);
    }

EXIT_UPDATE_RESULT_THREAD:
    dbg_log("[%s] exit ..\n", __FUNCTION__);
    return NULL;
}

#define KN_NUM_STRING_LEN 9  // include tail \0'
int kdp2_hico_mipi_init(void)
{
    uint32_t kn_num = VMF_NNM_Get_Kn_Number();
    uint8_t ucKn_num_string[KN_NUM_STRING_LEN] = {0};
    uint16_t bcdDevice = KP_KDP2_FW_HICO_MODE_V2 | KP_KDP2_FW_LINUX_OS_V2;

    sprintf((char*)ucKn_num_string, "%08x", kn_num);

    // Check Usb Boot or Flash Boot
    int usb_boot = -1;
    int ret = VMF_NNM_Is_Usb_Boot_Mode(&usb_boot);
    if (KP_SUCCESS != ret) {
        printf("KDP2 get boot mode fail, %d...\n", ret);
        goto FUNC_OUT;
    }

    if (1 == usb_boot) {
        printf("KDP2 FW is running in usb-boot mode\n");
        bcdDevice |= KP_KDP2_FW_USB_TYPE_V2;
    } else if (0 == usb_boot) {
        printf("KDP2 FW is running in flash-boot mode\n");
        bcdDevice |= KP_KDP2_FW_FLASH_TYPE_V2;
    } else {
        /* something wrong in boot_config ... */
        ret = KP_FW_ERROR_INVALID_BOOT_CONFIG_119;
        goto FUNC_OUT;
    }

    //start USB driver and hook control transfer
    VMF_NNM_Usbd_Hal_Initialize(ucKn_num_string, bcdDevice, usb_link_status_callback, usb_user_control_callback);
    VMF_NNM_Usbd_Hal_Set_Enable(true);

FUNC_OUT:

    return ret;
}

/////////////////////////////////////////////////////////////////
