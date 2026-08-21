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

#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <getopt.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/resource.h>

#include <iniparser/iniparser.h>
#include <sync_shared_memory.h>
#include <ssm_info.h>

#include <vmf_nnm_inference_app.h>
#include <vmf_nnm_fifoq_manager.h>

#include "application_init.h"
#include "kdp2_hico_mipi.h"
#include "vmf_nnm_usbd_hal.h"

//fifo queue buffer setting
#define IMAGE_BUFFER_COUNT      3
#define IMAGE_BUFFER_SIZE       2 * 1920 * 1080
#define RESULT_BUFFER_COUNT     2
#define RESULT_BUFFER_SIZE      5 * 1024 * 1024

#define HICO_MIPI_CONFIG_PATH "./ini/hico_mipi.ini"


extern void *kdp2_hico_mipi_image_thread(void *arg);
extern void *kdp2_hico_update_result_thread(void *arg);
extern void *kdp2_hico_mipi_usb_cmd_thread(void *arg);

extern int app_header_send_inference(uintptr_t buf_addr, bool *bl_run_next_inference, void* arg, unsigned char* image_buffer, VMF_VSRC_SSM_OUTPUT_INFO_T* vsrc_ssm_info);
extern int app_header_recv_inference(uintptr_t buf_addr, bool *bl_run_next_inference);

bool _blDispatchRunning = true;         //VMF_NNM_Fifoq_Manager_Enqueue_Image_Thread: This thread control argument.
                                        //true: keep running, false: this operation should only be invoked before terminating the process.
bool _blFifoqManagerRunning = true;     //VMF_NNM_Inference_Image_Dispatcher_Thread: This thread control argument.
                                        //true: keep running, false: this operation should only be invoked before terminating the process.
extern bool _blRecvRunning;
extern bool _blUsbCmdRunning;
extern bool _blResultRunning;
extern bool _blUsbDeviceRunning;
extern ssm_handle_t  	*gptSsmHandle;

bool _blMainStanby = true;

int loadConfig(char* HicoMipiConfigPath, HICO_MIPI_INIT_OPT_T* pHicoMipiInit)
{
	dictionary* ini = NULL;
	const char* tmp = NULL;
	struct stat info;

	//! check file
	if (0 != stat(HicoMipiConfigPath, &info))
		return -1;

	if (!(info.st_mode & S_IFREG))
		return -1;

	printf("iniparser_load %s \n", HicoMipiConfigPath);
	ini = iniparser_load(HicoMipiConfigPath);

	/*
	tmp = iniparser_getstring(ini, "streamer:resource_dir", NULL);
	if(tmp)
		gSource.resourceDir = strdup(tmp);
	*/
	tmp = iniparser_getstring(ini, "sensor:sensor_cfg", NULL);
	if(tmp)
		pHicoMipiInit->tSensorConf.pszSensorConfigPath = strdup(tmp);

	tmp = iniparser_getstring(ini, "sensor:autoscene_config", NULL);
	if(tmp /*&& (app_mode != VMF_VSRC_APP_MODE_DMA422TO420)*/)	// Disable autoscene when app_mode == VMF_VSRC_APP_MODE_DMA422TO420
        pHicoMipiInit->tSensorConf.pszAutoSceneConfigPath = strdup(tmp);

    tmp = iniparser_getstring(ini, "sensor:fusion_cfg", NULL);
    if (tmp)
        pHicoMipiInit->tSensorConf.pszFusionConfigPath = strdup(tmp);

    tmp = iniparser_getstring(ini, "sensor:fec_calibrate_path", NULL);
    if (tmp)
        pHicoMipiInit->tSensorConf.pszFecCalibratePath = strdup(tmp);

    tmp = iniparser_getstring(ini, "sensor:fec_conf_path", NULL);
    if (tmp)
        pHicoMipiInit->tSensorConf.pszFecConfPath = strdup(tmp);

    pHicoMipiInit->tSensorConf.dwFecMode = iniparser_getint(ini, "sensor:fec_mode", 0);
    pHicoMipiInit->tSensorConf.dwFecAppType = iniparser_getint(ini, "sensor:initial_fec_app_type", 0);
    pHicoMipiInit->dwEisEnable = iniparser_getint(ini, "sensor:eis_enable", 0);

    printf("[NNM] sensor_cfg: %s autoscene_config: %s \n", pHicoMipiInit->tSensorConf.pszSensorConfigPath, pHicoMipiInit->tSensorConf.pszAutoSceneConfigPath);
    if (pHicoMipiInit->tSensorConf.pszFusionConfigPath) {
        printf("[NNM] fusion_cfg: %s\n", pHicoMipiInit->tSensorConf.pszFusionConfigPath);
    }
    printf("[NNM] fec_calibrate: %s fec_conf: %s \n", pHicoMipiInit->tSensorConf.pszFecCalibratePath, pHicoMipiInit->tSensorConf.pszFecConfPath);


	pHicoMipiInit->pszModelPath = strdup(iniparser_getstring(ini, "nnm:ModelPath", "model.nef"));
	pHicoMipiInit->dwImageWidth = iniparser_getint(ini, "nnm:ImageWidth", 640);
	pHicoMipiInit->dwImageHeight = iniparser_getint(ini, "nnm:ImageHeight", 640);
	pHicoMipiInit->fThreshold = (float)iniparser_getdouble(ini, "nnm:Threshold", 0.5);
	pHicoMipiInit->dwModelId = iniparser_getint(ini, "nnm:ModelId", 211);
	pHicoMipiInit->dwJobId = iniparser_getint(ini, "nnm:JobId", 11);
	//pszReaderSsmName = strdup(iniparser_getstring(ini, "nnm:ReaderSsmName", "vsrc_ssm_0_640_640"));
	pHicoMipiInit->fFps = (float)iniparser_getdouble(ini, "nnm:Fps", 1);
    if (pHicoMipiInit->fFps == 0) {
        pHicoMipiInit->fFps = 1;
        printf("[Fps = 0], set a default fps %f.\n", pHicoMipiInit->fFps);
    }

    //eGetImageBufMode = iniparser_getint(ini, "nnm:GetImageBufMode", 0);
    //eProcessMode = iniparser_getint(ini, "nnm:ProcessMode", 0);

	printf("[NNM] Model: %s ImageWidth: %d ImageHeight: %d Threshold: %f Fps: %f \n", pHicoMipiInit->pszModelPath, pHicoMipiInit->dwImageWidth, pHicoMipiInit->dwImageHeight, pHicoMipiInit->fThreshold, pHicoMipiInit->fFps);
	printf("[NNM] Model: %s dwModelId: %d dwJobId: %d \n", pHicoMipiInit->pszModelPath, pHicoMipiInit->dwModelId, pHicoMipiInit->dwJobId);
    iniparser_freedict(ini);
	return 0;
}

void sig_kill(int signo)
{
    kdp2_hico_mipi_usb_wakeup();
    kdp2_hico_mipi_camera_wakeup();

    if(gptSsmHandle)//get image sensor yuv data on HICO/HOST mode
        SSM_Reader_Wakeup(gptSsmHandle);


    _blMainStanby = false;
    _blDispatchRunning = false;
    _blResultRunning = false;   //kdp2_hico_update_result_thread

    _blFifoqManagerRunning = false;

    //VMF_NNM_Fifoq_Manager_Wakeup();

    if (SIGSEGV == signo) {
    #ifdef DEBUG
        struct rlimit rlim, rlim_new;
        printf("Dump stack start...ulimit -c unlimited\n");
        if (getrlimit(RLIMIT_CORE, &rlim) == 0) {
            rlim_new.rlim_cur = rlim_new.rlim_max = RLIM_INFINITY;
            if (setrlimit(RLIMIT_CORE, &rlim_new) != 0) {
                rlim_new.rlim_cur = rlim_new.rlim_max = rlim.rlim_max;
                (void) setrlimit(RLIMIT_CORE, &rlim_new);
            }
        }
        system("echo /tmp/core.%e.%p.%t > /proc/sys/kernel/core_pattern");
        printf("Dump stack end...\n");
    #endif
    }
}

void print_usage(char* argv[])
{
    printf("Usage 1, setting by ini: %s, default auto load [%s] \r\n", argv[0], HICO_MIPI_CONFIG_PATH);
    printf("Usage 2, setting by arg: %s [-m<nef_file>] [-i<kneron_model_id> -j<job_id>] [-w<width>] [-h<height>] [-t<threshold>] [-f<fps>]\r\n", argv[0]);
    printf("\t %s -c ./Resource/VIC/0/os05a10_2560x1920_ch0.cfg -a ./Resource/AutoScene/autoscene_conf.cfg -m nef/models_730.nef -i 211 -j 11 -w 640 -h 480 -t 0.5 -f 10 \n", argv[0]);
}

char* parse_argument(int argc, char* argv[]) {
    int ch;
    char* pszConfigPath = NULL;

    while ((ch = getopt(argc, argv, "c:")) != -1) {
        switch (ch) {
            case 'c':
                if(pszConfigPath == NULL) {
                    pszConfigPath = strdup(optarg);
                    printf("pszHicoMipionfigPath = %s\n", pszConfigPath);
                }
                break;

            default:
                print_usage(argv);
        }
    }

    if (NULL == pszConfigPath ) {
        print_usage(argv);

        return NULL;
    }

    return pszConfigPath;
}

int main (int argc, char* argv[])
{
    uint32_t major, minor, patch, build;
    char* pszHicoMipiConfigPath = NULL;

    VMF_NNM_Get_Version(&major, &minor, &patch, &build);

    printf("\n\n**********************************************************\n");
    printf("Kneron Firmware\n");
    printf("Ver. %d.%d.%d.%d\n", major, minor, patch, build);
    printf("Build Time: %s %s\n", __DATE__, __TIME__);
    printf("**********************************************************\n");
    printf("HICO MIPI mode \n");

    int usb_boot = -1;
    //pthread_t task_infcb_handle;  //kmdw_inference_result_handler_callback_thread;
    pthread_t task_inf_data_handle; //VMF_NNM_Inference_Image_Dispatcher_Thread;

    pthread_t task_mipi_image_handle; // <-> kdp2_hico_mipi_image_thread;        //pthread_t task_usb_recv_handle; // <-> kdp2_usb_companion_image_thread;
    pthread_t task_update_result_handle; // <-> kdp2_hico_update_result_thread;  //pthread_t task_usb_send_handle; // <-> kdp2_usb_companion_result_thread;
    pthread_t task_usb_cmd_handle;
    pthread_t task_buf_mgr_handle;

    int ret = KP_SUCCESS;
    HICO_MIPI_INIT_OPT_T HicoMipiInit; //for hico mipi mode/thread

    memset(&HicoMipiInit, 0, sizeof(HICO_MIPI_INIT_OPT_T));

    if(argc > 1) {
        pszHicoMipiConfigPath = parse_argument(argc, argv);
        if(pszHicoMipiConfigPath == NULL)   //parse argument
            goto EXIT;

        if(0 != loadConfig(pszHicoMipiConfigPath, &HicoMipiInit))                  // load ini file
            goto EXIT;
    }
    else {
    	if(0 != loadConfig(HICO_MIPI_CONFIG_PATH, &HicoMipiInit))                              // load ini file
        	goto EXIT;
    }

    //! register signal
    signal(SIGTERM, sig_kill);
    signal(SIGKILL, sig_kill);
    signal(SIGINT, sig_kill);

    //SIGSEGV
    struct sigaction sa;
    memset(&sa, 0, sizeof(struct sigaction));
    sigemptyset(&sa.sa_mask);
    sa.sa_handler  = sig_kill;
    sa.sa_flags = SA_SIGINFO|SA_RESETHAND;  // Reset signal handler to system default after signal triggered
    sigaction(SIGSEGV, &sa, NULL);

    printf("[%s] app_initialize \n", __func__);
    app_initialize();   //VMF_NNM_Inference_App_Init(_app_func);
    HicoMipiInit.ptDmaInfo = dma2d_init();
    if(HicoMipiInit.ptDmaInfo == NULL){
        goto EXIT;
    }

    VMF_NNM_Is_Usb_Boot_Mode(&usb_boot);
    if (1 == usb_boot) {
        printf("HICO FW is running in usb-boot mode, load model from usb\n");
    } else if (0 == usb_boot) {   //debug mode
        printf("HICO FW is running in flash-boot mode, load model from flash\n");
        VMF_NNM_Load_Model_From_File(HicoMipiInit.pszModelPath);
    }

    VMF_NNM_Fifoq_Manager_Allocate_Buffer(IMAGE_BUFFER_COUNT, IMAGE_BUFFER_SIZE, RESULT_BUFFER_COUNT, RESULT_BUFFER_SIZE);

    pthread_create(&task_mipi_image_handle, NULL, kdp2_hico_mipi_image_thread, &HicoMipiInit);
    pthread_create(&task_update_result_handle, NULL, kdp2_hico_update_result_thread, NULL);
    pthread_create(&task_usb_cmd_handle, NULL, kdp2_hico_mipi_usb_cmd_thread, &HicoMipiInit);

    pthread_create(&task_buf_mgr_handle, NULL, VMF_NNM_Fifoq_Manager_Enqueue_Image_Thread, &_blFifoqManagerRunning);
    pthread_create(&task_inf_data_handle, NULL, VMF_NNM_Inference_Image_Dispatcher_Thread, &_blDispatchRunning);

    /* HICO mode init */
    kdp2_hico_mipi_init();

    // pause();

    pthread_join(task_usb_cmd_handle, NULL);
    pthread_join(task_mipi_image_handle, NULL);
    VMF_NNM_Usbd_Close();

    VMF_NNM_Fifoq_Manager_Wakeup();

    pthread_join(task_update_result_handle, NULL);

    pthread_join(task_buf_mgr_handle, NULL);
    pthread_join(task_inf_data_handle, NULL);

    app_destroy();  //VMF_NNM_Inference_App_Destroy();
    VMF_NNM_Fifoq_Manager_Release_All_Buffer();

    ret = 0;

EXIT:
    printf("%s free\n", __func__);
    if(HicoMipiInit.pszModelPath)
        free(HicoMipiInit.pszModelPath);

    if(HicoMipiInit.tSensorConf.pszSensorConfigPath)
        free(HicoMipiInit.tSensorConf.pszSensorConfigPath);

    if(HicoMipiInit.tSensorConf.pszAutoSceneConfigPath)
        free(HicoMipiInit.tSensorConf.pszAutoSceneConfigPath);

    if(HicoMipiInit.ptDmaInfo)
        dma2d_release(HicoMipiInit.ptDmaInfo);

    printf("%s end\n", __func__);
    return ret;
}
