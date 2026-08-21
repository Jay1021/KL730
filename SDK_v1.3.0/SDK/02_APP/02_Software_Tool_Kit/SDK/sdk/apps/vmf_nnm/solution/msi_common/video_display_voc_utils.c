//
// Created by meimei on 2025/12/5.
//

#include <string.h>
#include <linux/videodev2.h>

#include "include/video_display_voc_utils.h"
#include "log/include/log.h"

#include <video_display.h>

/**
 * Initialize video display (VOC)
 *
 * @param vocInfo
 *
 * @return [VMF_VDISP_HANDLE_T*]
 */
VMF_VDISP_HANDLE_T* init_video_display(VOC_INFO_T vocInfo) {
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "[%s] =====>   Initialize video display   <=====\n", __FUNCTION__);
    print_logs(LL_INFO, true, "[%s] id: %d\n", __FUNCTION__, vocInfo.id);
    print_logs(LL_INFO, true, "[%s] format: %s (%d)\n", __FUNCTION__, vocInfo.format, v4l2_fourcc(vocInfo.format[0], vocInfo.format[1], vocInfo.format[2], vocInfo.format[3]));
    print_logs(LL_INFO, true, "[%s] width: %d\n", __FUNCTION__, vocInfo.width);
    print_logs(LL_INFO, true, "[%s] height: %d\n", __FUNCTION__, vocInfo.height);
    print_logs(LL_INFO, true, "[%s] stride: %d\n", __FUNCTION__, vocInfo.stride);
    print_logs(LL_INFO, true, "[%s] frame mode: %d\n", __FUNCTION__, vocInfo.frameMode);
    print_logs(LL_INFO, true, "[%s] [PIP 1]\n", __FUNCTION__);
    print_logs(LL_INFO, true, "[%s]     enable: %d\n", __FUNCTION__, vocInfo.pipInfo1.enable);
    print_logs(LL_INFO, true, "[%s]     format: %s\n", __FUNCTION__, vocInfo.pipInfo1.format);
    print_logs(LL_INFO, true, "[%s]     width: %d\n", __FUNCTION__, vocInfo.pipInfo1.width);
    print_logs(LL_INFO, true, "[%s]     height: %d\n", __FUNCTION__, vocInfo.pipInfo1.height);
    print_logs(LL_INFO, true, "[%s]     stride: %d\n", __FUNCTION__, vocInfo.pipInfo1.stride);
    print_logs(LL_INFO, true, "[%s]     start x: %d\n", __FUNCTION__, vocInfo.pipInfo1.startX);
    print_logs(LL_INFO, true, "[%s]     start y: %d\n", __FUNCTION__, vocInfo.pipInfo1.startY);
    print_logs(LL_INFO, true, "[%s] [PIP 2]\n", __FUNCTION__);
    print_logs(LL_INFO, true, "[%s]     enable: %d\n", __FUNCTION__, vocInfo.pipInfo2.enable);
    print_logs(LL_INFO, true, "[%s]     format: %s\n", __FUNCTION__, vocInfo.pipInfo2.format);
    print_logs(LL_INFO, true, "[%s]     width: %d\n", __FUNCTION__, vocInfo.pipInfo2.width);
    print_logs(LL_INFO, true, "[%s]     height: %d\n", __FUNCTION__, vocInfo.pipInfo2.height);
    print_logs(LL_INFO, true, "[%s]     stride: %d\n", __FUNCTION__, vocInfo.pipInfo2.stride);
    print_logs(LL_INFO, true, "[%s]     start x: %d\n", __FUNCTION__, vocInfo.pipInfo2.startX);
    print_logs(LL_INFO, true, "[%s]     start y: %d\n", __FUNCTION__, vocInfo.pipInfo2.startY);

    //! set video data
    VMF_VDISP_INITOPT_T tDisplayOpt;
    memset(&tDisplayOpt, 0, sizeof(VMF_VDISP_INITOPT_T));
    tDisplayOpt.eVocID = vocInfo.id;
    tDisplayOpt.atLayInfo[VMF_VDISP_L0].dwFormat = v4l2_fourcc(vocInfo.format[0], vocInfo.format[1], vocInfo.format[2], vocInfo.format[3]);
    tDisplayOpt.atLayInfo[VMF_VDISP_L0].dwWidth = vocInfo.width;
    tDisplayOpt.atLayInfo[VMF_VDISP_L0].dwHeight = vocInfo.height;
    vocInfo.stride = VMF_64_ALIGN(vocInfo.width);
    tDisplayOpt.atLayInfo[VMF_VDISP_L0].dwStride = vocInfo.stride;
    tDisplayOpt.eFrameMode = vocInfo.frameMode;

    //! PIP 1
    tDisplayOpt.atLayInfo[VMF_VDISP_L1].bEnable = vocInfo.pipInfo1.enable;
    if (vocInfo.pipInfo1.enable) {
        tDisplayOpt.atLayInfo[VMF_VDISP_L1].dwFormat = v4l2_fourcc(vocInfo.pipInfo1.format[0], vocInfo.pipInfo1.format[1], vocInfo.pipInfo1.format[2], vocInfo.pipInfo1.format[3]);
        tDisplayOpt.atLayInfo[VMF_VDISP_L1].dwWidth = vocInfo.pipInfo1.width;
        tDisplayOpt.atLayInfo[VMF_VDISP_L1].dwHeight = vocInfo.pipInfo1.height;
        vocInfo.pipInfo1.stride = vocInfo.pipInfo1.width * 4;
        tDisplayOpt.atLayInfo[VMF_VDISP_L1].dwStride = vocInfo.pipInfo1.stride;
        tDisplayOpt.atLayInfo[VMF_VDISP_L1].dwStartX = vocInfo.pipInfo1.startX;
        tDisplayOpt.atLayInfo[VMF_VDISP_L1].dwStartY = vocInfo.pipInfo1.startY;
    }

    //! PIP 2
    tDisplayOpt.atLayInfo[VMF_VDISP_L2].bEnable = vocInfo.pipInfo2.enable;
    if (vocInfo.pipInfo2.enable) {
        tDisplayOpt.atLayInfo[VMF_VDISP_L2].dwFormat = v4l2_fourcc(vocInfo.pipInfo2.format[0], vocInfo.pipInfo2.format[1], vocInfo.pipInfo2.format[2], vocInfo.pipInfo2.format[3]);;
        tDisplayOpt.atLayInfo[VMF_VDISP_L2].dwWidth = vocInfo.pipInfo2.width;
        tDisplayOpt.atLayInfo[VMF_VDISP_L2].dwHeight = vocInfo.pipInfo2.height;
        vocInfo.pipInfo2.stride = vocInfo.pipInfo2.width * 4;
        tDisplayOpt.atLayInfo[VMF_VDISP_L2].dwStride = vocInfo.pipInfo2.stride;
        tDisplayOpt.atLayInfo[VMF_VDISP_L2].dwStartX = vocInfo.pipInfo2.startX;
        tDisplayOpt.atLayInfo[VMF_VDISP_L2].dwStartY = vocInfo.pipInfo2.startY;
    }

    //! init vdisp
    VMF_VDISP_HANDLE_T* g_ptDisplayHandle = VMF_VDISP_Init(&tDisplayOpt);
    if (g_ptDisplayHandle) {
        print_logs(LL_SUCCESS, true, "[%s] Initialize video display [VMF_VDISP_Init] succeeded.\n", __FUNCTION__);
    } else {
        print_logs(LL_ERROR, true, "[%s] Initialize video display [VMF_VDISP_Init] failed!!!\n", __FUNCTION__);
        goto RETURN;
    }

    //! reset video display (VOC) all settings
    int ret = VMF_VDISP_All_Setting_Reset(g_ptDisplayHandle);
    if (ret == 0) {
        print_logs(LL_SUCCESS, true, "[%s] Some of VDISP effects reset succeeded.\n", __FUNCTION__);
    } else {
        print_logs(LL_ERROR, true, "[%s] Some of VDISP effects reset failed (ret)!!!\n", __FUNCTION__);
        g_ptDisplayHandle = NULL;
        goto RETURN;
    }

    //! get sram size
    unsigned pdwL0P0Size, pdwL0P1Size, pdwL0P2Size, pdwL1P0Size, pdwL1P1Size, pdwL1P2Size, pdwL1P3Size, pdwL2P0Size, pdwL2P1Size, pdwL2P2Size, pdwL2P3Size, pdwL3P0Size;
    ret = VMF_VDISP_Get_SramSize(g_ptDisplayHandle,
                                 &pdwL0P0Size, &pdwL0P1Size, &pdwL0P2Size,
                                 &pdwL1P0Size, &pdwL1P1Size, &pdwL1P2Size, &pdwL1P3Size,
                                 &pdwL2P0Size, &pdwL2P1Size, &pdwL2P2Size, &pdwL2P3Size,
                                 &pdwL3P0Size);
    if (ret == 0) {
        print_logs(LL_INFO, true, "[%s] Get sram size success. L0: [%u, %u, %u], L1: [%u, %u, %u, %u], L2: [%u, %u, %u, %u], L3: [%u]\n",
                   __FUNCTION__,
                   pdwL0P0Size, pdwL0P1Size, pdwL0P2Size, pdwL1P0Size, pdwL1P1Size, pdwL1P2Size, pdwL1P3Size,
                   pdwL2P0Size, pdwL2P1Size, pdwL2P2Size,
                   pdwL2P3Size, pdwL3P0Size);
    } else {
        print_logs(LL_ERROR, true, "[%s] Get sram size fail (%d) !!!\n", __FUNCTION__, ret);
    }

    RETURN:
    print_logs(LL_INFO, true, "[%s] ==========================================\n", __FUNCTION__);
    return g_ptDisplayHandle;
}


/**
 * Release video display (VOC)
 *
 * @param g_ptDisplayHandle
 *
 * @return 0: Succeeded.
 *         Negative integer: Failed.
 */
int release_video_display(VMF_VDISP_HANDLE_T* g_ptDisplayHandle) {
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "[%s] =====>   Release video display   <=====\n", __FUNCTION__);
    int ret = -1;

    if (g_ptDisplayHandle) {
        ret = VMF_VDISP_Release(g_ptDisplayHandle);
        if (ret == 0) {
            print_logs(LL_SUCCESS, true, "[%s] Release video display [VMF_VDISP_Release] succeeded.\n", __FUNCTION__);
        } else {
            print_logs(LL_ERROR, true, "[%s] Release video display [VMF_VDISP_Release] failed (%d) !!!\n", __FUNCTION__, ret);
        }
    } else print_logs(LL_ERROR, true, "[%s] g_ptDisplayHandle is null.\n", __FUNCTION__);

    print_logs(LL_INFO, true, "[%s] =======================================\n", __FUNCTION__);
    return ret;
}

/**
 * Stop PIP 1
 *
 * @param g_ptDisplayHandle
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int stop_pip_1(VMF_VDISP_HANDLE_T* g_ptDisplayHandle) {
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "[%s] =====>   Stop pip 1   <=====\n", __FUNCTION__);
    int ret = -1;

    if (g_ptDisplayHandle) {
        ret = VMF_VDISP_PIP_Stop(g_ptDisplayHandle);
        if (ret == 0) {
            print_logs(LL_SUCCESS, true, "[%s] Stop pip 1 [VMF_VDISP_PIP_Stop] succeeded.\n", __FUNCTION__);
        } else {
            print_logs(LL_ERROR, true, "[%s] Stop pip 1 [VMF_VDISP_PIP_Stop] failed (%d) !!!\n", __FUNCTION__, ret);
        }
    } else print_logs(LL_ERROR, true, "[%s] g_ptDisplayHandle is null.\n", __FUNCTION__);

    print_logs(LL_INFO, true, "[%s] ============================\n");
    return ret;
}

/**
 * Stop PIP 2
 *
 * @param g_ptDisplayHandle
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int stop_pip_2(VMF_VDISP_HANDLE_T* g_ptDisplayHandle) {
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "[%s] =====>   Stop pip 2   <=====\n", __FUNCTION__);
    int ret = -1;

    if (g_ptDisplayHandle) {
        ret = VMF_VDISP_PIP2_Stop(g_ptDisplayHandle);
        if (ret == 0) {
            print_logs(LL_SUCCESS, true, "[%s] Stop pip 2 [VMF_VDISP_PIP2_Stop] succeeded.\n", __FUNCTION__);
        } else {
            print_logs(LL_ERROR, true, "[%s] Stop pip 2 [VMF_VDISP_PIP2_Stop] failed (%d) !!!\n", __FUNCTION__, ret);
        }
    } else print_logs(LL_ERROR, true, "[%s] g_ptDisplayHandle is null.\n", __FUNCTION__);

    print_logs(LL_INFO, true, "[%s] ============================\n");
    return ret;
}