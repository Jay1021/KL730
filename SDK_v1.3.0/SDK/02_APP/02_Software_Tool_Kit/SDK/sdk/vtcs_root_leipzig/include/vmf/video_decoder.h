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
#ifndef VIDEO_DECODER_H
#define VIDEO_DECODER_H
#ifdef __cplusplus
extern "C" {
#endif
#include <video_buf.h>

/*
 * encoder type
 */
typedef enum {
	//! codec type: 264
	VMF_VDEC_CODEC_TYPE_H264,
	//! codec type: 265
	VMF_VDEC_CODEC_TYPE_H265,
	//! codec type: jpeg
	VMF_VDEC_CODEC_TYPE_JPEG
} VMF_VDEC_CODEC_TYPE;

typedef struct vmf_vdec_handle_t VMF_VDEC_HANDLE_T;

/*
 * A data structure for video engine init 
 */
typedef struct{
    //! The type of codec
    VMF_VDEC_CODEC_TYPE eCodecType;

    //! A data for max width (The width of decoded frame. Should be multiple of 16 and less than 43680) (JPEG only)
	unsigned int dwMaxWidth;

	//! A data for max height (The height of decoded frame, must be multiple of 16) (JPEG only)
	unsigned int dwMaxHeight;

    //!   0: frame base mode, 
    //! > 0: ring buffer mode. Allocate stream size, it need multiple 1024 (H26X only)
    unsigned int dwStreamSize;  

    //! 0: default 3 frames, > 0: Ouput frame numbers (H26X only)
    unsigned int dwOutputFrames;

    //! 0: disable resize, > 0: resize width, must less than ori width (H26X only)
	unsigned int dwResizeWidth;

	//! 0: disable resize, > 0: resize height, must less than ori height (H26X only)
	unsigned int dwResizeHeight;
} VMF_VDEC_INITOPT_T;

/*
 * A enum for decode status 
 */
typedef enum {
	//! A flag to set when one frame ok
	VMF_DEC_OK,
	//! A flag to set when decode need next bitstream
	VMF_DEC_EMPTY,
	//! A flag to set when decode error
	VMF_DEC_ERROR
} VMF_DEC_STATUS_T;

typedef struct {
    unsigned int    dwSize;         //! Use by ring buffer mode. Input the stream size. Output the used stream size.
    unsigned long   ulVirtAddr;     //! Use by ring buffer mode
    unsigned long   ulPhysAddr;     //! Use by frame base mode
} VMF_DEC_STREAM_BUF_T;

typedef struct {
    unsigned int    dwSize;
    unsigned int    dwWidth;
	unsigned int    dwHeight;
    unsigned int    dwStride;       //! It will be 32 align of dwWidth
    unsigned long   ulPhysYAddr;
    unsigned long   ulPhysCbAddr;
    unsigned long   ulPhysCrAddr;
    unsigned long   ulVirtYAddr;
    unsigned long   ulVirtCbAddr;
    unsigned long   ulVirtCrAddr;
} VMF_DEC_FRAME_BUF_T;

typedef struct {
    VMF_DEC_STREAM_BUF_T tStreamBuf;
    VMF_DEC_FRAME_BUF_T tFrameBuf;
    VMF_DEC_STATUS_T eResult;
    unsigned int bEndOfBitstream;
} VMF_H26XDEC_STATE_T;

/*
 * A data structure for Jpeg decoder state
 */
typedef struct {
	//! Size of Input bitstream buffer
	unsigned int		dwInBufSize;
	//! Pointer to Input bitstream buffer
	unsigned char		*pbyInBuf;
	//! Pointer to output structure, buffer size must be equal to / larger than the size in VMTK_JD_CONFIG_T
	VMF_VIDEO_BUF_T		*ptOutBuf;    
	//! Decoded byte size of current decoded frame
	unsigned int 		dwDecSize; 
	//! Decoded output frame display width
	unsigned int 		dwWinWidth;
	//! Decoded output frame display height
	unsigned int 		dwWinHeight;
} VMF_JDEC_STATE_T;

/**
 * @brief Function to initialize decoder handle
 *
 * @param[in] opt The decoder's initializing option.
 * @return The pointer of decoder handle.
 */
VMF_VDEC_HANDLE_T* VMF_VDEC_Init(const VMF_VDEC_INITOPT_T* ptOpt);

/**
 * @brief Function to release video decoder
 *
 * @param[in] handle The handle of video decoder.
 */
void VMF_VDEC_Release(VMF_VDEC_HANDLE_T* ptHandle);

/**
 * @brief Get the pointer of VMF_H5DEC_STATE_T/VMF_H4DEC_STATE_T/VMF_JDEC_STATE_T structure.
 *
 * @param[in] handle The handle of Video decoder.
 * @return Success: The pointer of VMF_H5DEC_STATE_T/VMF_H4DEC_STATE_T/VMF_JDEC_STATE_T structure  Fail: NULL.
 */
void* VMF_VDEC_GetState(VMF_VDEC_HANDLE_T* ptHandle);

/**
 * @brief Function to decode Video data (blocking)
 *
 * @param[in] handle The handle of Video decoder.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDEC_ProcessOneFrame(VMF_VDEC_HANDLE_T *ptHandle);

/**
 * @brief Function to decode video data (non-blocking)
 *
 * @param[in] handle The handle of video decoder.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDEC_StartOneFrame(VMF_VDEC_HANDLE_T *ptHandle);

/**
 * @brief Wait for the StartOneFrame function completion.
 * @param[in] handle The handle of video decoder.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDEC_WaitOneFrameComplete(VMF_VDEC_HANDLE_T *ptHandle);

#ifdef __cplusplus
}
#endif

#endif

