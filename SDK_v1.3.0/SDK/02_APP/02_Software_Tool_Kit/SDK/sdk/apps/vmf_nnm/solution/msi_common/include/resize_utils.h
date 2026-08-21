//
// Created by meimei on 2025/12/8.
//

#ifndef SDK_RESIZE_UTILS_H
#define SDK_RESIZE_UTILS_H

// #include "resize.h"
#include "../../../../vtcs_root_leipzig/include/vmf/resize.h"
#include "../../../../vtcs_root_leipzig/include/vmf/config_isp.h"

/**
 * Initialize resize handle
 *
 * @param srcWidth
 * @param srcHeight
 * @param srcStride
 * @param eItpMode
 * @param antiAliasing
 * @param resizeNum
 * @param resizeWidth
 * @param resizeHeight
 * @param resizeStride
 *
 * @return [VMF_RS_HANDLE_T*]
 */
VMF_RS_HANDLE_T* init_resize_handle(int srcWidth, int srcHeight, int srcStride,
                                    VMF_ISP_ITP_MODE eItpMode, int antiAliasing, int resizeNum,
                                    int resizeWidth, int resizeHeight, int resizeStride);

/**
 * Release resize handle
 *
 * @param g_ptResizeHandle
 *
 * @return [int]    0: Success
 *                 -1: Fail
 */
int release_resize_handle(VMF_RS_HANDLE_T* g_ptResizeHandle);

/**
 * Resize YUV image return new buffer
 *
 * @param g_ptResizeHandle
 * @param inputBuffer
 * @param width
 * @param height
 * @param offset
 * @param resizeWidth
 * @param resizeHeight
 * @param verbose
 *
 * @return [void*]
 */
void* resize_yuv_return_new(VMF_RS_HANDLE_T* g_ptResizeHandle,
                            void* inputBuffer, int width, int height, unsigned int offset[3],
                            int resizeWidth, int resizeHeight,
                            int verbose);

/**
 * Resize YUV image
 *
 * @param g_ptResizeHandle
 * @param srcBuffer
 * @param width
 * @param height
 * @param offset
 * @param dstBuffer
 * @param resizeWidth
 * @param resizeHeight
 * @param verbose
 */
void resize_yuv(VMF_RS_HANDLE_T* g_ptResizeHandle,
                void* srcBuffer, int width, int height, unsigned int offset[3],
                void* dstBuffer, int resizeWidth, int resizeHeight,
                int verbose);

#endif //SDK_RESIZE_UTILS_H
