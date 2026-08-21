//
// Created by meimei on 2025/11/27.
//

#include <string.h>

#include "include/isp_utils.h"
#include "log/include/log.h"

#include "video_source.h"
#include "mem_broker.h"
#include "video_isp_process.h"
#include "frame_info.h"


/**
 * Set ISP rotation
 *
 * @param vsrcHandle
 * @param rotateType
 *
 * @return  0: Success
 *         -1: Fail
 */
int set_isp_rotation(VMF_VSRC_HANDLE_T* vsrcHandle, VMF_FEC_ROTATE_TYPE rotateType) {
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "=====>   Set ISP rotation   <=====\n");
    int ret = 0;

    VMF_ISP_OPTION_T tIspOption;
    memset(&tIspOption, 0, sizeof(VMF_ISP_OPTION_T));
    tIspOption.option_flag = ISP_OPTION_GEOMETRIC_TRANSFORM_RENDER_ROTATION_SETTINGS;
    tIspOption.adwData[0] = rotateType;

    ret = VMF_VSRC_ConfigISP(vsrcHandle, 0, 0, &tIspOption);
    if (ret == 0) {
        print_logs(LL_SUCCESS, true, "[%s] Set video source isp config [VMF_VSRC_ConfigISP] succeeded.\n", __FUNCTION__);
    } else {
        print_logs(LL_ERROR, true, "[%s] Set video source isp config [VMF_VSRC_ConfigISP] failed (%d)!!!\n", __FUNCTION__, ret);
    }

    print_logs(LL_INFO, true, "==================================\n");
    return ret;

}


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
static void* pIspPrivacyBuffer = NULL;
int draw_isp_privacy_mask_box(VMF_VSRC_HANDLE_T* g_ptVsrcHandle, int enable, int sourceWidth, int sourceHeight,
                              int boxStartX, int boxStartY, int boxWidth, int boxHeight) {
    int ret = 0;
    int ispPrivacyMaskFirstSet = 0;
    VMF_ISP_OPTION_T ispOption;
    VMF_ISP_PM_CONFIG_T ispPmConfig;
    memset(&ispOption, 0, sizeof(VMF_ISP_OPTION_T));
    memset(&ispPmConfig, 0, sizeof(VMF_ISP_PM_CONFIG_T));

    ispOption.option_flag = ISP_OPTION_PRIVACY_MASK_SETTINGS;
    ispOption.adwData[0] = (unsigned long) &ispPmConfig;

    unsigned int dwPmMapStride = 0;
    unsigned int dwPmMaskSize = 0;
    unsigned int dwInWidth = (unsigned int) sourceWidth;
    unsigned int dwInHeight = (unsigned int) sourceHeight;
    unsigned int startX = (unsigned int) boxStartX;
    unsigned int startY = (unsigned int) boxStartY;
    unsigned int width = (unsigned int) boxWidth;
    unsigned int height = (unsigned int) boxHeight;

    ispPmConfig.bEnable = enable;
    ispPmConfig.abyColorYUV[0] = 75;
    ispPmConfig.abyColorYUV[1] = 37;
    ispPmConfig.abyColorYUV[2] = 66;

    dwPmMapStride = (dwInWidth + 15) >> 4;	        //2*2 block use 1bit represetation, and minimum byte unit
    dwPmMapStride = (dwPmMapStride + 15) & (~15);	//ISP PM need align to 16
    dwPmMaskSize = dwPmMapStride * (dwInHeight >> 1);

    if (pIspPrivacyBuffer == NULL) {
        pIspPrivacyBuffer = MemBroker_GetMemory(sizeof(unsigned char)*dwPmMaskSize, VMF_ALIGN_TYPE_DEFAULT);
        if (!pIspPrivacyBuffer) {
            print_logs(LL_ERROR, true, "ISP privacy buffer get memory failed.\n");
            ret = -1;
            goto RETURN;
        }
        memset(pIspPrivacyBuffer, 0, dwPmMaskSize);
        ispPrivacyMaskFirstSet = 1;
    }

    ispPmConfig.dwMaskStride = dwPmMapStride;
    ispPmConfig.bMainMaskDisable = 0;
    ispPmConfig.bResizeMaskDisable = 1;
    ispPmConfig.pMaskBuffer = (unsigned char *)pIspPrivacyBuffer;


    if (startX + width >= dwInWidth)
        width = dwInWidth - startX -1;
    if (startY + height >= dwInHeight)
        height = dwInHeight - startY -1;

    unsigned int dwPmx = startX >> 1;
    unsigned int dwPmxE = (startX + width) >> 1;
    unsigned int dwPmxByte = dwPmx / 8;
    unsigned int dwPmxEByte = dwPmxE / 8;
    unsigned int dwPmy = startY >> 1;
    unsigned int dwPmyE = (startY + height) >> 1;
    unsigned char ucLineS = 0x00, ucLineE = 0x00, ucLineM = 0x00;
    if (enable) {
        ucLineS = 0x03;
        ucLineE = 0xC0;
        ucLineM = 0xFF;
    }

    unsigned char *pcTmpMaskBuffer = NULL;
    // upper line
    pcTmpMaskBuffer = (unsigned char*)(ispPmConfig.pMaskBuffer + ispPmConfig.dwMaskStride * dwPmy);
    if ( pcTmpMaskBuffer != NULL ) {
        memset(pcTmpMaskBuffer + dwPmxByte, ucLineM, dwPmxEByte - dwPmxByte + 1);
        MemBroker_CacheCopyBack(pcTmpMaskBuffer + dwPmxByte, dwPmxEByte - dwPmxByte + 1);
    }
    pcTmpMaskBuffer = (unsigned char*)(ispPmConfig.pMaskBuffer + ispPmConfig.dwMaskStride * (dwPmy + 1));
    if ( pcTmpMaskBuffer != NULL ) {
        memset(pcTmpMaskBuffer + dwPmxByte, ucLineM, dwPmxEByte - dwPmxByte + 1);
        MemBroker_CacheCopyBack(pcTmpMaskBuffer + dwPmxByte, dwPmxEByte - dwPmxByte + 1);
    }

    // lower line
    pcTmpMaskBuffer = (unsigned char*)(ispPmConfig.pMaskBuffer + ispPmConfig.dwMaskStride * dwPmyE);
    if ( pcTmpMaskBuffer != NULL ) {
        memset(pcTmpMaskBuffer + dwPmxByte, ucLineM, dwPmxEByte - dwPmxByte + 1);
        MemBroker_CacheCopyBack(pcTmpMaskBuffer + dwPmxByte, dwPmxEByte - dwPmxByte + 1);
    }
    pcTmpMaskBuffer = (unsigned char*)(ispPmConfig.pMaskBuffer + ispPmConfig.dwMaskStride * (dwPmyE - 1));
    if ( pcTmpMaskBuffer != NULL ) {
        memset(pcTmpMaskBuffer + dwPmxByte, ucLineM, dwPmxEByte - dwPmxByte + 1);
        MemBroker_CacheCopyBack(pcTmpMaskBuffer + dwPmxByte, dwPmxEByte - dwPmxByte + 1);
    }

    // edge
    for (unsigned int i = dwPmy + 1; i <= dwPmyE - 1 ;i++) {
        pcTmpMaskBuffer = (unsigned char*)(ispPmConfig.pMaskBuffer + ispPmConfig.dwMaskStride * i);
        if (enable == 1) {
            pcTmpMaskBuffer[dwPmxByte] |= ucLineS;
            pcTmpMaskBuffer[dwPmxEByte] |= ucLineE;
        } else {
            pcTmpMaskBuffer[dwPmxByte] = ucLineS;
            pcTmpMaskBuffer[dwPmxEByte] = ucLineE;
        }
    }

    if (ispPrivacyMaskFirstSet) {
        ret = VMF_VSRC_ConfigISP(g_ptVsrcHandle,
                                 0,
                                 0,
                                 &ispOption);
        if (ret != 0) {
            print_logs(LL_ERROR, true, "Draw isp privacy mask failed (%d).\n", ret);
        }
    } else {
        MemBroker_CacheCopyBack(pIspPrivacyBuffer, sizeof(unsigned char) * dwPmMaskSize);
    }

    RETURN:
    return ret;
}

/**
 * Release ISP privacy mask buffer
 */
void release_isp_privacy_mask_buffer() {
    MemBroker_FreeMemory(pIspPrivacyBuffer);
    pIspPrivacyBuffer = NULL;
}

/**
 * Initialize ISP rotate
 *
 * @param inputWidth
 * @param inputHeight
 * @param rotateMode
 *
 * @return [VMF_ISP_HANDLE_T*]
 */
VMF_ISP_HANDLE_T* init_isp_rotate(int inputWidth, int inputHeight, int rotateMode) {
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "[%s] =====>   Initialize ISP Rotate   <=====\n", __FUNCTION__);
    print_logs(LL_INFO, true, "[%s] Input size width: %d, height: %d\n", __FUNCTION__, inputWidth, inputHeight);
    print_logs(LL_INFO, true, "[%s] Rotate mode: %d\n", __FUNCTION__, rotateMode);

    VMF_ISP_HANDLE_T* ispHandle = NULL;
    VMF_ISP_INITOPT_T ispInitOpt;
    VMF_ISP_OPTION_T ispOption;

    memset(&ispInitOpt, 0, sizeof(VMF_ISP_INITOPT_T));
    memset(&ispOption, 0, sizeof(VMF_ISP_OPTION_T));

    //! ISP initialize option
    // source
    ispInitOpt.dwSrcWidth = inputWidth;
    ispInitOpt.dwSrcHeight = inputHeight;
    ispInitOpt.dwSrcStride = inputWidth;
    ispInitOpt.dwSrcType = 0;

    // destination
    ispInitOpt.dwDstWidth = inputHeight;
    ispInitOpt.dwDstHeight = inputWidth;
    ispInitOpt.dwDstStride = inputHeight;
    ispInitOpt.dwDstType = 0;

    ispInitOpt.pszParamsDir = "./Resource/ISP/0/";
    ispInitOpt.dwMaxSubview = 1;

    // initialize isp handle
    ispHandle = VMF_ISP_Init(&ispInitOpt);
    if (ispHandle) {
        print_logs(LL_SUCCESS, true, "[%s] Initialize ISP handle [VMF_ISP_Init] succeeded.\n", __FUNCTION__);
    } else {
        print_logs(LL_ERROR, true, "[%s] Initialize ISP handle [VMF_ISP_Init] failed!!!\n", __FUNCTION__);
        goto RETURN;;
    }

    // Rotate previous GTR
    ispOption.option_flag = ISP_OPTION_GEOMETRIC_TRANSFORM_RENDER_ROTATION_SETTINGS;
    ispOption.adwData[0] = rotateMode;
    int ret = VMF_ISP_SetOption(ispHandle, &ispOption);
    if (ret == 0) {
        print_logs(LL_SUCCESS, true, "[%s] ISP set option [VMF_ISP_SetOption] succeeded.\n", __FUNCTION__);
    } else {
        print_logs(LL_ERROR, true, "[%s] ISP set option [VMF_ISP_SetOption] failed (%d) !!!\n", __FUNCTION__, ret);
    }

    RETURN:
    print_logs(LL_INFO, true, "[%s] =======================================\n", __FUNCTION__);
    return ispHandle;
}

/**
 * Release ISP rotate
 *
 * @return  0: Success
 *         -1: Fail
 */
int release_isp_rotate(VMF_ISP_HANDLE_T* ispHandle) {
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "[%s] =====>   Release ISP Rotate   <=====\n", __FUNCTION__);
    int ret = -1;

    if (ispHandle) {
        ret = VMF_ISP_Release(ispHandle);
        if (ret == 0) print_logs(LL_SUCCESS, true, "[%s] Release ISP handle [VMF_ISP_Release] succeeded.\n", __FUNCTION__);
        else print_logs(LL_ERROR, true, "[%s] Release ISP handle [VMF_ISP_Release] failed (%d) !!!\n", __FUNCTION__, ret);
    }

    print_logs(LL_INFO, true, "[%s] ====================================\n", __FUNCTION__);
    return ret;
}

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
               void* dst, void* dstPhy) {
    int ret = 0;
    int srcStride = srcWidth;
    int dstWidth = srcHeight, dstHeight = srcWidth, dstStride = srcHeight;

    VMF_ISP_STATES_T ispStates;
    memset(&ispStates, 0, sizeof(VMF_ISP_STATES_T));

    //! ISP state
    // source
    ispStates.tInputBuf.eVideoFormat = VMF_FRAME_FORMAT_NORMAL_YUV420;
    ispStates.tInputBuf.dwWidth = srcWidth;
    ispStates.tInputBuf.dwHeight = srcHeight;
    ispStates.tInputBuf.adwStride[0] = srcStride;
    ispStates.tInputBuf.adwStride[1] = ispStates.tInputBuf.adwStride[2] = srcStride>>1;
    ispStates.tInputBuf.adwHWInfo[0] = ispStates.tInputBuf.adwHWInfo[1] = ispStates.tInputBuf.adwHWInfo[2] = 0;

    // destination
    ispStates.tOuputMainBuf.eVideoFormat = VMF_FRAME_FORMAT_NORMAL_YUV420;
    ispStates.tOuputMainBuf.dwWidth = dstWidth;
    ispStates.tOuputMainBuf.dwHeight = dstHeight;
    ispStates.tOuputMainBuf.adwStride[0] = dstStride;
    ispStates.tOuputMainBuf.adwStride[1] = ispStates.tOuputMainBuf.adwStride[2] = dstStride>>1;
    ispStates.tOuputMainBuf.adwHWInfo[0] = ispStates.tOuputMainBuf.adwHWInfo[1] = ispStates.tOuputMainBuf.adwHWInfo[2] = 0;

    //! set data
    // source
    ispStates.tInputBuf.apbyVirtAddr[0] = src;
    ispStates.tInputBuf.apbyVirtAddr[1] = src + srcStride * srcHeight;
    ispStates.tInputBuf.apbyVirtAddr[2] = src + srcStride * srcHeight + srcStride * srcHeight / 4;
    ispStates.tInputBuf.apbyPhysAddr[0] = srcPhy;
    ispStates.tInputBuf.apbyPhysAddr[1] = srcPhy + srcStride * srcHeight;
    ispStates.tInputBuf.apbyPhysAddr[2] = srcPhy + srcStride * srcHeight + srcStride * srcHeight / 4;

    // destination
    memcpy(dst, src, sizeof(VMF_FRAME_INFO_T));
    ispStates.tOuputMainBuf.apbyVirtAddr[0] = dst;
    ispStates.tOuputMainBuf.apbyVirtAddr[1] = dst + dstStride * dstHeight;
    ispStates.tOuputMainBuf.apbyVirtAddr[2] = dst + dstStride * dstHeight + dstStride * dstHeight / 4;
    ispStates.tOuputMainBuf.apbyPhysAddr[0] = dstPhy;
    ispStates.tOuputMainBuf.apbyPhysAddr[1] = dstPhy + dstStride * dstHeight;
    ispStates.tOuputMainBuf.apbyPhysAddr[2] = dstPhy + dstStride * dstHeight + dstStride * dstHeight / 4;

    ret = VMF_ISP_Process(ispHandle, &ispStates);
    return ret;
}