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
#ifndef VIDEO_ENCODER_H
#define VIDEO_ENCODER_H

#include <vector_dma.h>
#include <source_connect.h>
#include <config_osd.h>
#include <enc_head.h>
#include <text_render.h>

#ifdef __cplusplus
extern "C" {
#endif

#define VMF_H26XENC_MIN_QP 			0
#define VMF_H26XENC_MAX_QP 			51

/*
 * An enumeration for Codecs type in VMF video encoder
 */
typedef enum
{
	VMF_VENC_CODEC_TYPE_H264,     //! H.264 Codec
	VMF_VENC_CODEC_TYPE_H265,     //! H.265 Codec
	VMF_VENC_CODEC_TYPE_MJPG,     //! MJPG Codec
	VMF_VENC_CODEC_TYPE_NONE = 9, //! No codec 
} VMF_VENC_CODEC_TYPE;

/*
 * An enumeration for Process mode in VMF video encoder
 */
typedef enum
{
	VMF_VENC_ONE_FRAME,
	VMF_VENC_START_WAIT,
	VMF_VENC_SLICE,
} VMF_VENC_MODE;

/*
 * An enumeration for H26x encode profile
 */
typedef enum
{
    //! H264
    VMF_H264ENC_BASE = 1,
    VMF_H264ENC_MAIN = 2,
    VMF_H264ENC_HIGH = 4,
    //! H265
    VMF_H265ENC_MAIN = 1,
} VMF_H26XENC_PROFILE;

/*
 * A structure for H.264 config
 */
typedef struct
{
    //! Profile
	VMF_H26XENC_PROFILE eProfile;
        
	//! Quantization parameter
	unsigned int dwQp;

	//! Bitrate control. 0 -> no bitrate constraint. 0 -> VBR, others -> CBR
	unsigned int dwBitrate;

	//! Frame rate
	float fFps;

	//! Group of pictures
	unsigned int dwGop;

	//! Minimum I quantization parameter
	unsigned int dwMinIQp;

	//! Maximum I quantization parameter
	unsigned int dwMaxIQp;

    //! Minimum P quantization parameter
	unsigned int dwMinPQp;

	//! Maximum P quantization parameter
	unsigned int dwMaxPQp;

    unsigned int reserved;
} VMF_H4E_CONFIG_T;


/*
 * A structure for H.265 config
 */
typedef struct
{
    //! Profile
	VMF_H26XENC_PROFILE eProfile;
        
	//! Quantization parameter
	unsigned int dwQp;

	//! Bitrate control. 0 -> no bitrate constraint. 0 -> VBR, others -> CBR
	unsigned int dwBitrate;

	//! Frame rate
    float fFps;

	//! Group of pictures
	unsigned int dwGop;

	//! Minimum I quantization parameter
	unsigned int dwMinIQp;

	//! Maximum I quantization parameter
	unsigned int dwMaxIQp;

  	//! Minimum P quantization parameter
	unsigned int dwMinPQp;

	//! Maximum P quantization parameter
	unsigned int dwMaxPQp;
    
    //! I frame type  0: Non-IRAP 1: CRA 2: IDR 
    unsigned int dwDecodingRefreshType;
} VMF_H5E_CONFIG_T;

/*
 * A structure for MJPG config
 */
typedef struct
{
	//! Quantization parameter. value: 0~200, 0~100 for better quality
	unsigned int dwQp;

	//! Enable thumbnail or not. value: 0 - disable, 1 - enable
	unsigned int bEnableThumbnail;

	//! Quantization parameter for thumbnail. value: 0~200, 0~100 for better quality. Note: The size of thumbnail can't exceed 65535 bytes.
	unsigned int dwThumbnailQp;

	//! Enable JFIF header or not. value: 0 - disable, 1 - enable
	unsigned int bJfifHdr;

	//! Bit rate. 0 -> disable rate control. Currently, it is useless in the initialized function.
	unsigned int dwBitrate;

	//! Frame rate. It is used for rate control. 0 -> disable rate control. Currently, it is useless in the initialized function.
	float fFps;
} VMF_JE_CONFIG_T;

/*
 * A structure for VMF video encoder information
 */
typedef struct
{
	//! Encoded codec type
	VMF_VENC_CODEC_TYPE eCodecType;

	//! Encoded image width
	unsigned int dwEncWidth;

	//! Encoded image height
	unsigned int dwEncHeight;

	//! Frame rate
	float        fFps;

	//! Group of picture
	unsigned int dwGop;

	//! Bitrate
	unsigned int dwBitrate;

	//! Frame sec
	unsigned int dwSec;

	//! Frame usec
	unsigned int dwUSec;

	//! Sequence number
	unsigned int dwSeqNum;

	//! Key frame or not
	//! MJPG: always 1
	//! H.264/H.265: I-frame is 1, P-frame is 0
	unsigned int dwIsKeyFrame;

	//! Encoded video size in bytes
	unsigned int dwEncodedBytes;
} VMF_VENC_ENCODE_INFO_T;

/*
 * A structure for VMF video encoder config
 */
typedef struct
{
	//! Encoded image width
	unsigned int dwEncWidth;

	//! Encoded image height
	unsigned int dwEncHeight;

	//! On/Off to enable cropping
	unsigned int bEnableCropping;

	//! Request image width from VSRC
	unsigned int dwRequestWidth;

	//! Request image height from VSRC
	unsigned int dwRequestHeight;

	//! X-axis offset of cropping
	unsigned int dwCropStartX;

	//! Y-axis offset of cropping
	unsigned int dwCropStartY;

	//! Force reinit
	unsigned int dwReInit;

	//! Connect encoder with ifp frame
	unsigned int bConnectIfp;
    
	//! A data for disable shared osd flag
	unsigned int bDisableSharedOsd;

	//! Codec configuration
	//! Codec type: H5E / H4E / MJPG
	VMF_VENC_CODEC_TYPE eCodecType;

	//! Required argument, shall be filled in one of the following structures:
	//! VMF_H4E_CONFIG_T
	//! VMF_H5E_CONFIG_T
	//! VMF_JE_CONFIG_T
	void* pCodecConfig;

	//! If no signal, the YUV value of backscreen.
	unsigned int dwNoSignalBackGroundColorY;
	unsigned int dwNoSignalBackGroundColorU;
	unsigned int dwNoSignalBackGroundColorV;

	//! Callback function before an encoded frame is produced
	//! Please DO NOT call VMF VENC functions inside this callback or will lead to deadlocks
	int (*fnOnPreProcessCallback) (void* pUserData); 
	//! Customized user data for PreProcessCallback function
	void* pOnPreProcessCallbackUserData;

	//! Callback function to set output buffer for process one frame
	//! Please DO NOT call VMF VENC functions inside this callback or will lead to deadlocks
	int (*fnOnSetOutputCallback) (unsigned char** ppbyOutBuff, unsigned char** ppbyOutPhysBuff, unsigned int* pdwOutBuffSize, void* pUserData);
	//! Customized user data for set output buffer callback function
	void* pOnSetOutputCallbackUserData;

	//! Callback function when streaming header is produced
	//! Please DO NOT call VMF VENC functions inside this callback or will lead to deadlocks
	int (*fnOnStreamHeaderCallback) (VMF_VENC_ENCODE_INFO_T* ptEncodeInfo, void* pStreamHeader, void* pUserData);
	//! Customized user data for producing streaming header callback function
	void* pOnStreamHeaderCallbackUserData;

	//! Callback function when an encoded frame data is produced
	//! Please DO NOT call VMF VENC functions inside this callback or will lead to deadlocks
	int (*fnOnDataCallback) (VMF_VENC_ENCODE_INFO_T* ptEncodeInfo, unsigned char* pbyData, unsigned int dwDataBytes, void* pUserData);
	//! Customized user data for producing encoded frame data callback function
	void* pOnDataCallbackUserData;

	//! Callback function after an encoded frame is produced
	//! You can call VMF VENC functions in this callback to control video encoder during runtime
	int (*fnOnPostProcessCallback) (VMF_VENC_ENCODE_INFO_T* ptEncodeInfo, void* pUserData);
	//! Customized user data for producing encoded frame data callback function
	void* pOnPostProcessCallbackUserData;

	//! Callback function that requests raw video streams from video sources, mostly this is set to VMF_BIND_Request()
	VMF_SRC_CONNECT_FUNC fnSrcConnectFunc;

	//! VMF_BIND instance
	void* pBind;
    
    //! Determines whether function VMF_VENC_Config() blocks until feature configuration is done
    //! 0: non-block mode
    //! 1: block mode
    unsigned int bWaitComplete;

	//! Keep frame ratio. 0: Do not keep, 1: Keep same frame ratio of ISP mainoutput.
	//! This option is valid only on resized stream.
	unsigned int bKeepRatio;
    
	//! Select encode process mode
	//! VMF_VENC_ONE_FRAME  
	//! VMF_VENC_START_WAIT /*JPG will change to VMF_VENC_ONE_FRAME*/
	//! VMF_VENC_SLICE      /*JPG will change to VMF_VENC_ONE_FRAME*/
	VMF_VENC_MODE eProcessMode;

    //! Smart Codec Cfg path
    char* pSmartCodecCfg;
} VMF_VENC_CONFIG_T;

typedef struct VMF_VENC_HANDLE_T VMF_VENC_HANDLE_T;


#define MAX_ROI_WINDOW_INDEX		(10-1)


/*
 * A structure for ROI window config
 */
typedef struct
{
	//! 1: Enabled, 0: Disabled
	unsigned int bEnable;

	//! H.264/H.265: 0~9 (MAX_ROI_WINDOW_INDEX)
	unsigned int dwWindowIdx;

	//! X-axis of top-left pixel
	unsigned int dwStartX;

	//! Y-axis of top-left pixel
	unsigned int dwStartY;

	//! X-axis of bottom-right pixel
	unsigned int dwEndX;

	//! Y-axis of bottom-right pixel
	unsigned int dwEndY;

	//! Roi QP value
	int sdwQp;
} VMF_VENC_ROI_WINDOW_T;


#define MAX_GOP_NUM                     8


/*
 * An enurmation for codec feature
 */
typedef enum
{
	//! H.264 / H.265 feature: ROI window
	VMF_CODEC_FEATURE_ROI_WINDOW,

	//! H.264 / H.265 feature: Change Gop
	VMF_CODEC_FEATURE_GOP,

	//! H.264 / H.265 feature: Output black screen when VIC no signal
	VMF_CODEC_FEATURE_BLACK_SCREEN
} VMF_CODEC_FEATURE_FLAG_T;

/*
 * A structure for code feature config
 */
typedef struct
{
	VMF_CODEC_FEATURE_FLAG_T eFeatureFlag; //! Codec feature flag

	//! Codec feature config according to eFeatureFlag
	//! VMF_CODEC_FEATURE_PIQ -> VMF_VENC_PIQ_CONFIG_T
	//! VMF_CODEC_FEATURE_ROI_WINDOW -> VMF_VENC_ROI_WINDOW_T
	void *pData;

	//! Determines whether function VMF_VENC_ConfigFeature() blocks until feature configuration is done
	//! 0: non-block mode
	//! 1: block mode
	unsigned int bWaitComplete;
} VMF_CODEC_FEATURE_CONFIG_T;

/**
 * @brief Function to initialize VMF video encoder
 *
 * @param[in] ptConfig Video encoder configuration.
 * @return The handle of VMF video encoder.
 */
VMF_VENC_HANDLE_T* VMF_VENC_Init(const VMF_VENC_CONFIG_T* ptConfig);

/**
 * @brief Function to release VMF video encoder
 *
 * @param[in] ptHandle The handle of VMF video encoder.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VENC_Release(VMF_VENC_HANDLE_T* ptHandle);

/**
 * @brief Function to start encoding.
 *
 * @param[in] ptHandle The handle of VMF video encoder.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VENC_Start(VMF_VENC_HANDLE_T* ptHandle);

/**
 * @brief Function to stop encoding.
 *
 * @param[in] ptHandle The handle of VMF video encoder.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VENC_Stop(VMF_VENC_HANDLE_T* ptHandle);

/**
 * @brief Function to resume encoding.
 *
 * @param[in] ptHandle The handle of VMF video encoder.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VENC_Resume(VMF_VENC_HANDLE_T* ptHandle);

/**
 * @brief Function to suspend encoding.
 *
 * @param[in] ptHandle The handle of VMF video encoder.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VENC_Suspend(VMF_VENC_HANDLE_T* ptHandle);

/**
 * @brief Function to configure video encoder
 *
 * @param[in] ptHandle The handle of VMF video encoder.
 * @param[in] ptConfig Video encoder configuration.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VENC_Config(VMF_VENC_HANDLE_T* ptHandle, const VMF_VENC_CONFIG_T* ptConfig);

/**
 * @brief Force the next encoded frame to be IDR (H.264 and H.265).
 *
 * @param[in] ptHandle The handle of VMF video encoder.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VENC_SetIntra(VMF_VENC_HANDLE_T* ptHandle);

/**
 * @brief Function to produce streaming header.
 *
 * @param[in] ptHandle The handle of VMF video encoder.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VENC_ProduceStreamHdr(VMF_VENC_HANDLE_T* ptHandle);

/**
 * @brief Function to config codec feature.
 *
 * @param[in] ptHandle The handle of VMF video encoder.
 * @param[in] ptFeatureConfig Codec feature configuration.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VENC_ConfigFeature(VMF_VENC_HANDLE_T* ptHandle, VMF_CODEC_FEATURE_CONFIG_T* ptFeatureConfig);

/**
 * @brief Function to configure font of text overlay in video streaming.
 *
 * @param[in] ptHandle The handle of VMF video encoder.
 * @param[in] ptFontInfo The pointer of FONT_INFO_T.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VENC_SetFont(VMF_VENC_HANDLE_T* ptHandle, FONT_INFO_T* ptFontInfo);

/**
 * @brief Function to config overlay in video streaming.
 *
 * @param[in] ptHandle The handle of VMF video encoder.
 * @param[in] ptConfig The pointer of VMF_OVERLAY_CONFIG_T.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VENC_ConfigOverlay(VMF_VENC_HANDLE_T* ptHandle, VMF_OVERLAY_CONFIG_T* ptConfig);

/**
 * @brief Function to produce streaming header.
 *
 * @param[in] ptStream The srb streamer buffer.
 * @param[in] bWithStartCode With start code or not.
 * @return VMF_VENC_STREAM_NALS totoal nal information of streamer.
 */
VMF_VENC_STREAM_NALS VMF_VENC_GetStreamNals(uint8_t* ptStream, unsigned int bWithStartCode);


#ifdef __cplusplus
}
#endif
#endif

