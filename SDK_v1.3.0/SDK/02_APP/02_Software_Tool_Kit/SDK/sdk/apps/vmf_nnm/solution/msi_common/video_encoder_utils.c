//
// Created by meimei on 2025/11/25.
//

#include "include/video_encoder_utils.h"
#include "log/include/log.h"

#include <video_bind.h>
#include <video_encoder.h>
#include <video_encoder_output_srb.h>
#include <video_encoder_output_scm.h>


/****************************************************************/
/**                       Video Encoder                        **/
/****************************************************************/
/**
 * Initialize video encoder
 *
 * @param stream
 * @param ptVencOutputSRB
 * @param ptBind
 *
 * @return [VMF_VENC_HANDLE_T*]
 */
VMF_VENC_HANDLE_T* init_video_encoder(VIDEO_ENCODER_INFO_T stream, VMF_VENC_OUT_SRB_T* ptVencOutputSRB, VMF_BIND_CONTEXT_T* ptBind) {
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "[%s] =====>   Initialize video encoder   <=====\n", __FUNCTION__);
    print_logs(LL_INFO, true, "[%s] Size: %d x %d\n", __FUNCTION__, stream.dwWidth, stream.dwHeight);

    VMF_VENC_HANDLE_T* ptVencHandle = NULL;
    VMF_VENC_CONFIG_T tVencConfig;
    memset(&tVencConfig, 0, sizeof(VMF_VENC_CONFIG_T));

    tVencConfig.dwEncWidth = stream.dwWidth;
    tVencConfig.dwEncHeight = stream.dwHeight;

    VMF_H4E_CONFIG_T tH4e_config = {
            VMF_H264ENC_HIGH,               // eProfile
            stream.dwQp,                    // Qp
            stream.dwBitrate,               // Bitrate
            stream.fFps,                    // Fps
            stream.dwGop,                   // Gop
            stream.dwMinIQp,                // MinIQp
            stream.dwMaxIQp,                // MaxIQp
            stream.dwMinPQp,                // MinPQp
            stream.dwMaxPQp,                // MaxPQp
            0,
    };
    VMF_H5E_CONFIG_T tH5e_config = {
            VMF_H265ENC_MAIN,               // eProfile
            stream.dwQp,                    // Qp
            stream.dwBitrate,               // Bitrate
            stream.fFps,                    // Fps
            stream.dwGop,                   // Gop
            stream.dwMinIQp,                // MinIQp
            stream.dwMaxIQp,                // MaxIQp
            stream.dwMinPQp,                // MinPQp
            stream.dwMaxPQp,                // MaxPQp
            2,                              // I frame type  0: Non-IRAP 1: CRA 2: IDR
    };
    VMF_JE_CONFIG_T tJe_config = {
            stream.dwQp,                    // Qp
            0,                              // EnableThumbnail
            0,                              // ThumbnailQp
            0,                              // JfifHdr
            stream.dwBitrate,               // Bitrate
            stream.fFps                     // Fps
    };

    switch (stream.eCodecType) {
        case VMF_VENC_CODEC_TYPE_H264:
            tVencConfig.eCodecType = VMF_VENC_CODEC_TYPE_H264;
            tVencConfig.pCodecConfig = &tH4e_config;
            break;

        case VMF_VENC_CODEC_TYPE_H265:
            tVencConfig.eCodecType = VMF_VENC_CODEC_TYPE_H265;
            tVencConfig.pCodecConfig = &tH5e_config;
            break;

        case VMF_VENC_CODEC_TYPE_MJPG:
            tVencConfig.eCodecType = VMF_VENC_CODEC_TYPE_MJPG;
            tVencConfig.pCodecConfig = &tJe_config;
            break;

        default:
            print_logs(LL_ERROR, true, "[%s] Initialize video encoder failed !!! Invalid Codec Type !!!\n", __FUNCTION__);
            return NULL;
    }

    // SRB setup config
    VMF_VENC_OUT_SRB_Setup_Config(&tVencConfig, tVencConfig.eCodecType, tVencConfig.pCodecConfig, ptVencOutputSRB);
    tVencConfig.fnSrcConnectFunc = (VMF_SRC_CONNECT_FUNC) VMF_BIND_Request;
    tVencConfig.pBind = ptBind;

    // initialize video encoder
    ptVencHandle = VMF_VENC_Init(&tVencConfig);
    if (!ptVencHandle) {
        print_logs(LL_ERROR, true, "[%s] Initialize video encoder [VMF_VENC_Init] failed !!!\n", __FUNCTION__);
        ptVencHandle = NULL;
        goto RETURN;
    } else {
        print_logs(LL_SUCCESS, true, "[%s] Initialize video encoder [VMF_VENC_Init] succeeded.\n", __FUNCTION__);
    }

    // start the video encoder engine
    int ret = VMF_VENC_ProduceStreamHdr(ptVencHandle);
    if (ret == 0) {
        print_logs(LL_SUCCESS, true, "[%s] Start video encoder engine [VMF_VENC_ProduceStreamHdr] succeeded.\n", __FUNCTION__);
    } else {
        print_logs(LL_ERROR, true, "[%s] Start video encoder engine [VMF_VENC_ProduceStreamHdr] failed (%d)!!!\n", __FUNCTION__, ret);
        ptVencHandle = NULL;
    }

    RETURN:
    print_logs(LL_INFO, true, "[%s] ==========================================\n", __FUNCTION__);
    return ptVencHandle;
}

/**
 * Release video encoder
 *
 * @param ptVencHandle
 * @param pptVencOutputSRB
 */
void release_video_encoder(VMF_VENC_HANDLE_T* ptVencHandle, VMF_VENC_OUT_SRB_T** pptVencOutputSRB) {
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "[%s] =====>   Release video encoder   <=====\n", __FUNCTION__);

    int ret = VMF_VENC_Release(ptVencHandle);
    if (ret == 0) print_logs(LL_INFO, true, "[%s] Release video encoder [VMF_VENC_Release] succeeded.\n", __FUNCTION__);
    else print_logs(LL_INFO, true, "[%s] Release video encoder [VMF_VENC_Release] failed (%d).\n", __FUNCTION__, ret);

    ret = VMF_VENC_OUT_SRB_Release(pptVencOutputSRB);
    if (ret == 0) print_logs(LL_INFO, true, "[%s] Release video encoder output SRB [VMF_VENC_OUT_SRB_Release] succeeded.\n", __FUNCTION__);
    else print_logs(LL_INFO, true, "[%s] Release video encoder output SRB [VMF_VENC_OUT_SRB_Release] failed (%d).\n", __FUNCTION__, ret);

    print_logs(LL_INFO, true, "[%s] =======================================\n", __FUNCTION__);
}


/****************************************************************/
/**                        Output SRB                          **/
/****************************************************************/
/**
 * Initialize output SRB (Synchronous Ring Buffer)
 *
 * @param pcName
 * @param bufNumber
 * @param bufSize
 * @param pptVencOutputSRB
 *
  * @return [int]  0: Success
  *               -1: Fail
 */
int init_output_srb(const char* pcName, unsigned int bufNumber, unsigned int bufSize, VMF_VENC_OUT_SRB_T** pptVencOutputSRB) {
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "[%s] =====>   Initialize output SRB   <=====\n", __FUNCTION__);
    print_logs(LL_INFO, true, "[%s] Name: %s\n", __FUNCTION__, pcName);
    print_logs(LL_INFO, true, "[%s] Buffer number: %d\n", __FUNCTION__, bufNumber);
    print_logs(LL_INFO, true, "[%s] Buffer size: %d\n", __FUNCTION__, bufSize);

    VMF_VENC_OUT_SRB_INITOPT_T tSrbInitOpt;
    memset(&tSrbInitOpt, 0, sizeof(VMF_VENC_OUT_SRB_INITOPT_T));

    tSrbInitOpt.pszSrbName = pcName;
    tSrbInitOpt.dwSrbNum  = bufNumber;
    tSrbInitOpt.dwSrbSize = bufSize;

    int ret = VMF_VENC_OUT_SRB_Init(pptVencOutputSRB, &tSrbInitOpt);
    if (ret == 0) {
        print_logs(LL_SUCCESS, true, "[%s] Initialize output SRB [VMF_VENC_OUT_SRB_Init] succeeded.\n", __FUNCTION__);
    } else {
        print_logs(LL_ERROR, true, "[%s] Initialize output SRB [VMF_VENC_OUT_SRB_Init] failed (%d)!!!\n", __FUNCTION__, ret);
    }

    print_logs(LL_INFO, true, "[%s] =======================================\n", __FUNCTION__);
    return ret;
}