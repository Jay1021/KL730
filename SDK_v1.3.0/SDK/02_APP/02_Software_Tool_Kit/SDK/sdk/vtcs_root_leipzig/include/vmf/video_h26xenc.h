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
#ifndef VIDEO_H26XENC_H
#define VIDEO_H26XENC_H

#ifdef __cplusplus
extern "C" {
#endif

#include <video_buf.h>

typedef enum
{
    VMF_CODEC_RESERVED_H26XE_MIN,
    VMF_CODEC_H26XE_RESTART,
    VMF_CODEC_H26XE_FORCE_INTRA,
    VMF_CODEC_H26XE_CHANGE_INTRA_INTERVAL,
    VMF_CODEC_H26XE_CHANGE_FRAME_RATE,
    VMF_CODEC_H26XE_CHANGE_BITRATE,
    VMF_CODEC_H26XE_SUBFRAMESYNC,
    VMF_CODEC_RESERVED_H26XE,

    VMF_CODEC_H26XE_GET_HEADER_INFO,
    VMF_CODEC_H26XE_GET_ENC_SIZE, //! adwData[0]: width, adwData[1]: height
    VMF_CODEC_RESERVED_H26XE_MAX,
} VMF_CODEC_OPTION_FLAG_T;

/*
 * The type of codec
 */
typedef enum {
    //! H264
    VMF_CODEC_ENC_AVC,
    //! H265
    VMF_CODEC_ENC_HEVC,
} VMF_CODEC_TYPE;

/* ! Encode profile enumeration */
typedef enum
{
    //! H264
    VMF_H264ENC_PROFILE_BASE = 1,
    VMF_H264ENC_PROFILE_MAIN = 2,
    VMF_H264ENC_PROFILE_HIGH = 4,
    //! H265
    VMF_H265ENC_PROFILE_MAIN = 1,
} VMF_CODEC_H26XENC_PROFILE;

typedef struct
{
    VMF_CODEC_OPTION_FLAG_T eOptionFlag;
    unsigned long adwData[3];
} VMF_CODEC_OPTION_T;

typedef struct
{
    unsigned int dwPosX; //! The x position of input frame for cropping. This value would be aligned to the codec restriction.
    unsigned int dwPosY; //! The y position of input frame for cropping. This value would be aligned to the codec restriction.
} VMF_CODEC_POSITION_T;

typedef struct
{
    unsigned char* pbySps;
    unsigned char* pbyPps;
    unsigned char* pbyVps;
    unsigned int dwSpsSize;
    unsigned int dwPpsSize;
    unsigned int dwVpsSize;
} VMF_CODEC_NAL_PARAM_SETS_T;

typedef struct
{
    unsigned int bEnable;       //! Roi switch on window number
    unsigned int dwIndex;       //! H.264/H.265: 0~9
    unsigned int dwStartX;      //! Note: H.264 grid unit 16x16, H.265 64x64
    unsigned int dwStartY;
    unsigned int dwEndX;
    unsigned int dwEndY;
    unsigned int dwQp;          //! 0~51
} VMF_CODEC_ROI_WINDOW_T;

/*
 * A data structure for h26x encoder config
 */
typedef struct
{
    //! profile
    VMF_CODEC_H26XENC_PROFILE eProfile;
    
    //! quantization parameter
    unsigned int dwQp; 

    //! bitrate control.  0 -> no bitrate constraint. 0 -> VBR, others -> CBR
    unsigned int dwBitrate; 

    //! input frame rate, it is used for bitrate control
    float fFps; 

    //! group of pictures
    unsigned int dwGop; 

    //! minimum quantization parameter for bitrate control on I frame.
    unsigned int dwMinIQp;  

    //! maximum quantization parameter for bitrate control on I frame.
    unsigned int dwMaxIQp;  

    //! minimum quantization parameter for bitrate control on P frame.
    unsigned int dwMinPQp;  

    //! maximum quantization parameter for bitrate control on P frame.
    unsigned int dwMaxPQp;

    //! I frame type  0: Non-IRAP 1: CRA 2: IDR 
    unsigned int dwDecodingRefreshType;
} VMF_H26XENC_CONFIG_T;

/*
 * A data structure for h26x state
 */
typedef struct
{
    //! A structure for frame info
    VMF_VENC_INPUT_INFO_T* ptInputInfo;

    //! A structure for encode buffer info
    VMF_VENC_OUTPUT_INFO_T* ptOutputInfo;

    //! A data for encode bytes
    unsigned int dwEncBytes;

    //! Is key frame or not
    unsigned int bIDR;
} VMF_H26XENC_STATE_T;

typedef struct
{
    VMF_CODEC_TYPE eCodec;    //! Assign the codec type
    unsigned int dwEncWidth;  //! The width of encoded frame. Please make sure that input frame width is greater than or equal to encoding frame width.
    unsigned int dwEncHeight; //! The height of encoded frame.
    unsigned int dwSrcWidth;  //! The width of input frame.
    unsigned int dwSrcHeight; //! The width of input frame.
    unsigned int dwSrcStride; //! The stride of input luma frame. This value would be aligned to the codec restriction and it is larger or equal that input Luma frame width.
    unsigned int dwSrcChromaStride; //! The stride of input chroma frame. This value would be aligned to the codec restriction and it is greater than or equal to input Chroma frame width.
    unsigned int dwCropX; //! The x position of input frame for cropping. This value would be aligned to the codec restriction.
    unsigned int dwCropY; //! The y position of input frame for cropping. This value would be aligned to the codec restriction.
    unsigned int dwCompressionRatio; //! Compression for input YUV frames. 0: no compression, 1: compression
    unsigned int bSubFrameSyncEn;
} VMF_CODEC_INITOPT_T;

typedef struct vmf_h26xenc_handle_t VMF_H26XENC_HANDLE_T;

/**
 * @brief Function to initialize H26x encoder
 *
 * @param[in] opt The H26x encoder's initializing option.
 * @param[in] config The H26x encoder's configuration.
 * @return The handle of H26x encoder.
 */
VMF_H26XENC_HANDLE_T* VMF_H26xEnc_Init(const VMF_CODEC_INITOPT_T* ptOpt, const VMF_H26XENC_CONFIG_T* ptConfig);

/**
 * @brief Function to release H26x encoder
 *
 * @param[in] ptHandle The handle of H26x encoder.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_H26xEnc_Release(VMF_H26XENC_HANDLE_T* ptHandle);

/**
 * @brief Change the internal object parameters or options.
 * @param[in] ptHandle The handle of H26x encoder.
 * @param[in] option the vmf_codec_option_t structure.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_H26xEnc_SetOptions(VMF_H26XENC_HANDLE_T* ptHandle, VMF_CODEC_OPTION_T* ptOption);

/**
 * @brief Change the position of cropping area.
 * @param[in] ptHandle The handle of H26x encoder.
 * @param[in] option the vmf_codec_position_t structure.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_H26xEnc_SetPosition(VMF_H26XENC_HANDLE_T* ptHandle, const VMF_CODEC_POSITION_T* ptPosition);

/**
 * @brief Function to encode H26x bitstream (blocking)
 *
 * @param[in] ptHandle The handle of H26x encoder.
 * @return Success: 0  Fail: negative integer.
 */
unsigned int VMF_H26xEnc_ProcessOneFrame(VMF_H26XENC_HANDLE_T* ptHandle);

/**
 * @brief Function to encode H26x bitstream (non-blocking)
 *
 * @param[in] ptHandle The handle of H26x encoder.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_H26xEnc_StartOneFrame(VMF_H26XENC_HANDLE_T* ptHandle);

/**
 * @brief Wait for the StartOneFrame function completion.
 *
 * @param[in] ptHandle The handle of H26x encoder.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_H26xEnc_WaitOneFrame(VMF_H26XENC_HANDLE_T* ptHandle);

/**
 * @brief Get the reference of custom map.
 *
 * @param[in] ptHandle The handle of H26x encoder.
 * @return Success: The pointer of custom map  Fail: NULL.
 */
unsigned char* VMF_H26xEnc_GetCustomMap(VMF_H26XENC_HANDLE_T* ptHandle);

/**
 * @brief Get the reference of vmf_h26xenc_state_t structure.
 *
 * @param[in] ptHandle The handle of H26x encoder.
 * @return Success: The pointer of vmf_h26xenc_state_t structure  Fail: NULL.
 */
VMF_H26XENC_STATE_T* VMF_H26xEnc_GetState(VMF_H26XENC_HANDLE_T* ptHandle);

/**
 * @brief Get the codec type of handler.
 *
 * @param[in] ptHandle The handle of H26x encoder.
 * @return Success: The codec type  Fail: -1.
 */
VMF_CODEC_TYPE VMF_H26xEnc_GetCodec(VMF_H26XENC_HANDLE_T* ptHandle);
    
/**
 * @brief Set ROI windows.
 *
 * @param[in] ptHandle The handle of H26x encoder.
 * @param[in] ptWindow ROI windows information.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_H26xEnc_ROI_SetWindow(VMF_H26XENC_HANDLE_T* ptHandle, const VMF_CODEC_ROI_WINDOW_T* ptWindow);

/**
 * @brief Function to configure H26x encoder
 *
 * @param[in] ptHandle The handle of H26x encoder.
 * @oaram[in] config The H26x encoder's configuration.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_H26xEnc_Config(VMF_H26XENC_HANDLE_T* ptHandle, const VMF_H26XENC_CONFIG_T* ptConfig);

#ifdef __cplusplus
}
#endif

#endif
