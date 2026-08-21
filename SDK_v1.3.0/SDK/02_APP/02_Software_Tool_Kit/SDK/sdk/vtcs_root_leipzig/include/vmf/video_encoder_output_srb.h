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

#ifndef VIDEO_ENCODER_OUTPUT_SRB_H
#define VIDEO_ENCODER_OUTPUT_SRB_H

#include <video_encoder.h>
#include <sync_ring_buffer.h>
#include <frame_info.h>
#include <vmf_log.h>

#define VMF_VENC_OUTPUT_SRB_HEADER		256           //! SRB header size

#ifdef __cplusplus
extern "C" {
#endif

/**
 * A structure for VMF video encoder SRB output initialization.
 */
typedef struct
{
	const char    *pszSrbName;		//! string of SRB name.
	unsigned int  dwSrbNum;			//! SRB buffer number.
	unsigned int  dwSrbSize;		//! SRB buffer size, including bitstream and SRB header.
	unsigned int  bBlockMode;		//! SRB block mode.
} VMF_VENC_OUT_SRB_INITOPT_T;

/**
 * A structure for VMF video encoder SRB output.
 */
typedef struct
{
	SRB_HANDLE_T *pSRBHandle;		//! The pointer to SRB handle.
	SRB_BUFFER_T tSrbBuf;			//! SRB buffer structure.
	unsigned int dwBsBufSize;		//! Bitstream buffer size, maximun size of per encoded frame.
	unsigned int dwSeqNum;			//! Encode frame sequence number.
	unsigned int bBlockMode;		//! Encode register preprocess callback function for block mode.
    unsigned int bBsBufUsed;        //! Check bitstream buffer is used

	// For bitrate profiling
	unsigned int dwFrameCount;		//! the encode frame number on GoP interval
	unsigned int dwEncodeBytes;		//! the totoal encode byte on GoP interval
	unsigned int dwMaxEncodeBytes;	//! the max encode bytes on current bitstream
} VMF_VENC_OUT_SRB_T;

/**
 * @brief Function to release VMF video encoder SRB buffer
 * @note Have to stop VMF_VENC before VMF_VENC_OUT_SRB_Init()/VMF_VENC_OUT_SRB_Release().
 *  Have to VMF_VENC_Config() after changing the VMF_VENC_OUT_SRB_T.
 * @param[in] pptVencOutSrb The pointer of VMF_VENC_OUT_SRB_T*.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VENC_OUT_SRB_Release(VMF_VENC_OUT_SRB_T** pptVencOutSrb);

/**
 * @brief Function to init VMF video encoder SRB buffer
 * @note Have to stop VMF_VENC before VMF_VENC_OUT_SRB_Init()/VMF_VENC_OUT_SRB_Release().
 *  Have to VMF_VENC_Config() after changing the VMF_VENC_OUT_SRB_T.
 * @param[in] pptVencOutSrb The pointer of VMF_VENC_OUT_SRB_T*.
 * @param[in] ptInitOpt A pointer to the VMF_VENC_OUT_SRB_INITOPT_T structure.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VENC_OUT_SRB_Init(VMF_VENC_OUT_SRB_T** pptVencOutSrb, VMF_VENC_OUT_SRB_INITOPT_T *ptInitOpt);

/**
 * @brief Function to set header of stream.
 * @note  Set SRB streaming header by codecs
 *  The functions are set to fnOnStreamHeaderCallback in VMF_VENC_CONFIG_T, video_encoder.h
 *  It also needs a pointer to VMF_VENC_OUT_SRB_T set as pOnStreamHeaderCallbackUserData in VMF_VENC_CONFIG_T.
 * @param[in] ptEncodeInfo The pointer to VMF_VENC_ENCODE_INFO_T, passed by VMF_VENC.
 * @param[in] pStreamHeader The pointer to void, passed by VMF_VENC.
 * @param[in] pVencOutSrb The pointer to VMF_VENC_OUT_SRB_T and casted to void*, set in pOnStreamHeaderCallbackUserData of VMF_VENC_CONFIG_T and passed by VMF_VENC.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VENC_OUT_SRB_Header(VMF_VENC_ENCODE_INFO_T* ptEncodeInfo, void* pStreamHeader, void* pVencOutSrb);

/**
 * @brief Function to check whether the writer will over reader.
 *
 * @note Callback before each encoding process, set SRB buffer pointer to encoder output
 *  The functions are set to fnOnPreProcessCallback in VMF_VENC_CONFIG_T, video_encoder.h
 *  It also needs a pointer to VMF_VENC_OUT_SRB_T set as pOnPreProcessCallbackUserData in VMF_VENC_CONFIG_T.
 *
 * @param[in] pVencOutSrb The pointer to VMF_VENC_OUT_SRB_T and casted to void*,
 *            set in pOnStreamHeaderCallbackUserData of VMF_VENC_CONFIG_T and passed by VMF_VENC.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VENC_OUT_SRB_Checker(void* pVencOutSrb);


/**
 * @brief Function to set encoding stream output.
 *
 * @note Callback before each encoding process, set SRB buffer pointer to encoder output
 *  The functions are set to fnOnSetOutputCallback in VMF_VENC_CONFIG_T, video_encoder.h
 *  It also needs a pointer to VMF_VENC_OUT_SRB_T set as pOnSetOutputCallbackUserData in VMF_VENC_CONFIG_T.
 *
 * @param[in] ppbyOutBuff The pointer to unsigned char* which point to output buffer virtual address.
 * @param[in] ppbyOutPhysBuff  The pointer to unsigned char* which point to output buffer physical address.
 * @param[in] pdwOutBuffSize The Size of output buffer
 * @param[in] pVencOutSrb The pointer to VMF_VENC_OUT_SRB_T and casted to void*,
 *            set in pOnStreamHeaderCallbackUserData of VMF_VENC_CONFIG_T and passed by VMF_VENC.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VENC_OUT_SRB_SetOutput(unsigned char** ppbyOutBuff, unsigned char** ppbyOutPhysBuff, unsigned int* pdwOutBuffSize, void* pVencOutSrb);

/**
 * @brief Function to send encoded data to SRB ring buffer.
 *
 * @note Callback after each encoding precess, fill up encoded data information to output (SRB) buffer
 *  The functions are set to fnOnDataCallback in VMF_VENC_CONFIG_T, video_encoder.h
 *  It also needs a pointer to VMF_VENC_OUT_SRB_T set as pOnDataCallbackUserData in VMF_VENC_CONFIG_T.
 * @param[in] ptEncodeInfo The pointer to VMF_VENC_ENCODE_INFO_T, passed by VMF_VENC.
 * @param[in] pbyData The pointer to of encoded data.
 * @param[in] dwDataBytes The Size of encoded data.
 * @param[in] pVencOutSrb The pointer to VMF_VENC_OUT_SRB_T and casted to void*,
 *            set in pOnStreamHeaderCallbackUserData of VMF_VENC_CONFIG_T and passed by VMF_VENC.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VENC_OUT_SRB_Data(VMF_VENC_ENCODE_INFO_T* ptEncodeInfo, unsigned char* pbyData, unsigned int dwDataBytes, void* pVencOutSrb);

/**
 * @brief Function to config VMF_VENC_CONFIG_T member by codec input.
 *
 * @param[out] ptVencConfig The pointer to VMF_VENC_ENCODE_INFO_T, passed by VMF_VENC.
 * @param[in] eCodecType Encoding codec type.
 * @param[in] pCodecConfig Encoding codec config related to code type eCodecType.
 * @param[in] pSrb The pointer to VMF_VENC_OUT_SRB_T and casted to void*s.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VENC_OUT_SRB_Setup_Config(VMF_VENC_CONFIG_T* ptVencConfig, VMF_VENC_CODEC_TYPE eCodecType, void* pCodecConfig, void* pSrb);

#ifdef __cplusplus
}
#endif


#endif //! guard
