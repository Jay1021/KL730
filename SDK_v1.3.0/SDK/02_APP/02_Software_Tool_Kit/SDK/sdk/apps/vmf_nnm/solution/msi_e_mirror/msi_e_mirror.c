//
// Created by meimei on 2025/12/3.
//

#include <pthread.h>
#include <signal.h>
#include <bits/getopt_core.h>
#include <unistd.h>
#include <errno.h>
#include <sys/socket.h>
#include <sys/time.h>

#include "include/msi_e_mirror.h"

#include <string.h>

#include "../msi_common/log/include/log.h"
#include "../msi_common/log/include/log_config_utils.h"
#include "../msi_common/include/video_source_utils.h"
#include "../msi_common/include/nnm_model_utils.h"
#include "../msi_common/include/ssm_reader_utils.h"
#include "../msi_common/include/dma_utils.h"
#include "../msi_common/include/isp_utils.h"
#include "../msi_common/models/include/msi_model_utils.h"
#include "../msi_common/include/ifp_utils.h"
#include "../msi_common/include/yuv_utils.h"
#include "../msi_common/include/resize_utils.h"
#include "../msi_common/include/bgra8888_utils.h"
#include "../msi_common/include/play_wav_utils.h"
#include "../msi_common/text/include/text_utils.h"
#include "../msi_common/include/buffer_utils.h"
#include "../msi_common/include/version_utils.h"
#include "../msi_common/watchdog/include/watchdog_utils.h"
#include "../msi_common/include/memory_utils.h"
#include "../msi_common/include/time_utils.h"
#include "../msi_common/include/led_utils.h"
#include "../msi_common/include/mcu_utils.h"
#include "../msi_common/include/light_sensor_utils.h"
#include "../msi_common/socket/include/socket_utils.h"
#include "../msi_common/record/include/record_utils.h"

#include "include/warning_event_utils.h"
#include "include/warning_icon_utils.h"
#include "include/warning_area_utils.h"
#include "include/settings_utils.h"
#include "include/icon_utils.h"
#include "include/button_utils.h"
#include "config/include/sensor_config_utils.h"
#include "config/include/msi_e_mirror_config_utils.h"
#include "config/include/model_config_utils.h"
#include "config/include/voc_config_utils.h"
#include "config/include/config_utils.h"
#include "config/include/warning_area_config_utils.h"
#include "config/include/number_text_image_config_utils.h"
#include "config/include/screen_auto_dimming_config_utils.h"
#include "config/include/shutdown_icon_utils.h"
#include "config/include/msi_e_mirror_image_utils.h"

#include "include/settings_view_adjust_utils.h"
#include "include/settings_rear_distance_guide_utils.h"
#include "include/settings_alert_area_utils.h"
#include "include/settings_volume_utils.h"
#include "include/settings_screen_brightness_utils.h"
#include "include/settings_side_utils.h"
#include "include/settings_reset_utils.h"
#include "include/number_text_image_utils.h"
#include "include/version.h"

#include "../../../../vtcs_root_leipzig/include/vmf/vmf_nnm_fifoq_manager.h"
#include "../../../../vtcs_root_leipzig/include/vmf/vmf_nnm_inference_app.h"
#include "../../../../vtcs_root_leipzig/include/util/mem_broker.h"
#include "../../../../vtcs_root_leipzig/include/util/vmf_log.h"


/*****************************/
/**            Log          **/
/*****************************/
#define LOG_APP_NAME            "MSI_E_MIRROR"
#define LOG_FILE_DEFAULT_PATH   "/mnt/flash/leipzig/msi/.logs/msi_e_mirror"
static char                     *msiLogConfigPath   = NULL;
static MSI_LOG_CONFIG_INFO_T    msiLogConfig;


/*****************************/
/**        Watchdog         **/
/*****************************/
int watchdogEnable = 0;
int watchdogTimeout = 10;


/*****************************/
/**         Version         **/
/*****************************/
char kernelVersion[128];
char dtbVersion[128];
char mcuVersion[64];


/*****************************/
/**          Mode           **/
/*****************************/
E_MIRROR_MODE mode = E_MIRROR_MODE_NORMAL;


/*****************************/
/**         Config          **/
/*****************************/
char* configPath = NULL;

// MSI e mirror config// release icon buffer
char* msiEMirrorConfigPath = NULL;
MSI_E_MIRROR_CONFIG_INFO_T msiEMirrorConfig;

// MSI e mirror image
char* msiEMirrorImageConfigPath = NULL;
MSI_E_MIRROR_IMAGE_CONFIG_INFO_T msiEMirrorImageConfig[MSI_E_MIRROR_IMAGE_NUM];

// sensor config
char* sensorConfigPath = NULL;

// model config
char* modelConfigPath = NULL;
MODEL_CONFIG_INFO_T modelConfig;

// voc config
char* vocConfigPath = NULL;
VOC_INFO_T vocInfo;

//CONFIG_INFO_T config;

// warning area config
char* warningAreaConfigPath;
WARNING_AREA_CONFIG_INFO_T warningAreaConfig[WARNING_AREA_NUM];
//WARNING_AREA_INFO_T warningAreaConfig[WARNING_Aset_side_by_buttonREA_NUM];

// warning icon config
char* warningIconConfigPath;
WARNING_ICON_CONFIG_INFO_T warningIconConfig[WARNING_ICON_TYPE_NUM];

// settings icon config
char* settingsIconConfigPath;
SETTINGS_CONTROL_BAR_INFO_T settingsControlBar[SETTINGS_CONTROL_BAR_NUM];
SETTINGS_CONFIG_INFO_T settingsConfig[SETTINGS_TYPE_NUM];

// number text image config
char* numberTextImageConfigPath;
NUMBER_TEXT_IMAGE_CONFIG_INFO_T numberTextImageConfig[NUMBER_TEXT_IMAGE_NUM];

// screen auto dimming config
char* screenAutoDimmingConfigPath;
SCREEN_AUTO_DIMMING_CONFIG_INFO_T screenAutoDimmingConfig;

// shutdown icon config
char* shutdownIconConfigPath;
SHUTDOWN_ICON_CONFIG_INFO_T shutdownIconConfig[SHUTDOWN_ICON_TYPE_NUM];


/*****************************/
/**    Information Text     **/
/*****************************/
char* textFontPath = "./kp_firmware/font/Arial.ttf";
TEXT_FONT_INFO_T textFontInfo;
int fontReady = 0;


/*****************************/
/**       Video Source      **/
/*****************************/
SENSOR_INFO_T sensorInfo[MAX_SENSOR_NUM];


/*****************************/
/**            DMA          **/
/*****************************/
VMF_DMA_HANDLE_T* ptVOCDmaHandle;
VMF_DMA_DESCRIPTOR_T* ptVOCDma2dDescYUV;
VMF_DMA_HANDLE_T* ptPIP1DmaHandle;
VMF_DMA_DESCRIPTOR_T* ptPIP1Dma2dDescBGRA;
VMF_DMA_HANDLE_T* ptPIP2DmaHandle;
VMF_DMA_DESCRIPTOR_T* ptPIP2Dma2dDescBGRA;
VMF_DMA_HANDLE_T* ptModelDmaHandle;
VMF_DMA_DESCRIPTOR_T* ptModelDma2dDescYUV;
VMF_DMA_HANDLE_T* ptSettingsDmaHandle;
VMF_DMA_DESCRIPTOR_T* ptSettingsDma2dDescBGRA;


/*****************************/
/**        ISP Rotate       **/
/*****************************/
VMF_ISP_HANDLE_T* ptIspRotateHandle;


/*****************************/
/**            VOC          **/
/*****************************/
VMF_VDISP_HANDLE_T* pVdispHandle;


/*****************************/
/**           PIP 1         **/
/*****************************/
unsigned int pip1QueueIndex = 0;
VMF_VIDEO_BUF_T pip1BackgroundBufferBGRA[VMF_VIDEO_DISPLAY_MIN_QUEUE_SIZE];
int pip1BackgroundBufferSize = 0;
int pip1ShowFinish = 0;


/*****************************/
/**           PIP 2         **/
/*****************************/
unsigned int pip2QueueIndex = 0;


/*****************************/
/**          Model          **/
/*****************************/
E_MIRROR_MODEL_RESULT_INFO_T modelResult = {0};


/*****************************/
/**      Warning Event      **/
/*****************************/
WARNING_EVENT_INFO_T warningEvent = {0};
pthread_mutex_t warningEventMutex = PTHREAD_MUTEX_INITIALIZER;


/*****************************/
/**         Thread          **/
/*****************************/
pthread_t vocThread;
pthread_t pip1Thread;
pthread_t pip2Thread;
pthread_t encoderThread;
pthread_t modelInferenceThread;
pthread_t bufferManagerEnqueueThread;
pthread_t inferenceDispatcherThread;
pthread_t buttonEventThread;
pthread_t settingsThread;
pthread_t speakerThread;
pthread_t logMessageThread;
pthread_t screenAutoDimmingThread;
pthread_t mcuMonitorThread;
pthread_t msiRecordClientThread;


/*****************************/
/**       MSI Record        **/
/*****************************/
static MSI_RECORD_CLIENT_CTX_T msiRecordClients[2] = {
    { .uid = "cam1", .socketId = -1 },
    { .uid = "cam2", .socketId = -1 },
};

static unsigned char recordIconRed[3]  = {76,  85,  255};  // R=255 G=0   B=0
static unsigned char recordIconGray[3] = {128, 128, 128};  // R=128 G=128 B=128


/*****************************/
/**      Button Event       **/
/*****************************/
BUTTON_INFO_T buttonInfo = {BUTTON_TYPE_NONE, BUTTON_EVENT_VALUE_TYPE_NONE, 0};


/*****************************/
/**        Settings         **/
/*****************************/
SETTINGS_CONFIG_INFO_T* previousSetting = NULL;
SETTINGS_CONFIG_INFO_T* currentSetting = NULL;
int settingShowFinish = 1;


/*****************************/
/**           Flag          **/
/*****************************/
int running = 1;
int encoderRunning = 0;
bool bufferManagerRunning = true;
bool inferenceDispatchRunning = true;


/*****************************/
/**           Color         **/
/*****************************/
int TRANSPARENT_COLOR_BGRA[4] = {0, 0, 0, 0};


/*****************************/
/**          Volume         **/
/*****************************/
SPEAKER_VOLUME_INFO_T* currentVolume;


/*****************************/
/**          Memory         **/
/*****************************/
MEMORY_INFO memoryInfo;
char memoryInfoStr[128];


/*****************************/
/**           ACC           **/
/*****************************/
// int accStatus = 1;          // 0: Off, 1: On
long shutdownStartTimeMs = 0;   // set when ACC transitions to OFF, reset to 0 when ACC is ON
int shutdownAnimationFrameIndex = 0;
char *shuttingDownStr = "Shutting down...";


/*****************************************************************************/
/*                      Video Source Init Callback                           */
/*****************************************************************************/
void vsrc_0_init_callback(unsigned int width, unsigned int height) {
    print_logs(LL_INFO, true, "[%s] width: %d, height: %d\n", __func__ , width, height);
    memset(&sensorInfo[0].g_tLayout, 0, sizeof(VMF_LAYOUT_T));
    sensorInfo[0].g_tLayout.dwCanvasWidth = width;
    sensorInfo[0].g_tLayout.dwCanvasHeight = height;
    sensorInfo[0].g_tLayout.dwVideoPosX = 0;
    sensorInfo[0].g_tLayout.dwVideoPosY = 0;
    sensorInfo[0].g_tLayout.dwVideoWidth = width;
    sensorInfo[0].g_tLayout.dwVideoHeight = height;
}
void vsrc_1_init_callback(unsigned int width, unsigned int height) {
    print_logs(LL_INFO, true, "[%s] width: %d, height: %d\n", __func__ , width, height);
    memset(&sensorInfo[1].g_tLayout, 0, sizeof(VMF_LAYOUT_T));
    sensorInfo[1].g_tLayout.dwCanvasWidth = width;
    sensorInfo[1].g_tLayout.dwCanvasHeight = height;
    sensorInfo[1].g_tLayout.dwVideoPosX = 0;
    sensorInfo[1].g_tLayout.dwVideoPosY = 0;
    sensorInfo[1].g_tLayout.dwVideoWidth = width;
    sensorInfo[1].g_tLayout.dwVideoHeight = height;
}
void (*vsrc_init_callback[MAX_SENSOR_NUM])() = {
        vsrc_0_init_callback,
        vsrc_1_init_callback
};


/*****************************************************************************/
/*                                   Mode                                    */
/*****************************************************************************/
void setMode(const E_MIRROR_MODE nextMode) {
    mode = nextMode;

    switch (nextMode) {
        case E_MIRROR_MODE_NORMAL:
            set_logs_level(LL_ERROR);
            break;

        case E_MIRROR_MODE_SETTINGS:
            break;

        case E_MIRROR_MODE_DEBUG:
            set_logs_level(LL_DEBUG | LL_INFO | LL_WARNING | LL_ERROR | LL_SUCCESS);
            break;

        case E_MIRROR_MODE_SHUTDOWN:
            break;

        case E_MIRROR_MODE_POWEROFF:
            break;
    }
}


// MARK: - VOC
/*****************************************************************************/
/*                                    VOC                                    */
/*****************************************************************************/
void *voc_thread_method() {
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "*********************************************\n");
    print_logs(LL_INFO, true, "**********       VOC Thread        **********\n");
    print_logs(LL_INFO, true, "*********************************************\n");
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "VOC thread starting...\n");

    // memory queue
    unsigned int queueIndex = 0;

    // background buffer
    unsigned int backgroundWidth = vocInfo.canvasWidth;
    unsigned int backgroundHeight = vocInfo.canvasHeight;
    unsigned int backgroundBufferLength = backgroundWidth * backgroundHeight * 1.5;
    unsigned int ySize = backgroundWidth * backgroundHeight;
    unsigned int uSize = ySize >> 2;
    void* backgroundBufferYUV = create_yuv_image(ptVOCDmaHandle,
                                                 backgroundWidth, backgroundHeight,
                                                 vocInfo.canvasBackgroundYUV, 0);

    // camera 1
    ssm_buffer_t ssmBuffer1[VMF_VIDEO_DISPLAY_MIN_QUEUE_SIZE];
    VMF_VSRC_SSM_OUTPUT_INFO_T vsrcSsmReaderInfo1;
    memset(ssmBuffer1, 0, sizeof(ssm_buffer_t)*VMF_VIDEO_DISPLAY_MIN_QUEUE_SIZE);
    memset(&vsrcSsmReaderInfo1, 0, sizeof(VMF_VSRC_SSM_OUTPUT_INFO_T));
    VMF_RS_HANDLE_T* camera1ResizeHandle = NULL;
    void* camera1ResizeBuffer = NULL;
    if (sensorInfo[0].width != msiEMirrorConfig.sensorShowInfo[0].resizeWidth || sensorInfo[0].height != msiEMirrorConfig.sensorShowInfo[0].resizeHeight) {
        camera1ResizeHandle = init_resize_handle(sensorInfo[0].width, sensorInfo[0].height, sensorInfo[0].width,
                                                 ISP_RS_ITP_MODE_BICUBIC, 1, 1,
                                                 msiEMirrorConfig.sensorShowInfo[0].resizeWidth, msiEMirrorConfig.sensorShowInfo[0].resizeHeight, msiEMirrorConfig.sensorShowInfo[0].resizeWidth);
        camera1ResizeBuffer = create_vmf_buffer(msiEMirrorConfig.sensorShowInfo[0].resizeWidth * msiEMirrorConfig.sensorShowInfo[0].resizeHeight * 3 / 2);
    } else {
        (void) camera1ResizeHandle;
    }

    // camera 2
    ssm_buffer_t ssmBuffer2[VMF_VIDEO_DISPLAY_MIN_QUEUE_SIZE];
    VMF_VSRC_SSM_OUTPUT_INFO_T vsrcSsmReaderInfo2;
    memset(ssmBuffer2, 0, sizeof(ssm_buffer_t)*VMF_VIDEO_DISPLAY_MIN_QUEUE_SIZE);
    memset(&vsrcSsmReaderInfo2, 0, sizeof(VMF_VSRC_SSM_OUTPUT_INFO_T));
    VMF_RS_HANDLE_T* camera2ResizeHandle = NULL;
    void* camera2ResizeBuffer = NULL;
    if (sensorInfo[1].width != msiEMirrorConfig.sensorShowInfo[1].resizeWidth || sensorInfo[1].height != msiEMirrorConfig.sensorShowInfo[1].resizeHeight) {
        camera2ResizeHandle = init_resize_handle(sensorInfo[1].width, sensorInfo[1].height, sensorInfo[1].width,
                                                 ISP_RS_ITP_MODE_BICUBIC, 1, 1,
                                                 msiEMirrorConfig.sensorShowInfo[1].resizeWidth, msiEMirrorConfig.sensorShowInfo[1].resizeHeight, msiEMirrorConfig.sensorShowInfo[1].resizeWidth);
        camera2ResizeBuffer = create_vmf_buffer(msiEMirrorConfig.sensorShowInfo[1].resizeWidth * msiEMirrorConfig.sensorShowInfo[1].resizeHeight * 3 / 2);
    } else {
        (void) camera2ResizeHandle;
    }

    // video output (voc)
    VMF_VIDEO_BUF_T vocBuffer[VMF_VIDEO_DISPLAY_MIN_QUEUE_SIZE];
    memset(vocBuffer, 0, sizeof(VMF_VIDEO_BUF_T)*VMF_VIDEO_DISPLAY_MIN_QUEUE_SIZE);
    for (int queueNum = 0; queueNum < VMF_VIDEO_DISPLAY_MIN_QUEUE_SIZE; ++queueNum) {
        vocBuffer[queueNum].apbyVirtAddr[0] = MemBroker_GetMemory(backgroundBufferLength, VMF_ALIGN_TYPE_DEFAULT);
        vocBuffer[queueNum].apbyVirtAddr[1] = vocBuffer[queueNum].apbyVirtAddr[0] + ySize;
        vocBuffer[queueNum].apbyVirtAddr[2] = vocBuffer[queueNum].apbyVirtAddr[1] + uSize;
    }

    // dividing line
    msiEMirrorConfig.dividingLine.buffer = create_yuv_image(ptVOCDmaHandle,
                                                            msiEMirrorConfig.dividingLine.width, msiEMirrorConfig.dividingLine.height,
                                                            msiEMirrorConfig.dividingLine.yuvColor, 0);

    // vehicle rear line
    msiEMirrorConfig.vehicleRearLine.buffer = create_yuv_image(ptVOCDmaHandle,
                                                               msiEMirrorConfig.vehicleRearLine.width, msiEMirrorConfig.vehicleRearLine.height,
                                                               msiEMirrorConfig.vehicleRearLine.yuvColor, 0);

    // distance line
    msiEMirrorConfig.distanceLine10m.buffer = create_yuv_image(ptVOCDmaHandle,
                                                     msiEMirrorConfig.distanceLine10m.width, msiEMirrorConfig.distanceLine10m.height,
                                                     msiEMirrorConfig.distanceLine10m.yuvColor, 0);
    msiEMirrorConfig.distanceLine15m.buffer = create_yuv_image(ptVOCDmaHandle,
                                                     msiEMirrorConfig.distanceLine15m.width, msiEMirrorConfig.distanceLine15m.height,
                                                     msiEMirrorConfig.distanceLine15m.yuvColor, 0);
    msiEMirrorConfig.distanceLine20m.buffer = create_yuv_image(ptVOCDmaHandle,
                                                     msiEMirrorConfig.distanceLine20m.width, msiEMirrorConfig.distanceLine20m.height,
                                                     msiEMirrorConfig.distanceLine20m.yuvColor, 0);



    /** Loop **/
    while (running) {
        watchdog_kick();
        long startTimestamp = getTimeMillisecond();

        /** Camera 1 **/
        // get camera 1 frame buffer
        if (SSM_Reader_ReturnReceiveBuff(sensorInfo[0].ptSsmHandle, &ssmBuffer1[queueIndex]) != 0) {
            print_logs(LL_ERROR, true, "Get camera 1 frame buffer [SSM_Reader_ReturnReceiveBuff] failed!!!\n");

        } else {
            VMF_VSRC_SSM_GetInfo(ssmBuffer1[queueIndex].buffer, &vsrcSsmReaderInfo1);

            if (camera1ResizeHandle != NULL) {
                // void* camera1ResizeBuffer = resize_yuv(camera1ResizeHandle,
                //                                        ssmBuffer1[queueIndex].buffer, vsrcSsmReaderInfo1.dwWidth, vsrcSsmReaderInfo1.dwHeight, vsrcSsmReaderInfo1.dwOffset,
                //                                        msiEMirrorConfig.sensorShowInfo[0].resizeWidth, msiEMirrorConfig.sensorShowInfo[0].resizeHeight,
                //                                        0);
                resize_yuv(camera1ResizeHandle,
                   ssmBuffer1[queueIndex].buffer, vsrcSsmReaderInfo1.dwWidth, vsrcSsmReaderInfo1.dwHeight, vsrcSsmReaderInfo1.dwOffset,
                  camera1ResizeBuffer, msiEMirrorConfig.sensorShowInfo[0].resizeWidth, msiEMirrorConfig.sensorShowInfo[0].resizeHeight,
                   0);
                crop_paste_yuv_image(ptVOCDmaHandle, ptVOCDma2dDescYUV,
                                     camera1ResizeBuffer, msiEMirrorConfig.sensorShowInfo[0].resizeWidth, msiEMirrorConfig.sensorShowInfo[0].resizeHeight,
                                     msiEMirrorConfig.sensorShowInfo[0].resizeWidth, NULL,
                                     backgroundBufferYUV, backgroundWidth, backgroundHeight, VMF_64_ALIGN(backgroundWidth),
                                     msiEMirrorConfig.sensorShowInfo[0].cropStartX, msiEMirrorConfig.sensorShowInfo[0].cropStartY,
                                     msiEMirrorConfig.sensorShowInfo[0].cropWidth, msiEMirrorConfig.sensorShowInfo[0].cropHeight,
                                     msiEMirrorConfig.sensorShowInfo[0].showVocStartX, msiEMirrorConfig.sensorShowInfo[0].showVocStartY,
                                     0);
                // MemBroker_FreeMemory(camera1ResizeBuffer);

            } else {
                crop_paste_yuv_image(ptVOCDmaHandle, ptVOCDma2dDescYUV,
                                     ssmBuffer1[queueIndex].buffer, vsrcSsmReaderInfo1.dwWidth, vsrcSsmReaderInfo1.dwHeight,
                                     vsrcSsmReaderInfo1.dwYStride, vsrcSsmReaderInfo1.dwOffset,
                                     backgroundBufferYUV, backgroundWidth, backgroundHeight, VMF_64_ALIGN(backgroundWidth),
                                     msiEMirrorConfig.sensorShowInfo[0].cropStartX, msiEMirrorConfig.sensorShowInfo[0].cropStartY,
                                     msiEMirrorConfig.sensorShowInfo[0].cropWidth, msiEMirrorConfig.sensorShowInfo[0].cropHeight,
                                     msiEMirrorConfig.sensorShowInfo[0].showVocStartX, msiEMirrorConfig.sensorShowInfo[0].showVocStartY,
                                     0);
            }
        }
        MemBroker_CacheCopyBack(backgroundBufferYUV, backgroundBufferLength);

        /** Camera 2 **/
        // get camera 2 frame buffer
        if (SSM_Reader_ReturnReceiveBuff(sensorInfo[1].ptSsmHandle, &ssmBuffer2[queueIndex]) != 0) {
            print_logs(LL_ERROR, true, "Get camera 2 frame buffer [SSM_Reader_ReturnReceiveBuff] failed!!!\n");

        } else {
            VMF_VSRC_SSM_GetInfo(ssmBuffer2[queueIndex].buffer, &vsrcSsmReaderInfo2);

            if (camera2ResizeHandle != NULL) {
                // void* camera2ResizeBuffer = resize_yuv(camera2ResizeHandle,
                //                                        ssmBuffer2[queueIndex].buffer, vsrcSsmReaderInfo2.dwWidth, vsrcSsmReaderInfo2.dwHeight, vsrcSsmReaderInfo2.dwOffset,
                //                                        msiEMirrorConfig.sensorShowInfo[1].resizeWidth, msiEMirrorConfig.sensorShowInfo[1].resizeHeight,
                //                                        0);
                resize_yuv(camera2ResizeHandle,
                   ssmBuffer2[queueIndex].buffer, vsrcSsmReaderInfo2.dwWidth, vsrcSsmReaderInfo2.dwHeight, vsrcSsmReaderInfo2.dwOffset,
                  camera2ResizeBuffer, msiEMirrorConfig.sensorShowInfo[1].resizeWidth, msiEMirrorConfig.sensorShowInfo[1].resizeHeight,
                   0);
                crop_paste_yuv_image(ptVOCDmaHandle, ptModelDma2dDescYUV,
                                     camera2ResizeBuffer, msiEMirrorConfig.sensorShowInfo[1].resizeWidth, msiEMirrorConfig.sensorShowInfo[1].resizeHeight,
                                     msiEMirrorConfig.sensorShowInfo[1].resizeWidth, NULL,
                                     backgroundBufferYUV, backgroundWidth, backgroundHeight, VMF_64_ALIGN(backgroundWidth),
                                     msiEMirrorConfig.sensorShowInfo[1].cropStartX, msiEMirrorConfig.sensorShowInfo[1].cropStartY,
                                     msiEMirrorConfig.sensorShowInfo[1].cropWidth, msiEMirrorConfig.sensorShowInfo[1].cropHeight,
                                     msiEMirrorConfig.sensorShowInfo[1].showVocStartX, msiEMirrorConfig.sensorShowInfo[1].showVocStartY,
                                     0);
                // MemBroker_FreeMemory(camera2ResizeBuffer);

            } else {
                crop_paste_yuv_image(ptVOCDmaHandle, ptModelDma2dDescYUV,
                                     ssmBuffer2[queueIndex].buffer, vsrcSsmReaderInfo2.dwWidth, vsrcSsmReaderInfo2.dwHeight,
                                     vsrcSsmReaderInfo2.dwYStride, vsrcSsmReaderInfo2.dwOffset,
                                     backgroundBufferYUV, backgroundWidth, backgroundHeight, VMF_64_ALIGN(backgroundWidth),
                                     msiEMirrorConfig.sensorShowInfo[1].cropStartX, msiEMirrorConfig.sensorShowInfo[1].cropStartY,
                                     msiEMirrorConfig.sensorShowInfo[1].cropWidth, msiEMirrorConfig.sensorShowInfo[1].cropHeight,
                                     msiEMirrorConfig.sensorShowInfo[1].showVocStartX, msiEMirrorConfig.sensorShowInfo[1].showVocStartY,
                                     0);
            }
        }
        MemBroker_CacheCopyBack(backgroundBufferYUV, backgroundBufferLength);

        /** Dividing Line **/
        crop_paste_yuv_image(ptVOCDmaHandle, ptModelDma2dDescYUV,
                             msiEMirrorConfig.dividingLine.buffer,
                             msiEMirrorConfig.dividingLine.width, msiEMirrorConfig.dividingLine.height, msiEMirrorConfig.dividingLine.width, NULL,
                             backgroundBufferYUV, backgroundWidth, backgroundHeight, VMF_64_ALIGN(backgroundWidth),
                             0, 0,
                             msiEMirrorConfig.dividingLine.width, msiEMirrorConfig.dividingLine.height,
                             msiEMirrorConfig.dividingLine.x, msiEMirrorConfig.dividingLine.y,
                             0);
//        MemBroker_CacheCopyBack(backgroundBufferYUV, backgroundBufferLength);

        /** Vehicle Rear Line **/
        crop_paste_yuv_image(ptVOCDmaHandle, ptModelDma2dDescYUV,
                             msiEMirrorConfig.vehicleRearLine.buffer,
                             msiEMirrorConfig.vehicleRearLine.width, msiEMirrorConfig.vehicleRearLine.height, msiEMirrorConfig.vehicleRearLine.width, NULL,
                             backgroundBufferYUV, backgroundWidth, backgroundHeight, VMF_64_ALIGN(backgroundWidth),
                             0, 0,
                             msiEMirrorConfig.vehicleRearLine.width, msiEMirrorConfig.vehicleRearLine.height,
                             msiEMirrorConfig.vehicleRearLine.x, msiEMirrorConfig.vehicleRearLine.y,
                             0);
//        MemBroker_CacheCopyBack(backgroundBufferYUV, backgroundBufferLength);

        /** Distance Line **/
        crop_paste_yuv_image(ptVOCDmaHandle, ptModelDma2dDescYUV,
                             msiEMirrorConfig.distanceLine10m.buffer,
                             msiEMirrorConfig.distanceLine10m.width, msiEMirrorConfig.distanceLine10m.height, msiEMirrorConfig.distanceLine10m.width, NULL,
                             backgroundBufferYUV, backgroundWidth, backgroundHeight, VMF_64_ALIGN(backgroundWidth),
                             0, 0,
                             msiEMirrorConfig.distanceLine10m.width, msiEMirrorConfig.distanceLine10m.height,
                             msiEMirrorConfig.distanceLine10m.x, msiEMirrorConfig.distanceLine10m.y,
                             0);
        crop_paste_yuv_image(ptVOCDmaHandle, ptModelDma2dDescYUV,
                             msiEMirrorConfig.distanceLine15m.buffer,
                             msiEMirrorConfig.distanceLine15m.width, msiEMirrorConfig.distanceLine15m.height, msiEMirrorConfig.distanceLine15m.width, NULL,
                             backgroundBufferYUV, backgroundWidth, backgroundHeight, VMF_64_ALIGN(backgroundWidth),
                             0, 0,
                             msiEMirrorConfig.distanceLine15m.width, msiEMirrorConfig.distanceLine15m.height,
                             msiEMirrorConfig.distanceLine15m.x, msiEMirrorConfig.distanceLine15m.y,
                             0);
        crop_paste_yuv_image(ptVOCDmaHandle, ptModelDma2dDescYUV,
                             msiEMirrorConfig.distanceLine20m.buffer,
                             msiEMirrorConfig.distanceLine20m.width, msiEMirrorConfig.distanceLine20m.height, msiEMirrorConfig.distanceLine20m.width, NULL,
                             backgroundBufferYUV, backgroundWidth, backgroundHeight, VMF_64_ALIGN(backgroundWidth),
                             0, 0,
                             msiEMirrorConfig.distanceLine20m.width, msiEMirrorConfig.distanceLine20m.height,
                             msiEMirrorConfig.distanceLine20m.x, msiEMirrorConfig.distanceLine20m.y,
                             0);
        MemBroker_CacheCopyBack(backgroundBufferYUV, backgroundBufferLength);

        /****************************************/
        /*****             Debug            *****/
        /****************************************/
        if (mode == E_MIRROR_MODE_DEBUG) {
            /** Draw model result **/
            for (int boxIndex = 0; boxIndex < modelResult.boxCount; ++boxIndex) {
                if (modelResult.boxes[boxIndex].warningAreaLevel == WARNING_AREA_LEVEL_NONE) {
                    draw_bounding_box_on_yuv_image(ptVOCDmaHandle, ptVOCDma2dDescYUV,
                                                   modelResult.boxes[boxIndex].box,
                                                   6, vocInfo.canvasBackgroundYUV,
                                                   backgroundBufferYUV, backgroundWidth, backgroundHeight, VMF_64_ALIGN(backgroundWidth),
                                                   0);
                } else {
                    draw_bounding_box_on_yuv_image(ptVOCDmaHandle, ptVOCDma2dDescYUV,
                                                   modelResult.boxes[boxIndex].box,
                                                   6, warningAreaConfig[modelResult.boxes[boxIndex].warningAreaLevel - 1].lineYUVColor,
                                                   backgroundBufferYUV, backgroundWidth, backgroundHeight, VMF_64_ALIGN(backgroundWidth),
                                                   0);
                }
            }
            MemBroker_CacheCopyBack(backgroundBufferYUV, backgroundBufferLength);

            /** Debug Message **/
            // memory
            memoryInfo = get_memory_info();
            snprintf(memoryInfoStr, 128, "%.2f MB (total: %.2f MB)", (double) memoryInfo.freeMemory / 1024, (double) memoryInfo.totalMemory / 1024);
            write_text_to_yuv420(backgroundBufferYUV, backgroundWidth, backgroundHeight, &textFontInfo, "Memory free :", 15, 10, 20);
            write_text_to_yuv420(backgroundBufferYUV, backgroundWidth, backgroundHeight, &textFontInfo, memoryInfoStr, 15, 100, 20);

            // kernel version
            write_text_to_yuv420(backgroundBufferYUV, backgroundWidth, backgroundHeight, &textFontInfo, "Kernel version :", 15, 10, 40);
            write_text_to_yuv420(backgroundBufferYUV, backgroundWidth, backgroundHeight, &textFontInfo, kernelVersion, 15, 100, 40);

            // dtb version
            write_text_to_yuv420(backgroundBufferYUV, backgroundWidth, backgroundHeight, &textFontInfo, "dtb version :", 15, 10, 60);
            write_text_to_yuv420(backgroundBufferYUV, backgroundWidth, backgroundHeight, &textFontInfo, dtbVersion, 15, 100, 60);

            // app version
            write_text_to_yuv420(backgroundBufferYUV, backgroundWidth, backgroundHeight, &textFontInfo, "App version :", 15, 10, 80);
            write_text_to_yuv420(backgroundBufferYUV, backgroundWidth, backgroundHeight, &textFontInfo, VERSION, 15, 100, 80);

            // MCU firmware version
            write_text_to_yuv420(backgroundBufferYUV, backgroundWidth, backgroundHeight, &textFontInfo, "MCU FW :", 15, 10, 100);
            write_text_to_yuv420(backgroundBufferYUV, backgroundWidth, backgroundHeight, &textFontInfo, mcuVersion[0] != '\0' ? mcuVersion : "unknown", 15, 100, 100);

            // Frame time (ms)
            const long costTime = getTimeMillisecond() - startTimestamp;
            char costTimeStr[128];
            snprintf(costTimeStr, 128, "%ld", costTime);
            write_text_to_yuv420(backgroundBufferYUV, backgroundWidth, backgroundHeight, &textFontInfo, "Frame time :", 15, 10, 120);
            write_text_to_yuv420(backgroundBufferYUV, backgroundWidth, backgroundHeight, &textFontInfo, costTimeStr, 15, 100, 120);
            // if (costTime > 100)
            //     print_logs_and_name(LL_ERROR, __FILE__, __FUNCTION__, "Time: %ld ms\n", getTimeMillisecond() - startTimestamp);

            // FPS
            double fps = 1000.0 / costTime;
            char fpsStr[128];
            snprintf(fpsStr, 128, "%.2f", fps);
            write_text_to_yuv420(backgroundBufferYUV, backgroundWidth, backgroundHeight, &textFontInfo, "FPS :", 15, 10, 140);
            write_text_to_yuv420(backgroundBufferYUV, backgroundWidth, backgroundHeight, &textFontInfo, fpsStr, 15, 100, 140);

            MemBroker_CacheCopyBack(backgroundBufferYUV, backgroundBufferLength);
        }


        /** Record icon **/
        const int cam1Recording = msiRecordClients[0].lastRes.status == MSI_RECORD_STATUS_RECORDING || msiRecordClients[0].lastRes.status == MSI_RECORD_STATUS_CYCLIC_STORAGE_RECORDING;
        const int cam2Recording = msiRecordClients[1].lastRes.status == MSI_RECORD_STATUS_RECORDING || msiRecordClients[1].lastRes.status == MSI_RECORD_STATUS_CYCLIC_STORAGE_RECORDING;
        if (cam1Recording && cam2Recording) {
            if (getTimeMillisecond() / 1000 % 2 == 0) {
                draw_circle_on_yuv_image(backgroundBufferYUV, backgroundWidth, backgroundHeight,
                                 (Point){21, 21}, 10, 10, recordIconRed, recordIconRed);
            }

            // Recording time (always visible while recording, regardless of blink state)
            char recTimeStr[16];
            long totalSec = (long)(msiRecordClients[0].lastRes.info.recordedMs / 1000);
            snprintf(recTimeStr, sizeof(recTimeStr), "%02ld:%02ld", totalSec / 60, totalSec % 60);
            write_text_to_yuv420(backgroundBufferYUV, backgroundWidth, backgroundHeight, &textFontInfo, recTimeStr, 30, 50, 30);

            MemBroker_CacheCopyBack(backgroundBufferYUV, backgroundBufferLength);

        } else {
            draw_circle_on_yuv_image(backgroundBufferYUV, backgroundWidth, backgroundHeight,
                                 (Point){21, 21}, 10, 10, recordIconGray, recordIconGray);
            MemBroker_CacheCopyBack(backgroundBufferYUV, backgroundBufferLength);
        }

        // if (msiEMirrorImageConfig[MSI_E_MIRROR_IMAGE_TYPE_RECORD_ENABLE].image.buffer != NULL) {
        //     const int cam1Recording = msiRecordClients[0].lastRes.status == MSI_RECORD_STATUS_RECORDING || msiRecordClients[0].lastRes.status == MSI_RECORD_STATUS_CYCLIC_STORAGE_RECORDING;
        //     const int cam2Recording = msiRecordClients[1].lastRes.status == MSI_RECORD_STATUS_RECORDING || msiRecordClients[1].lastRes.status == MSI_RECORD_STATUS_CYCLIC_STORAGE_RECORDING;
        //     if (cam1Recording && cam2Recording) {
        //         if (getTimeMillisecond() / 1000 % 2 == 0) {
        //             paste_image_dma(ptVOCDmaHandle, ptVOCDma2dDescYUV,
        //                         msiEMirrorImageConfig[MSI_E_MIRROR_IMAGE_TYPE_RECORD_ENABLE].image,
        //                         backgroundBufferYUV, backgroundWidth, backgroundHeight, VMF_64_ALIGN(backgroundWidth));
        //         }
        //
        //         // Recording time (always visible while recording, regardless of blink state)
        //         char recTimeStr[16];
        //         long totalSec = (long)(msiRecordClients[0].lastRes.info.recordedMs / 1000);
        //         snprintf(recTimeStr, sizeof(recTimeStr), "%02ld:%02ld", totalSec / 60, totalSec % 60);
        //         write_text_to_yuv420(backgroundBufferYUV, backgroundWidth, backgroundHeight, &textFontInfo, recTimeStr, 30, 50, 30);
        //
        //         MemBroker_CacheCopyBack(backgroundBufferYUV, backgroundBufferLength);
        //
        //     } else {
        //         paste_image_dma(ptVOCDmaHandle, ptVOCDma2dDescYUV,
        //                         msiEMirrorImageConfig[MSI_E_MIRROR_IMAGE_TYPE_RECORD_DISABLE].image,
        //                         backgroundBufferYUV, backgroundWidth, backgroundHeight, VMF_64_ALIGN(backgroundWidth));
        //         MemBroker_CacheCopyBack(backgroundBufferYUV, backgroundBufferLength);
        //     }
        // }


        /** ISP rotate background buffer **/
        isp_rotate(ptIspRotateHandle,
                   backgroundBufferYUV, MemBroker_GetPhysAddr(backgroundBufferYUV), backgroundWidth, backgroundHeight,
                   vocBuffer[queueIndex].apbyVirtAddr[0], MemBroker_GetPhysAddr(vocBuffer[queueIndex].apbyVirtAddr[0]));

        /** Display to panel **/
        MemBroker_CacheCopyBack(vocBuffer[queueIndex].apbyVirtAddr[0], backgroundBufferLength);
        VMF_VDISP_ProcessOneFrame(pVdispHandle, &vocBuffer[queueIndex], &queueIndex);

        usleep(1000);
    }



    // free memory
    MemBroker_FreeMemory(backgroundBufferYUV);
    MemBroker_FreeMemory(camera1ResizeBuffer);
    MemBroker_FreeMemory(camera2ResizeBuffer);
    for (int queueNum = 0; queueNum < VMF_VIDEO_DISPLAY_MIN_QUEUE_SIZE; ++queueNum) {
        MemBroker_FreeMemory(vocBuffer[queueNum].apbyVirtAddr[0]);
    }
    MemBroker_FreeMemory(msiEMirrorConfig.dividingLine.buffer);
    MemBroker_FreeMemory(msiEMirrorConfig.vehicleRearLine.buffer);
    MemBroker_FreeMemory(msiEMirrorConfig.distanceLine10m.buffer);
    MemBroker_FreeMemory(msiEMirrorConfig.distanceLine15m.buffer);
    MemBroker_FreeMemory(msiEMirrorConfig.distanceLine20m.buffer);

    // release resize
    release_resize_handle(camera1ResizeHandle);
    release_resize_handle(camera2ResizeHandle);

    print_logs(LL_INFO, true, "VOC thread finish.\n");
    pthread_exit(NULL);
}


// MARK: - PIP 1
/*****************************************************************************/
/*                                   PIP 1                                   */
/*****************************************************************************/
/**
 * PIP 1 thread method
 * @return
 */
void *pip_1_thread_method() {
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "*********************************************\n");
    print_logs(LL_INFO, true, "**********       PIP 1 Thread      **********\n");
    print_logs(LL_INFO, true, "*********************************************\n");
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "PIP 1 thread starting...\n");

    // background
    pip1BackgroundBufferSize = vocInfo.pipInfo1.width * vocInfo.pipInfo1.height * 4;
    for (int i = 0; i <VMF_VIDEO_DISPLAY_MIN_QUEUE_SIZE; ++i) {
        pip1BackgroundBufferBGRA[i].apbyVirtAddr[0] = (void*) create_bgra8888(vocInfo.pipInfo1.width, vocInfo.pipInfo1.height,
                                                                              TRANSPARENT_COLOR_BGRA, 0);
        pip1BackgroundBufferBGRA[i].apbyPhysAddr[0] = MemBroker_GetPhysAddr(pip1BackgroundBufferBGRA[i].apbyVirtAddr[0]);
        MemBroker_CacheCopyBack(pip1BackgroundBufferBGRA[i].apbyVirtAddr[0], pip1BackgroundBufferSize);
    }


    while (running) {
        if (mode == E_MIRROR_MODE_SETTINGS) goto NEXT;

        /** Waiting setting show finish **/
        while (!settingShowFinish) {
            usleep(10);
            if (!running) break;
        }
        pip1ShowFinish = 0;

        /** Reset background to transparent **/
        memset(pip1BackgroundBufferBGRA[pip1QueueIndex].apbyVirtAddr[0], 0, pip1BackgroundBufferSize);
        MemBroker_CacheCopyBack(pip1BackgroundBufferBGRA[pip1QueueIndex].apbyVirtAddr[0], pip1BackgroundBufferSize);

        // draw warning icon
        // Lock only for the struct copy so PIP1 and PIP2 don't block each other during draw.
        pthread_mutex_lock(&warningEventMutex);
        WARNING_EVENT_INFO_T pip1LocalWarningEvent = warningEvent;
        pthread_mutex_unlock(&warningEventMutex);
        if (pip1LocalWarningEvent.warningEventType != WARNING_EVENT_TYPE_NONE && pip1LocalWarningEvent.warningEventIcon != NULL) {
            draw_icon_dma(ptPIP1DmaHandle, ptPIP1Dma2dDescBGRA,
                          pip1LocalWarningEvent.warningEventIcon->icon,
                          pip1BackgroundBufferBGRA[pip1QueueIndex].apbyVirtAddr[0], vocInfo.pipInfo1.width, vocInfo.pipInfo1.height,
                          0);
            MemBroker_CacheCopyBack(pip1BackgroundBufferBGRA[pip1QueueIndex].apbyVirtAddr[0], pip1BackgroundBufferSize);
        }

        if (mode == E_MIRROR_MODE_DEBUG) {
            // draw warning area
            draw_warning_area(pip1BackgroundBufferBGRA[pip1QueueIndex].apbyVirtAddr[0], vocInfo.pipInfo1.width, vocInfo.pipInfo1.height,
                              warningAreaConfig[0], -1);
            draw_warning_area(pip1BackgroundBufferBGRA[pip1QueueIndex].apbyVirtAddr[0], vocInfo.pipInfo1.width, vocInfo.pipInfo1.height,
                              warningAreaConfig[1], -1);
            MemBroker_CacheCopyBack(pip1BackgroundBufferBGRA[pip1QueueIndex].apbyVirtAddr[0], pip1BackgroundBufferSize);
        }

        /** Display to pip 1 **/
        VMF_VDISP_PIP_ProcessOneFrame(pVdispHandle, &pip1BackgroundBufferBGRA[pip1QueueIndex], &pip1QueueIndex);
        pip1ShowFinish = 1;

        NEXT:
        usleep(1000);
    }

    // release
    if (mode != E_MIRROR_MODE_SETTINGS) {
        for (int i = 0; i < VMF_VIDEO_DISPLAY_MIN_QUEUE_SIZE; ++i) {
            MemBroker_FreeMemory(pip1BackgroundBufferBGRA[i].apbyVirtAddr[0]);
        }
        stop_pip_1(pVdispHandle);
    }

    print_logs(LL_INFO, true, "PIP 1 thread finish.\n");
    pthread_exit(NULL);
}


// MARK: - PIP 2
/*****************************************************************************/
/*                                   PIP 2                                   */
/*****************************************************************************/
/**
 * PIP 2 thread method
 * @return
 */
void *pip_2_thread_method() {
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "*********************************************\n");
    print_logs(LL_INFO, true, "**********       PIP 2 Thread      **********\n");
    print_logs(LL_INFO, true, "*********************************************\n");
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "PIP 2 thread starting...\n");

    // background
    VMF_VIDEO_BUF_T backgroundBufferBGRA[VMF_VIDEO_DISPLAY_MIN_QUEUE_SIZE];
    int backgroundBufferSize = vocInfo.pipInfo2.width * vocInfo.pipInfo2.height * 4;
    for (int i = 0; i <VMF_VIDEO_DISPLAY_MIN_QUEUE_SIZE; ++i) {
        backgroundBufferBGRA[i].apbyVirtAddr[0] = (void*) create_bgra8888(vocInfo.pipInfo2.width, vocInfo.pipInfo2.height,
                                                                          TRANSPARENT_COLOR_BGRA, 0);
        backgroundBufferBGRA[i].apbyPhysAddr[0] = MemBroker_GetPhysAddr(backgroundBufferBGRA[i].apbyVirtAddr[0]);
        MemBroker_CacheCopyBack(backgroundBufferBGRA[i].apbyVirtAddr[0], backgroundBufferSize);
    }

    // wait next sleep time
    int sleepTimeUs = 1000;

    // the warning icon needs to flash, so the second frame should be transparent
    int needShowTransparent = 0;

    // track the warning level of the last drawn icon, used to detect CAUTION→DANGER escalation
    WARNING_AREA_LEVEL lastShownWarningAreaLevel = WARNING_AREA_LEVEL_NONE;

    // [OLD] Original while loop (commented out)
    // while (running) {
    //     // Clear background
    //     memset(backgroundBufferBGRA[pip2QueueIndex].apbyVirtAddr[0], 0, backgroundBufferSize);
    //     MemBroker_CacheCopyBack(backgroundBufferBGRA[pip2QueueIndex].apbyVirtAddr[0], backgroundBufferSize);
    //
    //     // shutdown animation
    //     if (mode == E_MIRROR_MODE_POWEROFF) {
    //         shutdownAnimationFrameIndex =
    //             (SHUTDOWN_ICON_TYPE_SHUTDOWN_ANIMATION_01 + shutdownAnimationFrameIndex == SHUTDOWN_ICON_TYPE_SHUTDOWN_ANIMATION_12) ? 0 : shutdownAnimationFrameIndex + 1;
    //         draw_icon_dma(ptPIP2DmaHandle, ptPIP2Dma2dDescBGRA,
    //                         get_shutdown_icon(shutdownIconConfig, SHUTDOWN_ICON_TYPE_SHUTDOWN_ANIMATION_01 + shutdownAnimationFrameIndex)->icon,
    //                         backgroundBufferBGRA[pip2QueueIndex].apbyVirtAddr[0], vocInfo.pipInfo2.width, vocInfo.pipInfo2.height,
    //                         0);
    //         sleepTimeUs = 100000;
    //
    //     } else {
    //         // warning icon
    //         if (warningEvent.warningEventType != WARNING_EVENT_TYPE_NONE && warningEvent.warningSideIcon != NULL) {
    //             if (!needShowTransparent) {
    //                 draw_icon_dma(ptPIP2DmaHandle, ptPIP2Dma2dDescBGRA,
    //                       warningEvent.warningSideIcon->icon,
    //                       backgroundBufferBGRA[pip2QueueIndex].apbyVirtAddr[0], vocInfo.pipInfo2.width, vocInfo.pipInfo2.height,
    //                       0);
    //                 sleepTimeUs = (warningEvent.warningAreaLevel == WARNING_AREA_LEVEL_CAUTION) ? 1000000 : 500000;
    //                 needShowTransparent = 1;
    //
    //             } else {
    //                 needShowTransparent = 0;
    //             }
    //
    //         } else {
    //             sleepTimeUs = 1000;
    //             needShowTransparent = 0;
    //         }
    //     }
    //
    //     MemBroker_CacheCopyBack(backgroundBufferBGRA[pip2QueueIndex].apbyVirtAddr[0], backgroundBufferSize);
    //     VMF_VDISP_PIP2_ProcessOneFrame(pVdispHandle, &backgroundBufferBGRA[pip2QueueIndex], &pip2QueueIndex);
    //     usleep(sleepTimeUs);
    // }

    // [NEW] while loop:
    // Priority: POWEROFF > DANGER (0.5s flash) > CAUTION (1s flash)
    // When CAUTION is on-screen and level escalates to DANGER, the show phase is
    // interrupted immediately (polling every 10ms) so DANGER appears without delay.
    // All reads of warningEvent are guarded by warningEventMutex to prevent data races.
    while (running) {
        // Clear background
        memset(backgroundBufferBGRA[pip2QueueIndex].apbyVirtAddr[0], 0, backgroundBufferSize);
        MemBroker_CacheCopyBack(backgroundBufferBGRA[pip2QueueIndex].apbyVirtAddr[0], backgroundBufferSize);

        if (mode == E_MIRROR_MODE_SETTINGS) {
            MemBroker_CacheCopyBack(backgroundBufferBGRA[pip2QueueIndex].apbyVirtAddr[0], backgroundBufferSize);
            VMF_VDISP_PIP2_ProcessOneFrame(pVdispHandle, &backgroundBufferBGRA[pip2QueueIndex], &pip2QueueIndex);
            usleep(1000);
            continue;
        }

        // POWEROFF is highest priority: show shutdown animation
        if (mode == E_MIRROR_MODE_POWEROFF) {
            shutdownAnimationFrameIndex =
                (SHUTDOWN_ICON_TYPE_SHUTDOWN_ANIMATION_01 + shutdownAnimationFrameIndex == SHUTDOWN_ICON_TYPE_SHUTDOWN_ANIMATION_12) ? 0 : shutdownAnimationFrameIndex + 1;
            draw_icon_dma(ptPIP2DmaHandle, ptPIP2Dma2dDescBGRA,
                            get_shutdown_icon(shutdownIconConfig, SHUTDOWN_ICON_TYPE_SHUTDOWN_ANIMATION_01 + shutdownAnimationFrameIndex)->icon,
                            backgroundBufferBGRA[pip2QueueIndex].apbyVirtAddr[0], vocInfo.pipInfo2.width, vocInfo.pipInfo2.height,
                            0);
            sleepTimeUs = 100000;

        } else {
            // Warning icon flash:
            //   CAUTION → 1Hz  (show 1s   / blank 1s)
            //   DANGER  → 2Hz  (show 0.5s / blank 0.5s)
            // Lock only for the struct copy so PIP1 and PIP2 don't block each other during draw.
            pthread_mutex_lock(&warningEventMutex);
            WARNING_EVENT_INFO_T pip2LocalWarningEvent = warningEvent;
            pthread_mutex_unlock(&warningEventMutex);

            if (pip2LocalWarningEvent.warningEventType != WARNING_EVENT_TYPE_NONE && pip2LocalWarningEvent.warningSideIcon != NULL) {

                // If CAUTION icon is currently on-screen and the level just escalated to DANGER,
                // immediately end the CAUTION show phase so DANGER is drawn on the next iteration.
                if (needShowTransparent &&
                    lastShownWarningAreaLevel == WARNING_AREA_LEVEL_CAUTION &&
                    pip2LocalWarningEvent.warningAreaLevel == WARNING_AREA_LEVEL_DANGER) {
                    needShowTransparent = 0;
                }

                if (!needShowTransparent) {
                    draw_icon_dma(ptPIP2DmaHandle, ptPIP2Dma2dDescBGRA,
                          pip2LocalWarningEvent.warningSideIcon->icon,
                          backgroundBufferBGRA[pip2QueueIndex].apbyVirtAddr[0], vocInfo.pipInfo2.width, vocInfo.pipInfo2.height,
                          0);
                    sleepTimeUs = (pip2LocalWarningEvent.warningAreaLevel == WARNING_AREA_LEVEL_CAUTION) ? 1000000 : 500000;
                    lastShownWarningAreaLevel = pip2LocalWarningEvent.warningAreaLevel;
                    needShowTransparent = 1;
                } else {
                    needShowTransparent = 0;
                }

            } else {
                sleepTimeUs = 1000;
                needShowTransparent = 0;
                lastShownWarningAreaLevel = WARNING_AREA_LEVEL_NONE;
            }
        }

        MemBroker_CacheCopyBack(backgroundBufferBGRA[pip2QueueIndex].apbyVirtAddr[0], backgroundBufferSize);
        VMF_VDISP_PIP2_ProcessOneFrame(pVdispHandle, &backgroundBufferBGRA[pip2QueueIndex], &pip2QueueIndex);

        // Polling sleep: wakes every 10ms during the CAUTION show phase to detect
        // DANGER escalation, ensuring a near-immediate (<= 10ms) CAUTION→DANGER transition.
        // Re-reads warningEvent.warningAreaLevel under mutex each slice for freshness.
        int remainUs = sleepTimeUs;
        const int kSliceUs = 10000;
        while (remainUs > 0 && running) {
            pthread_mutex_lock(&warningEventMutex);
            WARNING_AREA_LEVEL currentLevel = warningEvent.warningAreaLevel;
            pthread_mutex_unlock(&warningEventMutex);
            if (needShowTransparent && lastShownWarningAreaLevel == WARNING_AREA_LEVEL_CAUTION && currentLevel == WARNING_AREA_LEVEL_DANGER) {
                needShowTransparent = 0;
                break;
            }
            int slice = (remainUs < kSliceUs) ? remainUs : kSliceUs;
            usleep(slice);
            remainUs -= slice;
        }
    }

    // release
    for (int i = 0; i < VMF_VIDEO_DISPLAY_MIN_QUEUE_SIZE; ++i) {
        MemBroker_FreeMemory(backgroundBufferBGRA[i].apbyVirtAddr[0]);
    }
    stop_pip_2(pVdispHandle);

    print_logs(LL_INFO, true, "PIP 2 thread finish.\n");
    pthread_exit(NULL);
}


// MARK: - Encoder
/*****************************************************************************/
/*                                Encoder                                    */
/*****************************************************************************/
void msg_callback(MsgContext *ptMsgContext, void *pUserData) {
    print_logs(LL_DEBUG, true,
               "Message callback: ptMsgContext(pszHost=%s, pszCmd=%s) \n",
               ptMsgContext->pszHost, ptMsgContext->pszCmd);

    //! Encoder
    if (!strncasecmp(ptMsgContext->pszHost, "encoder", 7)) {
        int streamNum = atoi((ptMsgContext->pszHost + 7)) + 1;
        int sensorNum = 0;
        int encoderNum = 0;
        for (int sensorIndex = 0; sensorIndex < MAX_SENSOR_NUM; ++sensorIndex) {
            if (streamNum <= sensorInfo[sensorIndex].encoderNum) {
                sensorNum = sensorIndex;
                encoderNum = streamNum - 1;
                break;
            }
            streamNum -= sensorInfo[sensorIndex].encoderNum;
        }
        print_logs(LL_DEBUG, true, "Sensor number: %d, encoder number: %d\n", sensorNum, encoderNum);

        // start
        if (!strcasecmp(ptMsgContext->pszCmd, "start")) {
            if (++sensorInfo[sensorNum].videoEncoder[encoderNum].dwAliveCount == 1)
                VMF_VENC_Start(sensorInfo[sensorNum].videoEncoder[encoderNum].ptHandle);

        // force intra
        } else if (!strcasecmp(ptMsgContext->pszCmd, "forceIntra")) {
            VMF_VENC_SetIntra(sensorInfo[sensorNum].videoEncoder[encoderNum].ptHandle);

        // force CI
        } else if (!strcasecmp(ptMsgContext->pszCmd, "forceCI")) {
            VMF_VENC_ProduceStreamHdr(sensorInfo[sensorNum].videoEncoder[encoderNum].ptHandle);

        // stop
        } else if (!strcasecmp(ptMsgContext->pszCmd, "stop")) {
            if (sensorInfo[sensorNum].videoEncoder[encoderNum].dwAliveCount) {
                if (--sensorInfo[sensorNum].videoEncoder[encoderNum].dwAliveCount == 0)
                    VMF_VENC_Stop(sensorInfo[sensorNum].videoEncoder[encoderNum].ptHandle);
            }
        }
    }
}
/**
 * Encoder thread method
 */
void* encoder_thread_method() {
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "*********************************************\n");
    print_logs(LL_INFO, true, "**********     Encoder Thread      **********\n");
    print_logs(LL_INFO, true, "*********************************************\n");
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "Encoder thread starting...\n");

    MsgBroker_RegisterMsg(VENC_CMD_FIFO);
    MsgBroker_Run(VENC_CMD_FIFO, msg_callback, NULL, &encoderRunning);
    MsgBroker_UnRegisterMsg();

    print_logs(LL_INFO, true, "Encoder thread finish.\n");
    pthread_exit(NULL);
}


// MARK: - NNM Model
/*****************************************************************************/
/*                              NNM Model                                    */
/*****************************************************************************/
/**
 * Model inference thread method
 */
void* model_inference_thread_method() {
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "*********************************************\n");
    print_logs(LL_INFO, true, "**********      Model Inference    **********\n");
    print_logs(LL_INFO, true, "*********************************************\n");
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "Model inference thread starting...\n");

    // ssm reader
    ssm_buffer_t ssm_buf;
    SSM_HANDLE_T *inferenceSsmHandle = init_ssm_reader(modelConfig.inferenceSsmName);
    VMF_SSM_READER_SCHEME eImageBufMode = (VMF_SSM_READER_SCHEME) modelConfig.getImageBufMode;
    const unsigned int get_yuv_retry_cnt = 500;
    unsigned int wait_cnt = 0;
    memset(&ssm_buf, 0, sizeof(ssm_buffer_t));

    // wait for video source being ready.
    print_logs(LL_INFO, true, "Wait for video source [%s]...\n", modelConfig.inferenceSsmName);
    while (SSM_Reader_ReturnReceiveNewestBuff(inferenceSsmHandle, &ssm_buf, eImageBufMode) < 0) {
        if ((get_yuv_retry_cnt < wait_cnt++) || (!running)) {
            goto EXIT;
        }
    }
    print_logs(LL_INFO, true, "Wait for video source finish.\n");

    // ssm information
    VMF_VSRC_SSM_OUTPUT_INFO_T vsrcSsmOutputInfo;
    VMF_VSRC_SSM_GetInfo(ssm_buf.buffer, &vsrcSsmOutputInfo);
    print_logs(LL_INFO, true, "VSRC SSM information: \n");
    print_logs(LL_INFO, true, "  y stride: %d\n", vsrcSsmOutputInfo.dwYStride);
    print_logs(LL_INFO, true, "  y size: %d\n", vsrcSsmOutputInfo.dwYSize);
    print_logs(LL_INFO, true, "  uv size: %d\n", vsrcSsmOutputInfo.dwUVSize);
    print_logs(LL_INFO, true, "  offset: [%d, %d, %d]\n", vsrcSsmOutputInfo.dwOffset[0], vsrcSsmOutputInfo.dwOffset[1], vsrcSsmOutputInfo.dwOffset[2]);
    print_logs(LL_INFO, true, "  width: %d\n", vsrcSsmOutputInfo.dwWidth);
    print_logs(LL_INFO, true, "  height: %d\n", vsrcSsmOutputInfo.dwHeight);
    print_logs(LL_INFO, true, "  type: %d\n", vsrcSsmOutputInfo.dwType);

    // get model type
    MODEL_TYPE modelType = getModelType(modelConfig.nnmModelInfo.modelId);
    if (modelType == MODEL_NONE)
        goto EXIT;

    msi_model_result_t result;
    msi_model_result_t previousResult = {0};
    while (running) {
        if (mode != E_MIRROR_MODE_NORMAL && mode != E_MIRROR_MODE_DEBUG) goto NEXT;

        // inference
        int ret = inference(modelType,
                            ptModelDmaHandle, ptModelDma2dDescYUV,
                            inferenceSsmHandle, eImageBufMode, &ssm_buf,
                            ssm_buf.buffer, vsrcSsmOutputInfo.dwWidth, vsrcSsmOutputInfo.dwHeight,
                            vsrcSsmOutputInfo.dwYStride, vsrcSsmOutputInfo.dwOffset,
                            modelConfig.nnmModelInfo.modelId, modelConfig.nnmModelInfo.confidenceThreshold, modelConfig.nnmModelInfo.nnmThreshold,
                            &result,
                            sensorInfo[modelConfig.inferenceSensorNum].width, sensorInfo[modelConfig.inferenceSensorNum].height,
                            0);

        // check inference result
        if (ret != 0) {
            print_logs(LL_ERROR, true, "Inference failed (%d).\n", ret);
            goto NEXT;;

        } else if (1) {
            print_logs(LL_DEBUG, true, "Inference result [%d]\n", result.box_count);
        }

        // result convert to e mirror data type
        modelResult.classCount = result.class_count;
        modelResult.boxCount = result.box_count;
        for (unsigned int boxIndex = 0; boxIndex < result.box_count; ++boxIndex) {
            Box box = {{result.boxes[boxIndex].x1, result.boxes[boxIndex].y1},
                       {result.boxes[boxIndex].x2, result.boxes[boxIndex].y2}};
            modelResult.boxes[boxIndex].box = box_convert(box,
                                                          sensorInfo[1].width, sensorInfo[1].height,
                                                          msiEMirrorConfig.sensorShowInfo[1].resizeWidth, msiEMirrorConfig.sensorShowInfo[1].resizeHeight,
                                                          msiEMirrorConfig.sensorShowInfo[1].showVocStartX - msiEMirrorConfig.sensorShowInfo[1].cropStartX,
                                                          msiEMirrorConfig.sensorShowInfo[1].showVocStartY - msiEMirrorConfig.sensorShowInfo[1].cropStartY);
            modelResult.boxes[boxIndex].classNumber = result.boxes[boxIndex].class_num;
            modelResult.boxes[boxIndex].source = result.boxes[boxIndex].score;
        }

        // get warning event
        pthread_mutex_lock(&warningEventMutex);
        warningEvent = get_warning_event(&modelResult,
                                         warningAreaConfig,
                                         warningIconConfig,
                                         msiEMirrorConfig.eMirrorSide);
        pthread_mutex_unlock(&warningEventMutex);
        print_logs(LL_DEBUG, true, "Warning event: %s\n", warning_event_to_string(warningEvent));


//        // clean previous result boxes
//        if (previousResult.box_count > 0) {
//            for (uint32_t boxIndex = 0; boxIndex < previousResult.box_count; ++boxIndex) {
//                draw_isp_privacy_mask_box(sensorInfo[modelConfig.inferenceSensorNum].g_ptVsrcHandle, 0,
//                                          sensorInfo[modelConfig.inferenceSensorNum].width, sensorInfo[modelConfig.inferenceSensorNum].height,
//                                          previousResult.boxes[boxIndex].x1, previousResult.boxes[boxIndex].y1,
//                                          previousResult.boxes[boxIndex].x2 - previousResult.boxes[boxIndex].x1,
//                                          previousResult.boxes[boxIndex].y2 - previousResult.boxes[boxIndex].y1);
//            }
//        }
//
//        // draw result boxes
//        for (uint32_t boxIndex = 0; boxIndex < result.box_count; ++boxIndex) {
//            draw_isp_privacy_mask_box(sensorInfo[modelConfig.inferenceSensorNum].g_ptVsrcHandle, 1,
//                                      sensorInfo[modelConfig.inferenceSensorNum].width, sensorInfo[modelConfig.inferenceSensorNum].height,
//                                      result.boxes[boxIndex].x1, result.boxes[boxIndex].y1,
//                                      result.boxes[boxIndex].x2 - result.boxes[boxIndex].x1,
//                                      result.boxes[boxIndex].y2 - result.boxes[boxIndex].y1);
//        }

        // copy result to previous result
        memcpy(&previousResult, &result, sizeof(msi_model_result_t));

        NEXT:
        usleep(100000);
    }
    release_isp_privacy_mask_buffer();

    EXIT:
    print_logs(LL_INFO, true, "Model inference thread exit.\n");
    pthread_exit(NULL);
}


// MARK: - Speaker
/*****************************************************************************/
/*                                 Speaker                                   */
/*****************************************************************************/
/**
 * Settings method
 * @return
 */
void *speaker_thread_method() {
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "*********************************************\n");
    print_logs(LL_INFO, true, "**********      Speaker Thread     **********\n");
    print_logs(LL_INFO, true, "*********************************************\n");
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "Speaker thread starting...\n");

    while (running) {
        int sleepTime = 1000;
        int playWarning = 0;
        if (mode != E_MIRROR_MODE_NORMAL && mode != E_MIRROR_MODE_DEBUG) goto NEXT;;

        switch (warningEvent.warningAreaLevel) {
            case WARNING_AREA_LEVEL_CAUTION:
                playWarning = 1;
                sleepTime = 1000000;
                break;

            case WARNING_AREA_LEVEL_DANGER:
                playWarning = 1;
                sleepTime = 500000;
                break;

            case WARNING_AREA_LEVEL_NONE:
            default:
                playWarning = 0;
                break;
        }

        if (playWarning == 1) play_wav(msiEMirrorConfig.warningSoundPath);
        NEXT:
        usleep(sleepTime);
    }

    print_logs(LL_INFO, true, "Speaker thread exit.\n");
    pthread_exit(NULL);
}


// MARK: - Settings
/*****************************************************************************/
/*                                 Settings                                  */
/*****************************************************************************/
/**
 * Settings method
 * @return
 */
void *settings_thread_method() {
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "*********************************************\n");
    print_logs(LL_INFO, true, "**********     Settings Thread     **********\n");
    print_logs(LL_INFO, true, "*********************************************\n");
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "Settings thread starting...\n");

    ICON_CONFIG_INFO_T* controlBarIcon = NULL;
    while (running) {
        if (mode != E_MIRROR_MODE_SETTINGS) goto NEXT;

        /** Waiting pip 1 show finish **/
        while (!pip1ShowFinish) {
            usleep(10);
            if (!running) break;
        }
        settingShowFinish = 0;

        /** Reset background to transparent **/
        memset(pip1BackgroundBufferBGRA[pip1QueueIndex].apbyVirtAddr[0], 0, pip1BackgroundBufferSize);
        MemBroker_CacheCopyBack(pip1BackgroundBufferBGRA[pip1QueueIndex].apbyVirtAddr[0], pip1BackgroundBufferSize);

        /** Set setting **/
        if (!buttonInfo.isUsed && is_use_button_type(buttonInfo) && buttonInfo.value == BUTTON_EVENT_VALUE_TYPE_SHORT_PRESS_RELEASE) {
            if (currentSetting == NULL) {
                currentSetting = &settingsConfig[0];

            } else {
                previousSetting = currentSetting;
                currentSetting = set_settings(settingsConfig,
                                              currentSetting,
                                              buttonInfo);
            }

//            print_logs_and_name(LL_ERROR, __FILE__, __FUNCTION__, "Current setting type: %s\n", settings_type_to_string(currentSetting->type));

            if (currentSetting != NULL) {
                switch (currentSetting->type) {
                    case SETTINGS_TYPE_VIEW_ADJUST_TELE_VIEW_SET:
                        set_tele_view(&msiEMirrorConfig, buttonInfo, 0);
                        break;

                    case SETTINGS_TYPE_VIEW_ADJUST_WIDE_VIEW_SET:
                        set_wide_view(&msiEMirrorConfig, buttonInfo, 0);
                        break;

                    case SETTINGS_TYPE_REAR_DISTANCE_GUIDE_END_OF_TRAILER_SET:
                        set_rear_distance_guide(&msiEMirrorConfig, buttonInfo, 0);
                        break;

                    case SETTINGS_TYPE_REAR_DISTANCE_GUIDE_10_METER_LINE_SET:
                        set_10_meter_line(&msiEMirrorConfig, buttonInfo, 0);
                        break;

                    case SETTINGS_TYPE_REAR_DISTANCE_GUIDE_15_METER_LINE_SET:
                        set_15_meter_line(&msiEMirrorConfig, buttonInfo, 0);
                        break;

                    case SETTINGS_TYPE_REAR_DISTANCE_GUIDE_20_METER_LINE_SET:
                        set_20_meter_line(&msiEMirrorConfig, buttonInfo, 0);
                        break;

                    case SETTINGS_TYPE_ALERT_AREA_CAUTION_ZONE_SET_POINT_1:
                        set_alert_area_caution_zone(&msiEMirrorConfig, &vocInfo, warningAreaConfig, currentSetting->type, 0, buttonInfo, 0);
                        break;

                    case SETTINGS_TYPE_ALERT_AREA_CAUTION_ZONE_SET_POINT_2:
                        set_alert_area_caution_zone(&msiEMirrorConfig, &vocInfo, warningAreaConfig, currentSetting->type, 1, buttonInfo, 0);
                        break;

                    case SETTINGS_TYPE_ALERT_AREA_CAUTION_ZONE_SET_POINT_3:
                        set_alert_area_caution_zone(&msiEMirrorConfig, &vocInfo, warningAreaConfig, currentSetting->type, 2, buttonInfo, 0);
                        break;

                    case SETTINGS_TYPE_ALERT_AREA_DANGER_ZONE_SET_POINT_1:
                        set_alert_area_danger_zone(&msiEMirrorConfig, &vocInfo, warningAreaConfig, currentSetting->type, 0, buttonInfo, 0);
                        break;

                    case SETTINGS_TYPE_ALERT_AREA_DANGER_ZONE_SET_POINT_2:
                        set_alert_area_danger_zone(&msiEMirrorConfig, &vocInfo, warningAreaConfig, currentSetting->type, 1, buttonInfo, 0);
                        break;

                    case SETTINGS_TYPE_ALERT_AREA_DANGER_ZONE_SET_POINT_3:
                        set_alert_area_danger_zone(&msiEMirrorConfig, &vocInfo, warningAreaConfig, currentSetting->type, 2, buttonInfo, 0);
                        break;

                    case SETTINGS_TYPE_VOLUME_SET_SEEKBAR_0:
                    case SETTINGS_TYPE_VOLUME_SET_SEEKBAR_25:
                    case SETTINGS_TYPE_VOLUME_SET_SEEKBAR_50:
                    case SETTINGS_TYPE_VOLUME_SET_SEEKBAR_75:
                    case SETTINGS_TYPE_VOLUME_SET_SEEKBAR_100:
                        if (previousSetting->type == SETTINGS_TYPE_VOLUME_SET_SEEKBAR_0 ||
                            previousSetting->type == SETTINGS_TYPE_VOLUME_SET_SEEKBAR_25 ||
                            previousSetting->type == SETTINGS_TYPE_VOLUME_SET_SEEKBAR_50 ||
                            previousSetting->type == SETTINGS_TYPE_VOLUME_SET_SEEKBAR_75 ||
                            previousSetting->type == SETTINGS_TYPE_VOLUME_SET_SEEKBAR_100) {
                            currentSetting = set_speaker_volume_by_button(&msiEMirrorConfig, settingsConfig, currentSetting, buttonInfo);
                        }
                        break;

                    case SETTINGS_TYPE_BRIGHTNESS_AUTO_DIMMING_ENABLE:
                    case SETTINGS_TYPE_BRIGHTNESS_AUTO_DIMMING_DISABLE:
                        if (previousSetting->type == SETTINGS_TYPE_BRIGHTNESS_AUTO_DIMMING_ENABLE ||
                            previousSetting->type == SETTINGS_TYPE_BRIGHTNESS_AUTO_DIMMING_DISABLE) {
                            currentSetting = set_auto_dimming_by_button(&msiEMirrorConfig, settingsConfig, currentSetting, buttonInfo);
                        }
                        break;

                    case SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_SET_1:
                    case SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_SET_25:
                    case SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_SET_50:
                    case SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_SET_75:
                    case SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_SET_100:
                        if (previousSetting->type == SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_SET_1 ||
                            previousSetting->type == SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_SET_25 ||
                            previousSetting->type == SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_SET_50 ||
                            previousSetting->type == SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_SET_75 ||
                            previousSetting->type == SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_SET_100) {
                            currentSetting = set_screen_brightness_by_button(&msiEMirrorConfig, settingsConfig, currentSetting, buttonInfo);
                        }
                        break;

                    case SETTINGS_TYPE_SYSTEM_SIDE_SET_LEFT_OK:
                        if (previousSetting->type == SETTINGS_TYPE_SYSTEM_SIDE_SET_LEFT_OK) {
                            currentSetting = set_side_by_button(&msiEMirrorConfig, settingsConfig, currentSetting, buttonInfo, 0, msiEMirrorConfigPath, warningAreaConfig, warningAreaConfigPath);
                        }
                        break;
                    case SETTINGS_TYPE_SYSTEM_SIDE_SET_RIGHT_OK:
                        if (previousSetting->type == SETTINGS_TYPE_SYSTEM_SIDE_SET_RIGHT_OK) {
                            currentSetting = set_side_by_button(&msiEMirrorConfig, settingsConfig, currentSetting, buttonInfo, 1, msiEMirrorConfigPath, warningAreaConfig, warningAreaConfigPath);
                        }
                        break;

                    case SETTINGS_TYPE_SYSTEM_RESET_SET_RESET:
                        if (previousSetting->type == SETTINGS_TYPE_SYSTEM_RESET_SET_RESET) {
                            currentSetting = reset(&msiEMirrorConfig, msiEMirrorConfigPath, warningAreaConfig, warningAreaConfigPath, settingsConfig, currentSetting, buttonInfo);
                        }
                        break;

                    default:
                        break;
                }
            }
        }
        buttonInfo.isUsed = 1;

        /** Draw warning area **/
        if (currentSetting != NULL) {
            int cautionSetPoint = -1;
            int dangerSetPoint = -1;
            switch (currentSetting->type) {
                case SETTINGS_TYPE_ALERT_AREA_CAUTION_ZONE_SET_POINT_1:
                    cautionSetPoint = 0;
                    break;

                case SETTINGS_TYPE_ALERT_AREA_CAUTION_ZONE_SET_POINT_2:
                    cautionSetPoint = 1;
                    break;

                case SETTINGS_TYPE_ALERT_AREA_CAUTION_ZONE_SET_POINT_3:
                    cautionSetPoint = 2;
                    break;

                case SETTINGS_TYPE_ALERT_AREA_DANGER_ZONE_SET_POINT_1:
                    dangerSetPoint = 0;
                    break;

                case SETTINGS_TYPE_ALERT_AREA_DANGER_ZONE_SET_POINT_2:
                    dangerSetPoint = 1;
                    break;

                case SETTINGS_TYPE_ALERT_AREA_DANGER_ZONE_SET_POINT_3:
                    dangerSetPoint = 2;
                    break;

                default:
                    break;
            }

            if (cautionSetPoint != -1 || dangerSetPoint != -1) {
                draw_warning_area(pip1BackgroundBufferBGRA[pip1QueueIndex].apbyVirtAddr[0],
                                  vocInfo.pipInfo1.width,
                                  vocInfo.pipInfo1.height,
                                  warningAreaConfig[0],
                                  cautionSetPoint);
                draw_warning_area(pip1BackgroundBufferBGRA[pip1QueueIndex].apbyVirtAddr[0],
                                  vocInfo.pipInfo1.width,
                                  vocInfo.pipInfo1.height,
                                  warningAreaConfig[1],
                                  dangerSetPoint);
            }
        }
        MemBroker_CacheFlush(pip1BackgroundBufferBGRA[pip1QueueIndex].apbyVirtAddr[0], pip1BackgroundBufferSize);

        /** Draw setting menu and control bar **/
        if (currentSetting != NULL) {
            // setting menu
            draw_icon(currentSetting->icon,
                      pip1BackgroundBufferBGRA[pip1QueueIndex].apbyVirtAddr[0], vocInfo.pipInfo1.width, vocInfo.pipInfo1.height,
                      0);

            // control bar
            controlBarIcon = get_settings_control_bar_icon(settingsControlBar,
                                                           currentSetting->controlBarType,
                                                           buttonInfo);
            if (controlBarIcon != NULL) {
                draw_icon(*controlBarIcon,
                          pip1BackgroundBufferBGRA[pip1QueueIndex].apbyVirtAddr[0], vocInfo.pipInfo1.width, vocInfo.pipInfo1.height,
                          0);
            }

            // version
            if (currentSetting->type == SETTINGS_TYPE_SYSTEM_SIDE || currentSetting->type == SETTINGS_TYPE_SYSTEM_RESET) {
                draw_number_text_to_bgra8888_image(numberTextImageConfig,
                                                   (char*) pip1BackgroundBufferBGRA[pip1QueueIndex].apbyVirtAddr[0],
                                                   vocInfo.pipInfo1.width,
                                                   vocInfo.pipInfo1.height,
                                                   VERSION,
                                                   160,
                                                   1062);
            }

        } else {
            // if current settings is NULL, set mode to "NORMAL"
            setMode(E_MIRROR_MODE_NORMAL);
        }
        MemBroker_CacheFlush(pip1BackgroundBufferBGRA[pip1QueueIndex].apbyVirtAddr[0], pip1BackgroundBufferSize);


        /** Display to pip 1 **/
        VMF_VDISP_PIP_ProcessOneFrame(pVdispHandle, &pip1BackgroundBufferBGRA[pip1QueueIndex], &pip1QueueIndex);
        settingShowFinish = 1;

        NEXT:
        usleep(10000);
    }

    // release
    if (mode == E_MIRROR_MODE_SETTINGS) {
        for (int i = 0; i < VMF_VIDEO_DISPLAY_MIN_QUEUE_SIZE; ++i) {
            MemBroker_FreeMemory(pip1BackgroundBufferBGRA[i].apbyVirtAddr[0]);
        }
        stop_pip_1(pVdispHandle);
    }

    print_logs(LL_INFO, true, "Settings thread exit.\n");
    pthread_exit(NULL);
}


// MARK: - Button Event
/*****************************************************************************/
/*                              Button Event                                 */
/*****************************************************************************/
/**
 * Button event method
 * @return
 */
void *button_event_thread_method() {
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "*********************************************\n");
    print_logs(LL_INFO, true, "**********   Button Event Thread   **********\n");
    print_logs(LL_INFO, true, "*********************************************\n");
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "Button event thread starting...\n");

    int ret = init_button_utils();
    if (ret != 0) goto EXIT;

    while (running) {
        BUTTON_INFO_T tempButtonInfo = get_button_event();
        print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__,
                            "Get button event type: %s, value: %s, is used: %d\n",
                            button_type_to_string(tempButtonInfo.type),
                            button_event_value_type_to_string(tempButtonInfo.value),
                            tempButtonInfo.isUsed);
        if (is_use_button_type(tempButtonInfo) == 0 && buttonInfo.isUsed == 0) goto NEXT;

        if (mode == E_MIRROR_MODE_NORMAL) {
            if (tempButtonInfo.type == BUTTON_TYPE_BUTTON_5) {
                if (tempButtonInfo.value == BUTTON_EVENT_VALUE_TYPE_SHORT_PRESS_RELEASE) {
                    print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set mode to settings...\n");
                    setMode(E_MIRROR_MODE_SETTINGS);

                } else if (tempButtonInfo.value == BUTTON_EVENT_VALUE_TYPE_LONG_PRESS_RELEASE) {
                    print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set mode to debug...\n");
                    setMode(E_MIRROR_MODE_DEBUG);
                    goto NEXT;
                }
            }

        }

        if (mode == E_MIRROR_MODE_SETTINGS) {
            if (buttonInfo.type == tempButtonInfo.type) {
                buttonInfo = tempButtonInfo;
            } else if (buttonInfo.value != BUTTON_EVENT_VALUE_TYPE_PRESS) {
                buttonInfo = tempButtonInfo;
            }
        }

        if (mode == E_MIRROR_MODE_DEBUG) {
            if (tempButtonInfo.value == BUTTON_EVENT_VALUE_TYPE_SHORT_PRESS_RELEASE || tempButtonInfo.value == BUTTON_EVENT_VALUE_TYPE_LONG_PRESS_RELEASE)
                setMode(E_MIRROR_MODE_NORMAL);
        }

//        if (mode == NORMAL && tempButtonInfo.type == BUTTON_TYPE_BUTTON_5 && tempButtonInfo.value == BUTTON_EVENT_VALUE_TYPE_SHORT_PRESS_RELEASE) {
//            print_logs(LL_DEBUG, true, "Set mode to settings...\n");
//            mode = SETTINGS;
//        }
//
//        if (mode == SETTINGS) {
//            if (buttonInfo.type == tempButtonInfo.type) {
//                buttonInfo = tempButtonInfo;
//            } else if (buttonInfo.value != BUTTON_EVENT_VALUE_TYPE_PRESS) {
//                buttonInfo = tempButtonInfo;
//            }
//        }

        NEXT:
        usleep(100000);
    }

    EXIT:
    release_button_utils();
    print_logs(LL_INFO, true, "Button event thread exit.\n");
    pthread_exit(NULL);
}


// MARK: - Screen Auto Dimming
/*****************************************************************************/
/*                           Screen Auto Dimming                             */
/*****************************************************************************/
/**
 * Screen auto dimming thread method
 * @return
 */
void *screen_auto_dimming_thread_method() {
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "*****************************************************\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "**********    Screen Auto Dimming Thread   **********\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "*****************************************************\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "Screen auto dimming thread starting...\n");

    while (running) {
        if (!msiEMirrorConfig.screenAutoDimming) goto NEXT;

        const unsigned int lightSensorValue = (unsigned int) get_light_value(LIGHT_SENSOR_PATH);
        print_msi_logs(LL_DEBUG, __FILE__, __LINE__, "Light sensor value: %d\n", lightSensorValue);

        // set screen brightness
        if (lightSensorValue <= screenAutoDimmingConfig.levelConfig[0].lightSensorValue) {
            set_led_brightness((int) screenAutoDimmingConfig.levelConfig[0].screenBacklightValue);

        } else if (lightSensorValue <= screenAutoDimmingConfig.levelConfig[1].lightSensorValue) {
            set_led_brightness((int) screenAutoDimmingConfig.levelConfig[1].screenBacklightValue);

        } else if (lightSensorValue <= screenAutoDimmingConfig.levelConfig[2].lightSensorValue) {
            set_led_brightness((int) screenAutoDimmingConfig.levelConfig[2].screenBacklightValue);

        } else {
            set_led_brightness((int) screenAutoDimmingConfig.levelConfig[3].screenBacklightValue);
        }

        NEXT:
        usleep(1000000);
    }

    print_msi_logs(LL_INFO, __FILE__, __LINE__, "Screen auto dimming thread exit.\n");
    pthread_exit(NULL);
}


// MARK: - MSI Record Client Socket
/*****************************************************************************/
/*                             MSI Record Client                             */
/*****************************************************************************/
/**
 * Launch msi_record for each enabled camera.
 * Logs a warning for any camera that is not enabled.
 */
static void start_msi_record() {
    for (int i = 0; i < 2; i++) {
        if (msiEMirrorConfig.recordCamera[i].enable)
            msi_record_launch("./kp_firmware/msi_record/msi_record",
                              msiEMirrorConfig.recordCamera[i].configPath,
                              "./kp_firmware/msi_record/config/msi_log_config.ini",
                              msiEMirrorConfig.recordCamera[i].uid,
                              0,
                              NULL);
        else
            print_logs_and_name(LL_WARNING, __FILE__, __FUNCTION__, "Camera %d (%s) recording is not enabled.\n",
                                i + 1, msiEMirrorConfig.recordCamera[i].uid);
    }
}

/**
 * Close the msi_record socket connection and reset socketId to -1.
 * Safe to call even when already disconnected.
 */
static void close_msi_record_socket(MSI_RECORD_CLIENT_CTX_T *ctx) {
    msi_socket_connection_close(ctx->socketId);
    ctx->socketId = -1;
}

/**
 * Connect to the msi_record Unix Domain Socket server.
 * Socket path is resolved from uid: with uid → {dir}/{uid}/{name}.sock; without → {dir}/{name}.sock.
 *
 * @param uid  Target msi_record instance UID, or NULL for the default socket path.
 * @return     Socket file descriptor on success, -1 on failure.
 */
static int connect_to_msi_record_socket(const char *uid) {
    char socketPath[300];
    if (uid && uid[0])
        snprintf(socketPath, sizeof(socketPath), "%s/%s/%s.sock", MSI_RECORD_SOCKET_DIR, uid, MSI_RECORD_SOCKET_NAME);
    else
        snprintf(socketPath, sizeof(socketPath), "%s/%s.sock", MSI_RECORD_SOCKET_DIR, MSI_RECORD_SOCKET_NAME);
    return msi_socket_client_connect(socketPath);
}

/**
 * Send a command to the msi_record socket server and wait for the matching response.
 * Retries recv until a response with a matching requestId is received.
 * Closes the socket and resets socketId to -1 on any send/recv error.
 *
 * @param ctx     Client context (uid / socketId / requestId).
 * @param cmd     Command to send (get_status / pause / resume / shutdown).
 * @param outRes  If non-NULL, the matched response is copied here.
 * @return        res.result (0 = success, -1 = failure) or -1 if not connected / I/O error.
 */
int send_cmd_to_msi_record_socket(MSI_RECORD_CLIENT_CTX_T *ctx, MSI_RECORD_SOCKET_CMD_E cmd, MSI_RECORD_SOCKET_RES_T *outRes) {
    int ret = -1;
    if (ctx->socketId < 0) goto RETURN;

    MSI_RECORD_SOCKET_REQ_T req = { .requestId = ++ctx->requestId, .cmd = cmd };
    if (msi_socket_send(ctx->socketId, &req, sizeof(req)) < 0) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "[msi_record_client_socket][%s] Failed to send command to msi_record socket server\n", ctx->uid);
        close_msi_record_socket(ctx);
        goto RETURN;
    }

    MSI_RECORD_SOCKET_RES_T res = {0};
    while (1) {
        if (msi_socket_recv(ctx->socketId, &res, sizeof(res)) < 0) {
            print_msi_logs(LL_ERROR, __FILE__, __LINE__, "[msi_record_client_socket][%s] Failed to receive response from msi_record socket server\n", ctx->uid);
            close_msi_record_socket(ctx);
            goto RETURN;
        }
        if (res.requestId == req.requestId) break;
        print_msi_logs(LL_WARNING, __FILE__, __LINE__, "[msi_record_client_socket][%s] Request ID mismatch: expected=%u, received=%u, waiting for correct response...\n",
                       ctx->uid, req.requestId, res.requestId);
    }
    if (outRes) *outRes = res;
    ret = 0;

    RETURN:
    return ret;
}

/**
 * Send a SHUTDOWN command to msi_record and wait for completion.
 *
 * Flow:
 *   1. Send CMD_SHUTDOWN and wait for the matching command response (confirms receipt).
 *   2. Loop on recv waiting for the SHUTDOWN_FINISH broadcast (requestId=0,
 *      status=SHUTDOWN_FINISH). Intermediate broadcasts (e.g. PAUSE from shutdown
 *      step 1) are logged and skipped. A closed connection also counts as complete.
 *
 * @param ctx  Client context.
 * @return     0 on success (shutdown confirmed), -1 if the command could not be sent.
 */
static int send_shutdown_to_msi_record(MSI_RECORD_CLIENT_CTX_T *ctx) {
    int ret = -1;
    memset(&ctx->lastRes, 0, sizeof(ctx->lastRes));
    if (send_cmd_to_msi_record_socket(ctx, MSI_RECORD_SOCKET_CMD_SHUTDOWN, &ctx->lastRes) < 0) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "[msi_record_client_socket][%s] Failed to send shutdown command\n", ctx->uid);
        goto RETURN;
    }
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[msi_record_client_socket][%s] Shutdown command sent successfully, server responded with status=%s (%d)\n",
                   ctx->uid, msi_record_status_to_str(ctx->lastRes.status), ctx->lastRes.status);

    force_print_msi_logs(LL_INFO, __FILE__, __LINE__, "[msi_record_client_socket][%s] Waiting for SHUTDOWN_FINISH broadcast...\n", ctx->uid);
    const struct timeval recvTimeout = { .tv_sec = 2, .tv_usec = 0 };
    setsockopt(ctx->socketId, SOL_SOCKET, SO_RCVTIMEO, &recvTimeout, sizeof(recvTimeout));
    while (1) {
        memset(&ctx->lastRes, 0, sizeof(ctx->lastRes));
        if (msi_socket_recv(ctx->socketId, &ctx->lastRes, sizeof(ctx->lastRes)) < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                force_print_msi_logs(LL_WARNING, __FILE__, __LINE__, "[msi_record_client_socket][%s] Timed out waiting for SHUTDOWN_FINISH broadcast\n", ctx->uid);
            } else {
                force_print_msi_logs(LL_INFO, __FILE__, __LINE__, "[msi_record_client_socket][%s] Connection closed by server — shutdown complete\n", ctx->uid);
            }
            break;
        }
        force_print_msi_logs(LL_INFO, __FILE__, __LINE__, "[msi_record_client_socket][%s] Received broadcast: requestId=%u, status=%s (%d)\n",
                       ctx->uid, ctx->lastRes.requestId, msi_record_status_to_str(ctx->lastRes.status), ctx->lastRes.status);

        if (ctx->lastRes.requestId == 0 && ctx->lastRes.status == MSI_RECORD_STATUS_SHUTDOWN_FINISH) break;
    }
    force_print_msi_logs(LL_INFO, __FILE__, __LINE__, "[msi_record_client_socket][%s] Shutdown complete.\n", ctx->uid);
    ret = 0;

    RETURN:
    return ret;
}

/**
 * Send a SHUTDOWN command to all msi_record instances and wait for each to complete.
 * Iterates over msiRecordClients; skips any client that is not connected.
 */
static void shutdown_msi_record(void) {
    for (int i = 0; i < 2; i++) {
        if (!msiEMirrorConfig.recordCamera[i].enable) continue;

        MSI_RECORD_CLIENT_CTX_T *ctx = &msiRecordClients[i];
        if (ctx->socketId < 0) {
            print_msi_logs(LL_WARNING, __FILE__, __LINE__, "[msi_record_client_socket][%s] Not connected, skipping shutdown\n", ctx->uid);
            continue;
        }
        send_shutdown_to_msi_record(ctx);
        close_msi_record_socket(ctx);
    }
}

/**
 * Background thread that polls all msiRecordClients every second.
 * Each client connects independently; a failure on one does not affect the other.
 */
void *msi_record_client_socket_thread_method() {
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "*****************************************************\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "**********     MSI Record Client Thread    **********\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "*****************************************************\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[msi_record_client_socket] Thread starting...\n");

    /* Init uid from config */
    for (int i = 0; i < 2; i++) {
        msiRecordClients[i].uid = msiEMirrorConfig.recordCamera[i].uid;
    }

    /* If no camera is enabled, skip the polling loop */
    if (!msiEMirrorConfig.recordCamera[0].enable && !msiEMirrorConfig.recordCamera[1].enable) {
        print_msi_logs(LL_WARNING, __FILE__, __LINE__, "[msi_record_client_socket] All record cameras disabled, thread exiting.\n");
        pthread_exit(NULL);
    }

    while (running) {
        for (int i = 0; i < 2; i++) {
            if (mode == E_MIRROR_MODE_SHUTDOWN || !msiEMirrorConfig.recordCamera[i].enable) continue;

            MSI_RECORD_CLIENT_CTX_T *ctx = &msiRecordClients[i];
            if (ctx->socketId < 0) {
                ctx->socketId = connect_to_msi_record_socket(ctx->uid);
                if (ctx->socketId < 0) {
                    print_msi_logs(LL_WARNING, __FILE__, __LINE__, "[msi_record_client_socket][%s] could not connect, retrying in 1s...\n", ctx->uid);
                    continue;
                }
                print_msi_logs(LL_SUCCESS, __FILE__, __LINE__, "[msi_record_client_socket][%s] Connected to msi_record socket server (socket id=%d) succeeded.\n", ctx->uid, ctx->socketId);
            }

            memset(&ctx->lastRes, 0, sizeof(ctx->lastRes));
            if (send_cmd_to_msi_record_socket(ctx, MSI_RECORD_SOCKET_CMD_GET_STATUS, &ctx->lastRes) < 0) {
                print_msi_logs(LL_WARNING, __FILE__, __LINE__, "[msi_record_client_socket][%s] disconnected, will retry...\n", ctx->uid);
                continue;
            }
            print_msi_logs(LL_INFO, __FILE__, __LINE__, "[msi_record_client_socket][%s] status=%s (%d), info=[%ux%u %ufps recorded=%ums (%um%us)]\n",
                           ctx->uid,
                           msi_record_status_to_str(ctx->lastRes.status), ctx->lastRes.status,
                           ctx->lastRes.info.width, ctx->lastRes.info.height, ctx->lastRes.info.fps,
                           ctx->lastRes.info.recordedMs,
                           ctx->lastRes.info.recordedMs / 60000,
                           (ctx->lastRes.info.recordedMs % 60000) / 1000);
        }
        sleep(1);
    }

    for (int i = 0; i < 2; i++) close_msi_record_socket(&msiRecordClients[i]);
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[msi_record_client_socket] Thread exited.\n");
    pthread_exit(NULL);
}


// MARK: - Log Message
/*****************************************************************************/
/*                               Log Message                                 */
/*****************************************************************************/
/**
 * Log message thread method
 * @return
 */
void *log_message_thread_method() {
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "*********************************************\n");
    print_logs(LL_INFO, true, "**********    Log Message Thread   **********\n");
    print_logs(LL_INFO, true, "*********************************************\n");
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "Log message thread starting...\n");

    while (running) {
        // memory
//        print_memory_info_one_line();

        usleep(1000000);
    }

    print_logs(LL_INFO, true, "Log message thread exit.\n");
    pthread_exit(NULL);
}


// MARK: - MCU Monitor
/*****************************************************************************/
/*                              MCU Monitor                                  */
/*****************************************************************************/
static void on_mcu_fw_version(const char *version) {
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "MCU firmware version: %s\n", version);
    strncpy(mcuVersion, version, sizeof(mcuVersion) - 1);
    mcuVersion[sizeof(mcuVersion) - 1] = '\0';
}

/**
 * ACC callback - handle ACC ON/OFF from MCU
 *
 * @param status  "ON" or "OFF"
 */
static void on_mcu_acc(const char *status) {
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "ACC %s\n", status);
    if (strcmp(status, "OFF") == 0) {
        setMode(E_MIRROR_MODE_POWEROFF);
        shutdownStartTimeMs = get_time_millisecond();

    } else if (strcmp(status, "ON") == 0) {
        setMode(E_MIRROR_MODE_NORMAL);
        shutdownStartTimeMs = 0;
    }
}

/**
 * ACC monitor thread method
 */
void *mcu_monitor_thread_method() {
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "*****************************************************\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "**********        MCU Monitor Thread       **********\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "*****************************************************\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "MCU monitor thread starting...\n");

    if (mcu_open(MCU_DEVICE_PATH) != 0) {
        print_logs(LL_ERROR, true, "[ttyS2] Failed to open %s\n", MCU_DEVICE_PATH);
        goto EXIT;
    }

    MCU_MSG_HANDLER_T handler = {
        .onAdc = NULL,
        .onDi1 = NULL,
        .onDi2 = NULL,
        .onDi3 = NULL,
        .onAcc = on_mcu_acc,
        .onFwVersion = on_mcu_fw_version,
    };

    char line[MCU_LINE_BUF_SIZE];
    long lastShutdownLogSec  = -1;

    while (running) {
        // Retry fetching MCU firmware version
        if (mcuVersion[0] == '\0') {
            mcu_request_fw_version();
        }

        if (mcu_read_line(line, sizeof(line))) {
            // force_print_msi_logs(LL_DEBUG, __FILE__, __LINE__, "[ttyS2] %s\n", line);
            mcu_process_line(line, &handler);
        }

        if (mode == E_MIRROR_MODE_POWEROFF) {
            const long elapsedMs  = get_time_millisecond() - shutdownStartTimeMs;
            const long elapsedSec = elapsedMs / 1000L;

            // Print shutdown log every second
            if (elapsedSec != lastShutdownLogSec) {
                lastShutdownLogSec = elapsedSec;
                force_print_msi_logs(LL_INFO, __FILE__, __LINE__, "Shutting down %lds...\n", elapsedSec);
            }

            if (elapsedMs > (long)msiEMirrorConfig.accOffShutdownDelaySec * 1000L) {
                close_msi_e_mirror();
            }
        } else {
            lastShutdownLogSec = -1;
        }

        usleep(1000);
    }

    EXIT:
    mcu_close();
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "MCU monitor thread exit.\n");
    pthread_exit(NULL);
}


// MARK: - Config
/*****************************************************************************/
/*                                 Config                                    */
/*****************************************************************************/
/**
 * Load the log config from msiLogConfigPath and apply all log settings
 * (level, file level, max size, cleanup interval).
 */
void load_and_init_log_config() {
    // msi log config
    set_msi_log_config_dictionary(msiLogConfigPath);
    load_msi_log_config(&msiLogConfig);

    set_log_level_from_string(msiLogConfig.logLevel);
    set_log_file_level_from_string(msiLogConfig.logFileLevel);
    if (msiLogConfig.logMaxSizeMb > 0)
        set_logs_max_total_size_mb(msiLogConfig.logMaxSizeMb);
    set_logs_cleanup_interval_sec(msiLogConfig.logCleanupIntervalSec);
}


/**
 * Load config path
 */
void load_config_path() {
    const int ret = set_config_dictionary(configPath);

    if (ret == 0) {
        msiEMirrorConfigPath        = get_msi_e_mirror_config_path();
        msiEMirrorImageConfigPath   = get_msi_e_mirror_image_config_path();
        sensorConfigPath            = get_msi_sensor_config_path();
        modelConfigPath             = get_msi_model_config_path();
        vocConfigPath               = get_msi_voc_config_path();
        warningAreaConfigPath       = get_msi_warning_area_config_path();
        warningIconConfigPath       = get_msi_warning_icon_config_path();
        settingsIconConfigPath      = get_msi_settings_icon_config_path();
        numberTextImageConfigPath   = get_number_text_image_config_path();
        screenAutoDimmingConfigPath = get_screen_auto_dimming_config_path();
        shutdownIconConfigPath      = get_shutdown_icon_config_path();
    }
}


/**
 * Check that all config path globals are non-NULL.
 *
 * @return  0 if all paths are set, -1 if any path is NULL.
 */
int check_config_paths() {
    int ret = -1;

    if (msiEMirrorConfigPath == NULL) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "MSI E Mirror config path is NULL\n");
        goto RETURN;
    }
    if (msiEMirrorImageConfigPath == NULL) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "MSI E Mirror image config path is NULL\n");
        goto RETURN;
    }
    if (sensorConfigPath == NULL) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Sensor config path is NULL\n");
        goto RETURN;
    }
    if (modelConfigPath == NULL) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Model config path is NULL\n");
        goto RETURN;
    }
    if (vocConfigPath == NULL) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "VOC config path is NULL\n");
        goto RETURN;
    }
    if (warningAreaConfigPath == NULL) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Warning area config path is NULL\n");
        goto RETURN;
    }
    if (warningIconConfigPath == NULL) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Warning icon config path is NULL\n");
        goto RETURN;
    }
    if (settingsIconConfigPath == NULL) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Settings icon config path is NULL\n");
        goto RETURN;
    }
    if (numberTextImageConfigPath == NULL) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Number text image config path is NULL\n");
        goto RETURN;
    }
    if (screenAutoDimmingConfigPath == NULL) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Screen auto dimming config path is NULL\n");
        goto RETURN;
    }
    if (shutdownIconConfigPath == NULL) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Shutdown icon config path is NULL\n");
        goto RETURN;
    }
    ret = 0;

    RETURN:
    return ret;
}

/**
 * Load config 1
 */
void load_config_1() {
    /** MSI E Mirror Config **/
    set_msi_e_mirror_config_dictionary(msiEMirrorConfigPath);
    load_msi_e_mirror_config(&msiEMirrorConfig);
    
    /** Sensor Config **/
    set_sensor_config_dictionary(sensorConfigPath);
    load_sensor_config(sensorInfo);
    
    /** VOC Config **/
    set_voc_config_dictionary(vocConfigPath);
    load_voc_config(&vocInfo);
}

/**
 * Load config 2
 */
void load_config_2() {
    /** MSI E Mirror Image Config **/
    set_msi_e_mirror_image_config_dictionary(msiEMirrorImageConfigPath);
    load_msi_e_mirror_image_config(msiEMirrorImageConfig);

    /** Model Config **/
    set_model_config_dictionary(modelConfigPath);
    load_model_config(&modelConfig);

    /** Warning Config **/
    set_warning_area_config_dictionary(warningAreaConfigPath);
    load_warning_area_config(warningAreaConfig);
    load_warning_icon(warningIconConfigPath, warningIconConfig, 1);
    
    /** Settings Config **/
    load_settings_config(settingsIconConfigPath, settingsControlBar, settingsConfig, 1);
    
    /** Number Text Image Config **/
    set_number_text_image_config_dictionary(numberTextImageConfigPath);
    load_number_text_image_config(numberTextImageConfig);
    
    /** Screen Auto Dimming Config **/
    const int ret = set_screen_auto_dimming_config_dictionary(screenAutoDimmingConfigPath);
    if (ret == 0) {
        load_screen_auto_dimming_config(&screenAutoDimmingConfig);
    }

    /** Shutdown Config **/
    load_shutdown_icon(shutdownIconConfigPath, shutdownIconConfig, 1);
}


// MARK: - Close
/*****************************************************************************/
/*                                   Close                                   */
/*****************************************************************************/
/**
 * Close MSI E Mirror
 * Releases all allocated resources and stops all running threads and services.
 */
void close_msi_e_mirror() {
    shutdown_msi_record();

    running = 0;
    encoderRunning = 1;
    bufferManagerRunning = false;
    inferenceDispatchRunning = false;

    // for (int i = 0; i < 2; i++) close_msi_record_socket(&msiRecordClients[i]);

    wakeup_nnm_fifo_queue_manager();
}


/*****************************************************************************/
/*                                 Signal                                    */
/*****************************************************************************/
/**
 * Signal kill
 * @param signo
 */
void signal_kill(int signo) {
    print_logs(LL_INFO, true, "Signal kill: %d\n", signo);
    setMode(E_MIRROR_MODE_SHUTDOWN);
    close_msi_e_mirror();
}


/*****************************************************************************/
/*                               Print Usage                                 */
/*****************************************************************************/
static void print_usage(const char *prog) {
    fprintf(stderr,
            "Usage:\n"
            "    %s [-c <config_file>] [-l <log_config_file>] [-w] [-h]\n"
            "Options:\n"
            "    -c <config_file>      Path to the main configuration file\n"
            "    -l <log_config_file>  Path to the log configuration file\n"
            "    -w                    Enable watchdog\n"
            "    -h                    Show this help message\n",
            prog);
}


// MARK: - Main
/*****************************************************************************/
/*                               Main Function                               */
/*****************************************************************************/
int main(int argc, char* argv[]) {
    /***********************************************************/
    /**                    Main Parameters                    **/
    /***********************************************************/
    /* get main input parameters */
    int opt;
    while ((opt = getopt(argc, argv, "c:l:wh")) != -1) {
        switch (opt) {
            case 'c':
                configPath = strdup(optarg);
                break;

            case 'l':
                msiLogConfigPath = strdup(optarg);
                break;

            case 'w':
                watchdogEnable = 1;
                break;

            case 'h':
            default:
                print_usage(argv[0]);
                return 1;
        }
    }


    /* crash test: NULL dereference → SIGSEGV — remove after verification */
    // *(int *)0 = 42;


    /***********************************************************/
    /**                          Log                          **/
    /***********************************************************/
    // Kneron NNM log level
    VMF_SetDebugMessageLevel(VMF_DML_ERROR);

    // set log default settings
    set_logs_app_name(LOG_APP_NAME);
    init_logs_file(LOG_FILE_DEFAULT_PATH);
    load_and_init_log_config();
    start_log_cleanup_thread();


    /***********************************************************/
    /**                        Watchdog                       **/
    /***********************************************************/
    // Setup watchdog
    if (watchdogEnable) {
        if (watchdog_init(watchdogTimeout) < 0) {
            force_print_msi_logs_force_write_file(LL_ERROR, __FILE__, __LINE__, "Watchdog init failed! System not protected.\n");
        } else {
            force_print_msi_logs_force_write_file(LL_SUCCESS, __FILE__, __LINE__, "Watchdog init success!\n");
        }
    } else {
        force_print_msi_logs_force_write_file(LL_WARNING, __FILE__, __LINE__, "Watchdog is disabled.\n");
    }


    // Kernel version
    get_kernel_version(kernelVersion, sizeof(kernelVersion));

    // device tree blob (dtb) version
    get_device_tree_blob_version(dtbVersion, sizeof(dtbVersion));


    /***********************************************************/
    /**                      Config Path                      **/
    /***********************************************************/
    load_config_path();


    force_print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "\n");
    force_print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "==========         MSI E Mirror         ==========\n");
    force_print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "Version              : %s\n", VERSION);
    force_print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "Kernel               : %s\n", kernelVersion);
    force_print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "DTB                  : %s\n", dtbVersion);
    force_print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "Log config           : %s\n", msiLogConfigPath            ? msiLogConfigPath            : "(null)");
    force_print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "Config               : %s\n", configPath                  ? configPath                  : "(null)");
    force_print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "MSI E Mirror cfg     : %s\n", msiEMirrorConfigPath        ? msiEMirrorConfigPath        : "(null)");
    force_print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "MSI E Mirror img cfg : %s\n", msiEMirrorImageConfigPath   ? msiEMirrorImageConfigPath   : "(null)");
    force_print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "Sensor cfg           : %s\n", sensorConfigPath            ? sensorConfigPath            : "(null)");
    force_print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "Model cfg            : %s\n", modelConfigPath             ? modelConfigPath             : "(null)");
    force_print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "VOC cfg              : %s\n", vocConfigPath               ? vocConfigPath               : "(null)");
    force_print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "Warning area cfg     : %s\n", warningAreaConfigPath       ? warningAreaConfigPath       : "(null)");
    force_print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "Warning icon cfg     : %s\n", warningIconConfigPath       ? warningIconConfigPath       : "(null)");
    force_print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "Settings icon cfg    : %s\n", settingsIconConfigPath      ? settingsIconConfigPath      : "(null)");
    force_print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "Num text img cfg     : %s\n", numberTextImageConfigPath   ? numberTextImageConfigPath   : "(null)");
    force_print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "Auto dimming cfg     : %s\n", screenAutoDimmingConfigPath ? screenAutoDimmingConfigPath : "(null)");
    force_print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "Shutdown icon cfg    : %s\n", shutdownIconConfigPath      ? shutdownIconConfigPath      : "(null)");
    force_print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "==================================================\n");


    /***********************************************************/
    /**                   Check Config Path                   **/
    /***********************************************************/
    if (check_config_paths() != 0) exit(-1);


    /***********************************************************/
    /**                      Set Signal                       **/
    /***********************************************************/
    signal(SIGINT,  signal_kill);  // Ctrl+C
    signal(SIGTERM, signal_kill);  // System shutdown / kill command
    signal(SIGHUP,  signal_kill);  // Terminal disconnected
    // signal(SIGSEGV, signal_kill);  // Segmentation fault
    // signal(SIGPIPE, SIG_IGN);      // Ignore: prevent crash when writing to a closed pipe


    /**======================================             Stage 1 (VOC)             ======================================**/

    /***********************************************************/
    /**                   Configuration  1                    **/
    /***********************************************************/
    load_config_1();


    /***********************************************************/
    /**                        Screen                         **/
    /***********************************************************/
    set_led_brightness(100);


    /***********************************************************/
    /**                    Video Source                       **/
    /***********************************************************/
    int vencOutputCount = 1;
    for (int sensorIndex = 0; sensorIndex < MAX_SENSOR_NUM; ++sensorIndex) {
        // set sensor config
        sensorInfo[sensorIndex] = sensorInfo[sensorIndex];

        // initialize video source
        if (init_video_source(&sensorInfo[sensorIndex],
                              sensorIndex,
                              0,
                              vsrc_init_callback[sensorIndex]))
            goto EXIT;

        // initialize ssm reader
        snprintf(sensorInfo[sensorIndex].ssmPinName, 32, VSRC_PIN"_%d_0", sensorIndex);
        sensorInfo[sensorIndex].ptSsmHandle = init_ssm_reader(sensorInfo[sensorIndex].ssmPinName);
        if (!sensorInfo[sensorIndex].ptSsmHandle)
            goto EXIT;

        // initialize bind
        if (init_bind(&sensorInfo[sensorIndex]))
            goto EXIT;

        // set ifp mirror
        set_ifp_mirror(sensorInfo[sensorIndex].g_ptVsrcHandle);


        /***********************************************************/
        /**                      Video Encoder                    **/
        /***********************************************************/
        for (int encoderIndex = 0; encoderIndex < sensorInfo[sensorIndex].encoderNum; ++encoderIndex) {
            snprintf(sensorInfo[sensorIndex].videoEncoder[encoderIndex].vencPin, 32, VENC_OUTPUT_PIN"_%d", vencOutputCount);
            vencOutputCount = vencOutputCount+1;

            // initialize SRB (synchronous ring buffer)
            if (init_output_srb(sensorInfo[sensorIndex].videoEncoder[encoderIndex].vencPin,
                                sensorInfo[sensorIndex].videoEncoder[encoderIndex].videoEncoderInfo.dwEncodeBufferAmount,
                                sensorInfo[sensorIndex].videoEncoder[encoderIndex].videoEncoderInfo.dwEncodeBufferSize,
                                &sensorInfo[sensorIndex].videoEncoder[encoderIndex].ptSRB))
                goto EXIT;

            // initialize video encoder
            sensorInfo[sensorIndex].videoEncoder[encoderIndex].ptHandle = init_video_encoder(sensorInfo[sensorIndex].videoEncoder[encoderIndex].videoEncoderInfo,
                                                                                              sensorInfo[sensorIndex].videoEncoder[encoderIndex].ptSRB,
                                                                                              sensorInfo[sensorIndex].g_ptBind);
            if (!sensorInfo[sensorIndex].videoEncoder[encoderIndex].ptHandle)
                goto EXIT;
        }
    }
    
    /***********************************************************/
    /**                         DMA                           **/
    /***********************************************************/
    ptVOCDmaHandle = init_dma();
    ptVOCDma2dDescYUV = create_dma_2d_descriptor(1);
    if (!ptVOCDmaHandle || !ptVOCDma2dDescYUV)
        goto EXIT;
    ptPIP1DmaHandle = init_dma();
    ptPIP1Dma2dDescBGRA = create_dma_2d_descriptor(0);
    if (!ptPIP1DmaHandle || !ptPIP1Dma2dDescBGRA)
        goto EXIT;
    ptPIP2DmaHandle = init_dma();
    ptPIP2Dma2dDescBGRA = create_dma_2d_descriptor(0);
    if (!ptPIP2DmaHandle || !ptPIP2Dma2dDescBGRA)
        goto EXIT;
    ptModelDmaHandle = init_dma();
    ptModelDma2dDescYUV = create_dma_2d_descriptor(1);
    if (!ptModelDmaHandle || !ptModelDma2dDescYUV)
        goto EXIT;
    ptSettingsDmaHandle = init_dma();
    ptSettingsDma2dDescBGRA = create_dma_2d_descriptor(0);
    if (!ptSettingsDmaHandle || !ptSettingsDma2dDescBGRA)
        goto EXIT;


    /***********************************************************/
    /**                      ISP Rotate                       **/
    /***********************************************************/
    ptIspRotateHandle = init_isp_rotate(vocInfo.canvasWidth, vocInfo.canvasHeight, 1);
    if (!ptIspRotateHandle)
        goto EXIT;


    /***********************************************************/
    /**                         VOC                           **/
    /***********************************************************/
    pVdispHandle = init_video_display(vocInfo);
    if (!pVdispHandle)
        goto EXIT;


    /***********************************************************/
    /**                   Thread (Create)                     **/
    /***********************************************************/
    pthread_create(&vocThread, NULL, voc_thread_method, NULL);



    /**======================================             Stage 2                    ======================================**/

    /***********************************************************/
    /**                   Configuration                       **/
    /***********************************************************/
    load_config_2();


    /***********************************************************/
    /**                        Speaker                         **/
    /***********************************************************/
    init_speaker_volume(&msiEMirrorConfig, settingsConfig);


    /***********************************************************/
    /**                        Screen                         **/
    /***********************************************************/
    init_screen_auto_dimming(&msiEMirrorConfig, settingsConfig);
    init_screen_brightness(&msiEMirrorConfig, settingsConfig);


    /***********************************************************/
    /**                         Side                          **/
    /***********************************************************/
    init_side(&msiEMirrorConfig, settingsConfig);


    /***********************************************************/
    /**                       Text                            **/
    /***********************************************************/
    init_font(textFontPath, &textFontInfo);
    fontReady = 1;


    /***********************************************************/
    /**                         NNM                           **/
    /***********************************************************/
    // initialize model inference app
    if (init_model_inference_app() != 0)
        goto EXIT;

    // NNM fifo queue
    if (init_nnm_fifo_queue_manager(modelConfig.nnmModelInfo.inferenceWidth, modelConfig.nnmModelInfo.inferenceHeight) != 0)
        goto EXIT;

    // load model
    if (load_model(modelConfig.nnmModelInfo.modelPath) != 0)
        goto EXIT;


    /***********************************************************/
    /**                   Thread (Create)                     **/
    /***********************************************************/
    pthread_create(&pip1Thread, NULL, pip_1_thread_method, NULL);
    pthread_create(&pip2Thread, NULL, pip_2_thread_method, NULL);
    pthread_create(&encoderThread, NULL, encoder_thread_method, NULL);
    pthread_create(&modelInferenceThread, NULL, model_inference_thread_method, NULL);
    pthread_create(&bufferManagerEnqueueThread, NULL, VMF_NNM_Fifoq_Manager_Enqueue_Image_Thread, &bufferManagerRunning);
    pthread_create(&inferenceDispatcherThread, NULL, VMF_NNM_Inference_Image_Dispatcher_Thread, &inferenceDispatchRunning);
    pthread_create(&buttonEventThread, NULL, button_event_thread_method, NULL);
    pthread_create(&settingsThread, NULL, settings_thread_method, NULL);
    if (msiEMirrorConfig.speakerEnable) pthread_create(&speakerThread, NULL, speaker_thread_method, NULL);
    pthread_create(&screenAutoDimmingThread, NULL, screen_auto_dimming_thread_method, NULL);
    pthread_create(&logMessageThread, NULL, log_message_thread_method, NULL);
    pthread_create(&mcuMonitorThread, NULL, mcu_monitor_thread_method, NULL);
    pthread_create(&msiRecordClientThread, NULL, msi_record_client_socket_thread_method, NULL);


    // Launch msi_record instances for cam1 and cam2 in the background.
    // Each instance runs independently and is controlled via Unix Domain Socket.
    start_msi_record();


    /***********************************************************/
    /**                    Thread (Join)                      **/
    /***********************************************************/
    pthread_join(vocThread, NULL);
    pthread_join(pip1Thread, NULL);
    pthread_join(pip2Thread, NULL);
    pthread_join(encoderThread, NULL);
    pthread_join(modelInferenceThread, NULL);
    pthread_join(bufferManagerEnqueueThread, NULL);
    pthread_join(inferenceDispatcherThread, NULL);
    pthread_join(buttonEventThread, NULL);
    pthread_join(settingsThread, NULL);
    if (msiEMirrorConfig.speakerEnable) pthread_join(speakerThread, NULL);
    pthread_join(screenAutoDimmingThread, NULL);
    pthread_join(logMessageThread, NULL);
    pthread_join(mcuMonitorThread, NULL);
    pthread_join(msiRecordClientThread, NULL);

    /***********************************************************/
    /**                        EXIT                           **/
    /***********************************************************/
    EXIT:
    // close watchdog
    if (watchdogEnable) {
        watchdog_close();
    }

    // nnm
    destroy_model(modelConfig.nnmModelInfo.jobId);
    destroy_model_inference_app();
    destroy_nnm_fifo_queue_manager();

    // voc
    release_video_display(pVdispHandle);

    // dma
    release_dma(ptPIP1DmaHandle);
    destroy_dma_descriptor(ptPIP1Dma2dDescBGRA);
    release_dma(ptPIP2DmaHandle);
    destroy_dma_descriptor(ptPIP2Dma2dDescBGRA);
    release_dma(ptModelDmaHandle);
    destroy_dma_descriptor(ptModelDma2dDescYUV);
    release_dma(ptSettingsDmaHandle);
    destroy_dma_descriptor(ptSettingsDma2dDescBGRA);

    for (int sensorIndex = 0; sensorIndex < MAX_SENSOR_NUM; ++sensorIndex) {
        // video encoder
        for (int encoderIndex = 0; encoderIndex < sensorInfo[sensorIndex].encoderNum; ++encoderIndex) {
            release_video_encoder(sensorInfo[sensorIndex].videoEncoder[encoderIndex].ptHandle,
                                  &sensorInfo[sensorIndex].videoEncoder[encoderIndex].ptSRB);
        }
        // bind
        release_bind(&sensorInfo[sensorIndex]);
        // ssm reader
        release_ssm_reader(sensorInfo[sensorIndex].ptSsmHandle);
        // video source
        release_video_source(&sensorInfo[sensorIndex]);
    }

    // release
    release_msi_e_mirror_image_config(msiEMirrorImageConfig);
    release_warning_area_config(warningAreaConfig);
    release_warning_icon_utils(warningIconConfig);
    release_settings_utils(settingsControlBar, settingsConfig);
    release_number_text_image_config(numberTextImageConfig);

    // release text font
    release_font(&textFontInfo);

    // Stop log cleanup thread and close log file
    stop_log_cleanup_thread();
    close_logs_file();

    // acc shutdown
    if (mode == E_MIRROR_MODE_POWEROFF) mcu_shutdown();
}