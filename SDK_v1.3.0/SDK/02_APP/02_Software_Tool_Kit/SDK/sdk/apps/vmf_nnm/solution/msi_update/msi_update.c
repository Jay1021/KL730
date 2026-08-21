//
// Created by meimei on 2025/10/20.
//

#include <pthread.h>
#include <unistd.h>
#include <signal.h>
#include <stdlib.h>

#include "include/msi_update.h"

#include "../msi_common/log/include/log.h"
#include "../msi_common/include/video_display_voc_utils.h"
#include "../msi_common/include/yuv_utils.h"
#include "../msi_common/include/dma_utils.h"
#include "../msi_common/include/bgra8888_utils.h"
#include "../msi_common/include/led_utils.h"

#include <sync_shared_memory.h>


/*****************************/
/**          DMA            **/
/*****************************/
VMF_DMA_HANDLE_T* ptDmaHandle;
VMF_DMA_DESCRIPTOR_T* ptDma2dDescYUV;


/*****************************/
/**   Video Display (VOC)   **/
/*****************************/
VOC_INFO_T vocInfo = {
        .id = 0,
        .format = "YM12",
        .width = 1920,
        .height = 720,
        .canvasWidth = 1920,
        .canvasHeight = 768,

        .pipInfo1 = {
                .enable = 1,
                .format = "AR24",
                .width = 512,
                .height = 512,
                .startX = 704,
                .startY = 104
        },

        .pipInfo2 = {
                .enable = 1,
                .format = "AR24",
                .width = 256,
                .height = 512,
                .startX = 448,
                .startY = 104
        }

};
VMF_VDISP_HANDLE_T* ptDisplayHandle;


/*****************************/
/**      Update Image       **/
/*****************************/
UPDATE_IMAGE_INFO_T updateImage[UPDATE_IMAGE_NUM] = {
        {NULL, "/mnt/flash/leipzig/kp_firmware/msi_update/images/update_01.bgra", 512, 512},
        {NULL, "/mnt/flash/leipzig/kp_firmware/msi_update/images/update_02.bgra", 512, 512},
        {NULL, "/mnt/flash/leipzig/kp_firmware/msi_update/images/update_03.bgra", 512, 512},
        {NULL, "/mnt/flash/leipzig/kp_firmware/msi_update/images/update_04.bgra", 512, 512},
        {NULL, "/mnt/flash/leipzig/kp_firmware/msi_update/images/update_05.bgra", 512, 512},
};
UPDATE_IMAGE_INFO_T updateSuccessImage = {
        NULL, "/mnt/flash/leipzig/kp_firmware/msi_update/images/update_success.bgra", 512, 512
};
UPDATE_IMAGE_INFO_T updateFailImage = {
        NULL, "/mnt/flash/leipzig/kp_firmware/msi_update/images/update_fail.bgra", 512, 512
};
UPDATE_IMAGE_INFO_T backupSystemTextImage = {
        NULL, "/mnt/flash/leipzig/kp_firmware/msi_update/images/backup_system_text.bgra", 256, 512
};
UPDATE_IMAGE_INFO_T updateTextImage = {
        NULL, "/mnt/flash/leipzig/kp_firmware/msi_update/images/update_text.bgra", 256, 512
};
UPDATE_IMAGE_INFO_T removeBackupTextImage = {
        NULL, "/mnt/flash/leipzig/kp_firmware/msi_update/images/remove_backup_text.bgra", 256, 512
};
UPDATE_IMAGE_INFO_T recoverBackupTextImage = {
        NULL, "/mnt/flash/leipzig/kp_firmware/msi_update/images/recover_backup_text.bgra", 256, 512
};


/*****************************/
/**          Thread         **/
/*****************************/
pthread_t vodThread;
pthread_t pip1Thread;
pthread_t pip2Thread;
pthread_t updateThread;


/*****************************/
/**           Flag          **/
/*****************************/
int running = 1;
UPDATE_STATE updateState = BACKUP_SYSTEM;
int updateSuccess = -1;       // 1: Success, -1: Fail


/*****************************/
/**         Command         **/
/*****************************/
char* backupCmd = "cd /mnt/flash && tar -cf /mnt/flash/backup.tar etc/ leipzig/";
char* recoverBackupCmd = "tar -xf /mnt/flash/backup.tar -C /mnt/flash";
char* removeBackupCmd = "rm /mnt/flash/backup.tar";
char* removeAllFileCmd = "rm -r /mnt/flash/etc/ /mnt/flash/leipzig/";
char* updateCmd = "tar -xf /mnt/sd/msi/update.tar -C /mnt/flash";
char* renameUpdateFileCmd = "mv /mnt/sd/msi/update.tar /mnt/sd/msi/update.tar.old";


/*****************************/
/**           Log           **/
/*****************************/
int verbose = 0;


/*****************************************************************************/
/*                                 Signal                                    */
/*****************************************************************************/
/**
 * Signal kill
 * @param signo
 */
void signal_kill(int signo) {
    print_logs(LL_INFO, true, "Signal kill: %d\n", signo);
    running = 0;
}


/*****************************************************************************/
/*                                   VOC                                     */
/*****************************************************************************/
/**
 * VOC thread method
 * @return
 */
void *voc_thread_method() {
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "*********************************************\n");
    print_logs(LL_INFO, true, "**********       VOC Thread        **********\n");
    print_logs(LL_INFO, true, "*********************************************\n");
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "VOC thread starting...\n");

    // queue
    unsigned int queueIndex = 0;

    // background
    int backgroundWidth = 1920;
    int backgroundHeight = 720;
    int backgroundYSize = backgroundWidth * backgroundHeight;
    int backgroundUSize = backgroundYSize >> 2;
    unsigned char BLK_YUV[3] = {16, 128, 128};
    VMF_VIDEO_BUF_T yuvBlackBackgroundBuffer[VMF_VIDEO_DISPLAY_MIN_QUEUE_SIZE];
    for (int i = 0; i < VMF_VIDEO_DISPLAY_MIN_QUEUE_SIZE; ++i) {
        yuvBlackBackgroundBuffer[i].apbyVirtAddr[0] = create_yuv_image(ptDmaHandle, backgroundWidth, backgroundHeight, BLK_YUV, verbose);
        yuvBlackBackgroundBuffer[i].apbyVirtAddr[1] = yuvBlackBackgroundBuffer[i].apbyVirtAddr[0] + backgroundYSize;
        yuvBlackBackgroundBuffer[i].apbyVirtAddr[2] = yuvBlackBackgroundBuffer[i].apbyVirtAddr[1] + backgroundUSize;
        yuvBlackBackgroundBuffer[i].apbyPhysAddr[0] = MemBroker_GetPhysAddr(yuvBlackBackgroundBuffer[i].apbyVirtAddr[0]);
        yuvBlackBackgroundBuffer[i].apbyPhysAddr[1] = MemBroker_GetPhysAddr(yuvBlackBackgroundBuffer[i].apbyVirtAddr[1]);
        yuvBlackBackgroundBuffer[i].apbyPhysAddr[2] = MemBroker_GetPhysAddr(yuvBlackBackgroundBuffer[i].apbyVirtAddr[2]);

        MemBroker_CacheCopyBack(yuvBlackBackgroundBuffer[i].apbyVirtAddr[0], backgroundWidth * backgroundHeight * 3 / 2);
    }

    while (running) {
        // display to panel
        VMF_VDISP_ProcessOneFrame(ptDisplayHandle, &yuvBlackBackgroundBuffer[queueIndex], &queueIndex);

        usleep(1000);
    }


    print_logs(LL_INFO, true, "VOC thread finish.\n");
    pthread_exit(NULL);
}

/*****************************************************************************/
/*                                   PIP                                     */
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

    // queue
    unsigned int queueIndex = 0;

    // pip buffer
    VMF_VIDEO_BUF_T pipBuffer[VMF_VIDEO_DISPLAY_MIN_QUEUE_SIZE];

    // load update image
    int updateNum = 0;
    for (int i = 0; i < UPDATE_IMAGE_NUM; ++i) {
        updateImage[i].imageBuffer = load_bgra8888_image(updateImage[i].imagePath, updateImage[i].width, updateImage[i].height, verbose);
        MemBroker_CacheCopyBack(updateImage[i].imageBuffer, updateImage[i].width * updateImage[i].height * 4);
    }

    // success image
    updateSuccessImage.imageBuffer = load_bgra8888_image(updateSuccessImage.imagePath, updateSuccessImage.width, updateSuccessImage.height, verbose);
    MemBroker_CacheCopyBack(updateSuccessImage.imageBuffer, updateSuccessImage.width * updateSuccessImage.height * 4);

    // fail image
    updateFailImage.imageBuffer = load_bgra8888_image(updateFailImage.imagePath, updateFailImage.width, updateFailImage.height, verbose);
    MemBroker_CacheCopyBack(updateFailImage.imageBuffer, updateFailImage.width * updateFailImage.height * 4);

    while (running) {
        pipBuffer[queueIndex].apbyVirtAddr[0] = (unsigned char*) updateImage[updateNum].imageBuffer;
        pipBuffer[queueIndex].apbyPhysAddr[0] = MemBroker_GetPhysAddr(pipBuffer[queueIndex].apbyVirtAddr[0]);

        // display to pip
        VMF_VDISP_PIP_ProcessOneFrame(ptDisplayHandle, &pipBuffer[queueIndex], &queueIndex);

        if (updateNum < UPDATE_IMAGE_NUM - 1) updateNum++;
        else updateNum = 0;
        usleep(100000);
    }

    // show update status
    if (updateSuccess == 1) {
        pipBuffer[queueIndex].apbyVirtAddr[0] = (unsigned char*) updateSuccessImage.imageBuffer;
        pipBuffer[queueIndex].apbyPhysAddr[0] = MemBroker_GetPhysAddr(pipBuffer[queueIndex].apbyVirtAddr[0]);
    } else {
        pipBuffer[queueIndex].apbyVirtAddr[0] = (unsigned char*) updateFailImage.imageBuffer;
        pipBuffer[queueIndex].apbyPhysAddr[0] = MemBroker_GetPhysAddr(pipBuffer[queueIndex].apbyVirtAddr[0]);
    }
    VMF_VDISP_PIP_ProcessOneFrame(ptDisplayHandle, &pipBuffer[queueIndex], &queueIndex);
    usleep(5000000);

    // stop pip
    VMF_VDISP_PIP_Stop(ptDisplayHandle);

    // release memory
    for (int i = 0; i < UPDATE_IMAGE_NUM; ++i) {
        MemBroker_FreeMemory(updateImage[i].imageBuffer);
    }
    MemBroker_FreeMemory(updateSuccessImage.imageBuffer);
    MemBroker_FreeMemory(updateFailImage.imageBuffer);
    for (int i = 0; i < VMF_VIDEO_DISPLAY_MIN_QUEUE_SIZE; ++i) {
        MemBroker_FreeMemory(pipBuffer[i].apbyVirtAddr[0]);
    }
    print_logs(LL_INFO, true, "PIP 1 thread finish.\n");
    pthread_exit(NULL);
}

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

    // queue
    unsigned int queueIndex = 0;

    // pip buffer
    VMF_VIDEO_BUF_T pipBuffer[VMF_VIDEO_DISPLAY_MIN_QUEUE_SIZE];

    // load image
    backupSystemTextImage.imageBuffer = load_bgra8888_image(backupSystemTextImage.imagePath, backupSystemTextImage.width, backupSystemTextImage.height, verbose);
    MemBroker_CacheCopyBack(backupSystemTextImage.imageBuffer, backupSystemTextImage.width * backupSystemTextImage.height * 4);
    updateTextImage.imageBuffer = load_bgra8888_image(updateTextImage.imagePath, updateTextImage.width, updateTextImage.height, verbose);
    MemBroker_CacheCopyBack(updateTextImage.imageBuffer, updateTextImage.width * updateTextImage.height * 4);
    removeBackupTextImage.imageBuffer = load_bgra8888_image(removeBackupTextImage.imagePath, removeBackupTextImage.width, removeBackupTextImage.height, verbose);
    MemBroker_CacheCopyBack(removeBackupTextImage.imageBuffer, removeBackupTextImage.width * removeBackupTextImage.height * 4);
    recoverBackupTextImage.imageBuffer = load_bgra8888_image(recoverBackupTextImage.imagePath, recoverBackupTextImage.width, recoverBackupTextImage.height, verbose);
    MemBroker_CacheCopyBack(recoverBackupTextImage.imageBuffer, recoverBackupTextImage.width * recoverBackupTextImage.height * 4);

    while (running) {
        if (updateState == BACKUP_SYSTEM) {
            pipBuffer[queueIndex].apbyVirtAddr[0] = (unsigned char*) backupSystemTextImage.imageBuffer;
        } else if (updateState == UPDATE) {
            pipBuffer[queueIndex].apbyVirtAddr[0] = (unsigned char*) updateTextImage.imageBuffer;
        } else if (updateState == REMOVE_BACKUP) {
            pipBuffer[queueIndex].apbyVirtAddr[0] = (unsigned char*) removeBackupTextImage.imageBuffer;
        } else if (updateState == RECOVER_BACKUP) {
            pipBuffer[queueIndex].apbyVirtAddr[0] = (unsigned char*) recoverBackupTextImage.imageBuffer;
        }
        pipBuffer[queueIndex].apbyPhysAddr[0] = MemBroker_GetPhysAddr(pipBuffer[queueIndex].apbyVirtAddr[0]);

        // display to pip
        VMF_VDISP_PIP2_ProcessOneFrame(ptDisplayHandle, &pipBuffer[queueIndex], &queueIndex);

        usleep(100000);
    }

    // clean pip 2
    int TRANSPARENT_COLOR_BGRA[4] = {0, 0, 0, 0};
    void* transparentBuffer = create_bgra8888(256, 512, TRANSPARENT_COLOR_BGRA, verbose);
    MemBroker_CacheCopyBack(transparentBuffer, 256 * 512 * 4);
    pipBuffer[queueIndex].apbyVirtAddr[0] = transparentBuffer;
    pipBuffer[queueIndex].apbyPhysAddr[0] = MemBroker_GetPhysAddr(pipBuffer[queueIndex].apbyVirtAddr[0]);
    VMF_VDISP_PIP2_ProcessOneFrame(ptDisplayHandle, &pipBuffer[queueIndex], &queueIndex);
    usleep(10000);

    // stop pip
    VMF_VDISP_PIP2_Stop(ptDisplayHandle);

    // release memory
    MemBroker_FreeMemory(backupSystemTextImage.imageBuffer);
    MemBroker_FreeMemory(updateTextImage.imageBuffer);
    MemBroker_FreeMemory(removeBackupTextImage.imageBuffer);
    MemBroker_FreeMemory(recoverBackupTextImage.imageBuffer);
    MemBroker_FreeMemory(transparentBuffer);
    for (int i = 0; i < VMF_VIDEO_DISPLAY_MIN_QUEUE_SIZE; ++i) {
        MemBroker_FreeMemory(pipBuffer[i].apbyVirtAddr[0]);
    }
    print_logs(LL_INFO, true, "PIP 2 thread finish.\n");
    pthread_exit(NULL);
}


/*****************************************************************************/
/*                                  Update                                   */
/*****************************************************************************/
/**
 * Update thread method
 * @return
 */
void* update_thread_method() {
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "*********************************************\n");
    print_logs(LL_INFO, true, "**********      Update Thread      **********\n");
    print_logs(LL_INFO, true, "*********************************************\n");
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "Update thread starting...\n");


    // backup
    updateState = BACKUP_SYSTEM;
    print_logs(LL_INFO, true, "Backup system (%s)...\n", backupCmd);
    int ret = system(backupCmd);
    sleep(5);
    if (ret == 0) print_logs(LL_SUCCESS, true, "Backup system succeeded.\n");
    else {
        print_logs(LL_ERROR, true, "Backup system failed (ret: %d).\n", ret);
        goto EXIT;
    }

    // remove all old file
    updateState = UPDATE;
    print_logs(LL_INFO, true, "Remove all old file (%s)...\n", removeAllFileCmd);
    ret = system(removeAllFileCmd);
    if (ret == 0) print_logs(LL_SUCCESS, true, "Remove all old file succeeded.\n");
    else print_logs(LL_ERROR, true, "Remove all old file failed (ret: %d).\n", ret);

    // update
    print_logs(LL_INFO, true, "Update (%s)...\n", updateCmd);
    ret = system(updateCmd);
    sleep(5);
    if (ret == 0) {
        print_logs(LL_SUCCESS, true, "Update succeeded.\n");

        // rename update file
        print_logs(LL_INFO, true, "Rename update file (%s)...\n", renameUpdateFileCmd);
        ret = system(renameUpdateFileCmd);
        if (ret == 0) print_logs(LL_SUCCESS, true, "Rename update file succeeded.\n");
        else print_logs(LL_ERROR, true, "Rename update file failed (ret: %d).\n", ret);

    } else {
        print_logs(LL_ERROR, true, "Update failed (ret: %d).\n", ret);

        // recover backup
        updateState = RECOVER_BACKUP;
        print_logs(LL_INFO, true, "Recover backup (%s)\n...", recoverBackupCmd);
        ret = system(recoverBackupCmd);
        if (ret == 0) print_logs(LL_SUCCESS, true, "Recover backup succeeded.\n");
        else print_logs(LL_ERROR, true, "Recover backup failed (ret: %d).\n", ret);
        goto EXIT;
    }

    // remove backup
    updateState = REMOVE_BACKUP;
    print_logs(LL_INFO, true, "Remove backup (%s)...\n", removeBackupCmd);
    ret = system(removeBackupCmd);
    sleep(5);
    if (ret == 0) print_logs(LL_SUCCESS, true, "Remove backup succeeded.\n");
    else print_logs(LL_ERROR, true, "Remove backup failed (ret: %d).\n", ret);

    updateSuccess = 1;

    EXIT:
    running = 0;
    print_logs(LL_INFO, true, "Update thread finish.\n");
    pthread_exit(NULL);
}



/*****************************************************************************/
/*                               Main Function                               */
/*****************************************************************************/
int main(int argc, char* argv[]) {
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "================   MSI Update   ================\n");

    /***********************************************************/
    /**                        Screen                         **/
    /***********************************************************/
    set_led_brightness(100);


    /***********************************************************/
    /**                        SIGNAL                         **/
    /***********************************************************/
    signal(SIGINT, signal_kill);


    /***********************************************************/
    /**                          DMA                          **/
    /***********************************************************/
    ptDmaHandle = init_dma();
    ptDma2dDescYUV = create_dma_2d_descriptor(1);
    if (!ptDmaHandle || !ptDma2dDescYUV)
        goto EXIT;


    /***********************************************************/
    /**                  Video Display (VOC)                  **/
    /***********************************************************/
    ptDisplayHandle = init_video_display(vocInfo);
    if (!ptDisplayHandle)
        goto EXIT;


    /***********************************************************/
    /**                   Thread (Create)                     **/
    /***********************************************************/
    // voc thread
    pthread_create(&vodThread, NULL, voc_thread_method, NULL);
    pthread_create(&pip1Thread, NULL, pip_1_thread_method, NULL);
    pthread_create(&pip2Thread, NULL, pip_2_thread_method, NULL);
    pthread_create(&updateThread, NULL, update_thread_method, NULL);

    /***********************************************************/
    /**                    Thread (Join)                      **/
    /***********************************************************/
    pthread_join(vodThread, NULL);
    pthread_join(pip1Thread, NULL);
    pthread_join(pip2Thread, NULL);
    pthread_join(updateThread, NULL);

    /***********************************************************/
    /**                        EXIT                           **/
    /***********************************************************/
    EXIT:
    sleep(1);
    // voc
    release_video_display(ptDisplayHandle);

    // dma
    release_dma(ptDmaHandle);

    system("reboot");
}