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
#define _GNU_SOURCE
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

#include <vmf_nnm_inference_app.h>

#include "application_init.h"

#include "kdp2_usb_companion.h"
#include "vmf_nnm_fifoq_manager.h"
#include "vmf_nnm_usbd_hal.h"

extern void *kdp2_usb_companion_image_thread(void *arg);
extern void *kdp2_usb_companion_result_thread(void *arg);

bool _blDispatchRunning = true;
bool _blFifoqManagerRunning = true;
extern bool _blRecvRunning;
extern bool _blResultRunning;
extern bool _blUsbDeviceRunning;

bool _blMainStanby = true;

unsigned int gdwModelId;

void sig_kill(int signo)
{
    _blMainStanby = false;
    _blDispatchRunning = false;
    _blResultRunning = false;

    _blFifoqManagerRunning = false;
    kdp2_usb_companion_usb_wakeup();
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

int main (int argc, char* argv[])
{
    uint32_t major, minor, patch, build;

    VMF_NNM_Get_Version(&major, &minor, &patch, &build);

    printf("\n\n**********************************************************\n");
    printf("Kneron Firmware\n");
    printf("Ver. %d.%d.%d.%d\n", major, minor, patch, build);
    printf("Build Time: %s %s\n", __DATE__, __TIME__);
    printf("**********************************************************\n");

    int ret = 0;

    //pthread_t task_infcb_handle;  //kmdw_inference_result_handler_callback_thread;
    pthread_t task_inf_data_handle; //kmdw_inference_image_dispatcher_thread;
    pthread_t task_usb_recv_handle; //kdp2_usb_companion_image_thread;
    pthread_t task_usb_send_handle; //kdp2_usb_companion_result_thread;
    pthread_t task_buf_mgr_handle;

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

    pthread_create(&task_usb_recv_handle, NULL, kdp2_usb_companion_image_thread, NULL);
    pthread_setname_np(task_usb_recv_handle, "usb_recv");

    pthread_create(&task_usb_send_handle, NULL, kdp2_usb_companion_result_thread, NULL);
    pthread_setname_np(task_usb_send_handle, "usb_send");
    /* companion mode init */
    kdp2_usb_companion_init();

    pthread_create(&task_buf_mgr_handle, NULL, VMF_NNM_Fifoq_Manager_Enqueue_Image_Thread, &_blFifoqManagerRunning);
    pthread_setname_np(task_buf_mgr_handle, "Fifoq_Manager");
    pthread_create(&task_inf_data_handle, NULL, VMF_NNM_Inference_Image_Dispatcher_Thread, &_blDispatchRunning);
    pthread_setname_np(task_inf_data_handle, "Img_Dispatcher");
    // pause();

    pthread_join(task_usb_recv_handle, NULL);
    VMF_NNM_Usbd_Close();

    VMF_NNM_Fifoq_Manager_Wakeup();
    pthread_join(task_usb_send_handle, NULL);


    pthread_join(task_buf_mgr_handle, NULL);
    pthread_join(task_inf_data_handle, NULL);

    app_destroy();  //VMF_NNM_Inference_App_Destroy();
    VMF_NNM_Fifoq_Manager_Release_All_Buffer();

    printf("%s end\n", __func__);

    return ret;
}
