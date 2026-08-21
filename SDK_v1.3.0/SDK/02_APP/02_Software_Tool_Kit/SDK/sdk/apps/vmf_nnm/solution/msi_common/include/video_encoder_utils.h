//
// Created by meimei on 2025/11/25.
//

#ifndef SDK_VIDEO_ENCODER_UTILS_H
#define SDK_VIDEO_ENCODER_UTILS_H

#include <video_bind.h>
#include <video_encoder.h>
#include <video_encoder_output_srb.h>
#include <video_encoder_output_scm.h>

/****************************************************/
/**           Video Encoder Information            **/
/****************************************************/
typedef struct {
    VMF_VENC_CODEC_TYPE eCodecType;
    unsigned int dwWidth;
    unsigned int dwHeight;
    unsigned int dwBitrate;
    float fFps;
    unsigned int dwGop;
    unsigned int dwQp;
    unsigned int dwMinIQp;
    unsigned int dwMaxIQp;
    unsigned int dwMinPQp;
    unsigned int dwMaxPQp;
    unsigned int dwKeepRatio;
    unsigned int dwEncodeBufferSize;
    unsigned int dwEncodeBufferAmount;
} VIDEO_ENCODER_INFO_T;

/****************************************************/
/**                Video Encoder                   **/
/****************************************************/
typedef struct {
    // information
    VIDEO_ENCODER_INFO_T videoEncoderInfo;

    // encoder pin
    char vencPin[32];

    // encoder
    VMF_VENC_HANDLE_T *ptHandle;
    VMF_VENC_OUT_SRB_T *ptSRB;
    VMF_VENC_OUT_SCM_T *ptSCM;
    unsigned int dwAliveCount;
} VIDEO_ENCODER_T;

/**
 * Initialize video encoder
 *
 * @param stream
 * @param ptVencOutputSRB
 * @param ptBind
 *
 * @return [VMF_VENC_HANDLE_T*]
 */
VMF_VENC_HANDLE_T* init_video_encoder(VIDEO_ENCODER_INFO_T stream, VMF_VENC_OUT_SRB_T* ptVencOutputSRB, VMF_BIND_CONTEXT_T* ptBind);

/**
 * Release video encoder
 *
 * @param ptVencHandle
 * @param pptVencOutputSRB
 */
void release_video_encoder(VMF_VENC_HANDLE_T* ptVencHandle, VMF_VENC_OUT_SRB_T** pptVencOutputSRB);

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
int init_output_srb(const char* pcName, unsigned int bufNumber, unsigned int bufSize, VMF_VENC_OUT_SRB_T** pptVencOutputSRB);

#endif //SDK_VIDEO_ENCODER_UTILS_H
