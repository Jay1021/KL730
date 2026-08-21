//
// Created by meimei on 2025/12/5.
//

#ifndef SDK_VIDEO_DISPLAY_VOC_UTILS_H
#define SDK_VIDEO_DISPLAY_VOC_UTILS_H

#include <video_display.h>


/****************************************************/
/**                PIP Information                 **/
/****************************************************/
typedef struct {
    unsigned int enable;
    char* format;
    unsigned int width;
    unsigned int height;
    unsigned int stride;
    unsigned int startX;
    unsigned int startY;
} PIP_INFO_T;

/****************************************************/
/**                VOC Information                 **/
/****************************************************/
typedef struct {
    // VOC
    unsigned int id;
    char* ssmName;
    char* format;
    unsigned int width;
    unsigned int height;
    unsigned int stride;
    VMF_VDISP_FRAME_MODE frameMode;
    unsigned int canvasWidth;
    unsigned int canvasHeight;
    unsigned char canvasBackgroundYUV[3];

    // PIP 1
    PIP_INFO_T pipInfo1;

    // PIP 2
    PIP_INFO_T pipInfo2;
} VOC_INFO_T;


/**
 * Initialize video display (VOC)
 *
 * @param vocInfo
 *
 * @return [VMF_VDISP_HANDLE_T*]
 */
VMF_VDISP_HANDLE_T* init_video_display(VOC_INFO_T vocInfo);

/**
 * Release video display (VOC)
 *
 * @param g_ptDisplayHandle
 *
 * @return 0: Succeeded.
 *         Negative integer: Failed.
 */
int release_video_display(VMF_VDISP_HANDLE_T* g_ptDisplayHandle);

/**
 * Stop PIP 1
 *
 * @param g_ptDisplayHandle
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int stop_pip_1(VMF_VDISP_HANDLE_T* g_ptDisplayHandle);

/**
 * Stop PIP 2
 *
 * @param g_ptDisplayHandle
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int stop_pip_2(VMF_VDISP_HANDLE_T* g_ptDisplayHandle);


#endif //SDK_VIDEO_DISPLAY_VOC_UTILS_H
