//
// Created by meimei on 2025/12/8.
//

#include <string.h>
#include <unistd.h>

#include "include/resize_utils.h"
#include "log/include/log.h"

// #include "mem_broker.h"
// #include "resize.h"
#include "../../../../vtcs_root_leipzig/include/vmf/video_buf.h"
#include "../../../../vtcs_root_leipzig/include/vmf/resize.h"
#include "../../../../vtcs_root_leipzig/include/util/mem_broker.h"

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
                                    int resizeWidth, int resizeHeight, int resizeStride) {
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "[%s] =====>   Initialize Resize Handle   <=====\n", __FUNCTION__);


    // Resize handle
    VMF_RS_HANDLE_T* g_ptResizeHandle = NULL;

    // initialize resize handle
    VMF_RS_INITOPT_T init_opt;
    VMF_RS_CONFIG_T config_opt;
    memset(&init_opt, 0, sizeof(VMF_RS_INITOPT_T));
    memset(&config_opt, 0, sizeof(VMF_RS_CONFIG_T));

    init_opt.dwSrcWidth  = srcWidth;
    init_opt.dwSrcHeight = srcHeight;
    init_opt.dwSrcStride = srcStride;
    init_opt.eItpMode = eItpMode;
    init_opt.bAntiAliasing = antiAliasing;
    init_opt.dwResizeNum = resizeNum;
    init_opt.pszParamsDir = "./Resource/ISP/0/";

    config_opt.dwDstWidth  = resizeWidth;
    config_opt.dwDstHeight = resizeHeight;
    config_opt.dwDstStride = resizeStride;

    g_ptResizeHandle = VMF_RS_Init(&init_opt, &config_opt);
    usleep(10000);
    if (g_ptResizeHandle) {
        print_logs(LL_SUCCESS, true, "[%s] Initialize resize handle [VMF_RS_Init] succeeded.\n", __FUNCTION__);
    } else {
        print_logs(LL_ERROR, true, "[%s] Initialize resize handle [VMF_RS_Init] failed!!!\n", __FUNCTION__);
    }

    print_logs(LL_INFO, true, "[%s] ==========================================\n", __FUNCTION__);
    return g_ptResizeHandle;
}

/**
 * Release resize handle
 *
 * @param g_ptResizeHandle
 *
 * @return [int]    0: Success
 *                 -1: Fail
 */
int release_resize_handle(VMF_RS_HANDLE_T* g_ptResizeHandle) {
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "[%s] =====>   Release Resize Handle   <=====\n", __FUNCTION__);
    int ret = -1;

    if (g_ptResizeHandle) {
        ret = VMF_RS_Release(g_ptResizeHandle);
        if (ret == 0) {
            print_logs(LL_SUCCESS, true, "[%s] Release resize handle [VMF_RS_Release] succeeded.\n", __FUNCTION__);
        } else {
            print_logs(LL_ERROR, true, "[%s] Release resize handle [VMF_RS_Release] failed (%d) !!!\n", __FUNCTION__, ret);
        }
    }
    print_logs(LL_INFO, true, "[%s] =======================================\n", __FUNCTION__);
    return ret;
}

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
                            int verbose) {
    int inputBufferSize = width * height * 3 / 2;
    void* inputPhyBuffer = MemBroker_GetPhysAddr(inputBuffer);

    // output buffer
    int outputBufferSize = resizeWidth * resizeHeight * 3 / 2;
    void* outputBuffer = MemBroker_GetMemory(outputBufferSize, VMF_ALIGN_TYPE_DEFAULT);
    if (outputBuffer == NULL) {
        print_logs(LL_ERROR, true, "Resize yuv image error. Get memory failed.\n");
        goto RETURN;
    }
    void* outputPhyBuffer = MemBroker_GetPhysAddr(outputBuffer);

    // resize
    VMF_VIDEO_BUF_T tRsFrameInfo;
    VMF_VIDEO_BUF_T	tRsOutbuf;
    memset(&tRsFrameInfo, 0, sizeof(VMF_VIDEO_BUF_T));
    memset(&tRsOutbuf, 0, sizeof(VMF_VIDEO_BUF_T));

    // source
    MemBroker_CacheCopyBack(inputBuffer, inputBufferSize);
    if (offset == NULL) {
        tRsFrameInfo.apbyVirtAddr[0] = inputBuffer;
        tRsFrameInfo.apbyVirtAddr[1] = tRsFrameInfo.apbyVirtAddr[0] + width * height;
        tRsFrameInfo.apbyVirtAddr[2] = tRsFrameInfo.apbyVirtAddr[1] + width * height / 4;
        tRsFrameInfo.apbyPhysAddr[0] = inputPhyBuffer;
        tRsFrameInfo.apbyPhysAddr[1] = tRsFrameInfo.apbyPhysAddr[0] + width * height;
        tRsFrameInfo.apbyPhysAddr[2] = tRsFrameInfo.apbyPhysAddr[1] + width * height / 4;
    } else {
        tRsFrameInfo.apbyVirtAddr[0] = inputBuffer + offset[0];
        tRsFrameInfo.apbyVirtAddr[1] = inputBuffer + offset[1];
        tRsFrameInfo.apbyVirtAddr[2] = inputBuffer + offset[2];
        tRsFrameInfo.apbyPhysAddr[0] = inputPhyBuffer + offset[0];
        tRsFrameInfo.apbyPhysAddr[1] = inputPhyBuffer + offset[1];
        tRsFrameInfo.apbyPhysAddr[2] = inputPhyBuffer + offset[2];
    }

    // destination
    tRsOutbuf.apbyVirtAddr[0] = outputBuffer;
    tRsOutbuf.apbyVirtAddr[1] = tRsOutbuf.apbyVirtAddr[0] + resizeWidth * resizeHeight;
    tRsOutbuf.apbyVirtAddr[2] = tRsOutbuf.apbyVirtAddr[1] + resizeWidth * resizeHeight / 4;
    tRsOutbuf.apbyPhysAddr[0] = outputPhyBuffer;
    tRsOutbuf.apbyPhysAddr[1] = tRsOutbuf.apbyPhysAddr[0] + resizeWidth * resizeHeight;
    tRsOutbuf.apbyPhysAddr[2] = tRsOutbuf.apbyPhysAddr[1] + resizeWidth * resizeHeight / 4;

    int ret = VMF_RS_ProcessOneFrame(g_ptResizeHandle, &tRsOutbuf, &tRsFrameInfo);
    if (ret == 0) {
        if (verbose == 1) print_logs(LL_DEBUG, true, "[%s] Resize [VMF_RS_ProcessOneFrame] succeeded.\n", __FUNCTION__);
    } else {
        if (verbose == 1) print_logs(LL_ERROR, true, "[%s] Resize [VMF_RS_ProcessOneFrame] failed (%d) !!!\n", __FUNCTION__, ret);
    }

    RETURN:
    return outputBuffer;
}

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
                void* srcBuffer, const int width, const int height, unsigned int offset[3],
                void* dstBuffer, const int resizeWidth, const int resizeHeight,
                const int verbose) {
    if (srcBuffer == NULL) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Source buffer is NULL.\n");
        return;
    }
    if (dstBuffer == NULL) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Destination buffer is NULL.\n");
        return;
    }

    int srcBufferSize = width * height * 3 / 2;
    void* srcPhyBuffer = MemBroker_GetPhysAddr(srcBuffer);
    void* dstPhyBuffer = MemBroker_GetPhysAddr(dstBuffer);

    // resize
    VMF_VIDEO_BUF_T tRsFrameInfo;
    VMF_VIDEO_BUF_T	tRsOutbuf;
    memset(&tRsFrameInfo, 0, sizeof(VMF_VIDEO_BUF_T));
    memset(&tRsOutbuf, 0, sizeof(VMF_VIDEO_BUF_T));

    // source
    MemBroker_CacheCopyBack(srcBuffer, srcBufferSize);
    if (offset == NULL) {
        tRsFrameInfo.apbyVirtAddr[0] = srcBuffer;
        tRsFrameInfo.apbyVirtAddr[1] = tRsFrameInfo.apbyVirtAddr[0] + width * height;
        tRsFrameInfo.apbyVirtAddr[2] = tRsFrameInfo.apbyVirtAddr[1] + width * height / 4;
        tRsFrameInfo.apbyPhysAddr[0] = srcPhyBuffer;
        tRsFrameInfo.apbyPhysAddr[1] = tRsFrameInfo.apbyPhysAddr[0] + width * height;
        tRsFrameInfo.apbyPhysAddr[2] = tRsFrameInfo.apbyPhysAddr[1] + width * height / 4;
    } else {
        tRsFrameInfo.apbyVirtAddr[0] = srcBuffer + offset[0];
        tRsFrameInfo.apbyVirtAddr[1] = srcBuffer + offset[1];
        tRsFrameInfo.apbyVirtAddr[2] = srcBuffer + offset[2];
        tRsFrameInfo.apbyPhysAddr[0] = srcPhyBuffer + offset[0];
        tRsFrameInfo.apbyPhysAddr[1] = srcPhyBuffer + offset[1];
        tRsFrameInfo.apbyPhysAddr[2] = srcPhyBuffer + offset[2];
    }

    // destination
    tRsOutbuf.apbyVirtAddr[0] = dstBuffer;
    tRsOutbuf.apbyVirtAddr[1] = tRsOutbuf.apbyVirtAddr[0] + resizeWidth * resizeHeight;
    tRsOutbuf.apbyVirtAddr[2] = tRsOutbuf.apbyVirtAddr[1] + resizeWidth * resizeHeight / 4;
    tRsOutbuf.apbyPhysAddr[0] = dstPhyBuffer;
    tRsOutbuf.apbyPhysAddr[1] = tRsOutbuf.apbyPhysAddr[0] + resizeWidth * resizeHeight;
    tRsOutbuf.apbyPhysAddr[2] = tRsOutbuf.apbyPhysAddr[1] + resizeWidth * resizeHeight / 4;

    int ret = VMF_RS_ProcessOneFrame(g_ptResizeHandle, &tRsOutbuf, &tRsFrameInfo);
    if (ret == 0) {
        if (verbose == 1) print_msi_logs(LL_DEBUG, __FILE__, __LINE__, "[%s] Resize [VMF_RS_ProcessOneFrame] succeeded.\n");
    } else {
        if (verbose == 1) print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Resize [VMF_RS_ProcessOneFrame] failed (%d) !!!\n", ret);
    }
}