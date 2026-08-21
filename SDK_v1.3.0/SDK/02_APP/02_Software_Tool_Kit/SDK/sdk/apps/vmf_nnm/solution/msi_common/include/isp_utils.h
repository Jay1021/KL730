//
// Created by meimei on 2025/11/27.
//

#ifndef SDK_ISP_UTILS_H
#define SDK_ISP_UTILS_H

// #include "video_source.h"
// #include "video_isp_process.h"
#include "../../../../vtcs_root_leipzig/include/vmf/video_source.h"
#include "../../../../vtcs_root_leipzig/include/vmf/video_isp_process.h"

/**
 * Set ISP rotation
 *
 * @param vsrcHandle
 * @param rotateType
 *
 * @return  0: Success
 *         -1: Fail
 */
int set_isp_rotation(VMF_VSRC_HANDLE_T* vsrcHandle, VMF_FEC_ROTATE_TYPE rotateType);

/**
 * Draw isp privacy mask
 *
 * @param g_ptVsrcHandle
 * @param sourceWidth
 * @param sourceHeight
 *
 * @return  0: Success
 *         -1: Fail
 */
int draw_isp_privacy_mask_box(VMF_VSRC_HANDLE_T* g_ptVsrcHandle, int enable, int sourceWidth, int sourceHeight,
                              int boxStartX, int boxStartY, int boxWidth, int boxHeight);

/**
 * Release ISP privacy mask buffer
 */
void release_isp_privacy_mask_buffer();

/**
 * Initialize ISP rotate
 *
 * @param inputWidth
 * @param inputHeight
 * @param rotateMode
 *
 * @return [VMF_ISP_HANDLE_T*]
 */
VMF_ISP_HANDLE_T* init_isp_rotate(int inputWidth, int inputHeight, int rotateMode);

/**
 * Release ISP rotate
 *
 * @return  0: Success
 *         -1: Fail
 */
int release_isp_rotate(VMF_ISP_HANDLE_T* ispHandle);

/**
 * ISP rotate
 *
 * @param ispHandle
 * @param src
 * @param srcPhy
 * @param srcWidth
 * @param srcHeight
 * @param dst
 * @param dstPhy
 *
 * @return  0: Success
 *         -1: Fail
 */
int isp_rotate(VMF_ISP_HANDLE_T* ispHandle,
               void* src, void* srcPhy, int srcWidth, int srcHeight,
               void* dst, void* dstPhy);

#endif //SDK_ISP_UTILS_H
