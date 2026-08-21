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
#ifndef VIDEO_DISPLAY_H
#define VIDEO_DISPLAY_H

#include <stdbool.h>
#include <video_buf.h>

#ifdef __cplusplus
extern "C" {
#endif

#define VMF_VIDEO_DISPLAY_MIN_QUEUE_SIZE 3

#define VMF_VIDEO_DISPLAY_PALETTE_LEN (256)
#define VMF_VIDEO_DISPLAY_PALETTE_UNIT (sizeof(unsigned int))
#define VMF_VIDEO_DISPLAY_PALETTE_SIZE (VMF_VIDEO_DISPLAY_PALETTE_LEN * VMF_VIDEO_DISPLAY_PALETTE_UNIT)

#define VMF_VIDEO_DISPLAY_GAMMA_LEN (256)
#define VMF_VIDEO_DISPLAY_GAMMA_UNIT (sizeof(unsigned int))
#define VMF_VIDEO_DISPLAY_GAMMA_SIZE (VMF_VIDEO_DISPLAY_GAMMA_LEN * VMF_VIDEO_DISPLAY_GAMMA_UNIT)

typedef struct vmf_vdisp_handle_t VMF_VDISP_HANDLE_T;

/*
 * An enumeration for video display mode
 */
typedef enum
{
	//! normal type: video display on the second frame 
	VMF_VDISP_FRAME_NORMAL,
	//! special type: video display on the first frame
	VMF_VDISP_FRAME_SPECIAL,
	//! VMF_VDISP_FRAME_MODE upper bound
	VMF_VDISP_FRAME_MAX,
} VMF_VDISP_FRAME_MODE;

/*
 * An enumeration for video display ID
 */
typedef enum
{
	//! VOC 0
	VMF_VDISP_VOC_0,
	//! VOC 1
	VMF_VDISP_VOC_1,
	//! VMF_VDISP_VOC_ID upper bound
	VMF_VDISP_VOC_MAX,
} VMF_VDISP_VOC_ID;

/*
 * An enumeration for video early IRQ mode
 */
typedef enum
{
	//! IRQ timing normal
	VMF_VDISP_IRQ_CMP,
	//! IRQ timing 3/4 frame
	VMF_VDISP_IRQ_3_4,
	//! IRQ timing 1/2 frame
	VMF_VDISP_IRQ_1_2,
	//! VMF_VDISP_IRQ_MODE upper bound
	VMF_VDISP_IRQ_MAX,
} VMF_VDISP_IRQ_MODE;

/*
 * An enumeration for video display layer
 */
typedef enum
{
	//! Refer to CANVAS
	VMF_VDISP_L0,
	//! Refer to PIP
	VMF_VDISP_L1,
	//! Refer to PIP2
	VMF_VDISP_L2,
	//! Refer to PM
	VMF_VDISP_L3,
	//! VMF_VDISP_LAYER upper bound
	VMF_VDISP_LAYER_MAX,
} VMF_VDISP_LAYER;

typedef struct
{
	//! A data for PIP/PIP2/PM enable
	unsigned int bEnable;
	//! A data for output format
	unsigned int dwFormat;
	//! A data for buffer width
	unsigned int dwWidth;
	//! A data for buffer heigth
	unsigned int dwHeight;
	//! A data for buffer stride
	unsigned int dwStride;
	//! A data for PIP/PIP2 starting X position
	unsigned int dwStartX;
	//! A data for PIP/PIP2 starting Y position
	unsigned int dwStartY;
	//! A data for PIP/PIP2 palette buffer
	unsigned int *pdwPalette;
} VMF_VDISP_LAYER_INFO_T;

/*
 * A data structure for video display init option
 */
typedef struct
{
	//! A data for video frame mode
	VMF_VDISP_FRAME_MODE eFrameMode;
	//! A data for video id mode
	VMF_VDISP_VOC_ID eVocID;
	//! A data for gamma correction enable
	unsigned int bGammaEn;
	//! A array for gamma correction buffer
	unsigned int *apdwGamma[3];
	//! A array for layer init info
	VMF_VDISP_LAYER_INFO_T atLayInfo[VMF_VDISP_LAYER_MAX];
} VMF_VDISP_INITOPT_T;

/**
 * @brief Function to initialize the video display.
 *
 * @param[in] ptVideoOpt The point of VMF_VDISP_INITOPT_T structure.
 * @return The handle of video display.
 */
VMF_VDISP_HANDLE_T *VMF_VDISP_Init(VMF_VDISP_INITOPT_T *ptInitOpt);

/**
 * @brief Function to release the video display.
 *
 * @param[in] ptHandle The handle of video display.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_Release(VMF_VDISP_HANDLE_T *ptHandle);

/**
 * @brief Function to set early IRQ mode value for video display.
 *
 * @param[in] ptHandle The handle of video display.
 * @param[in] byIRQ The IRQ mode value.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_SetEarlyIRQ(VMF_VDISP_HANDLE_T *ptHandle, unsigned char byIRQ);

/**
 * @brief Function to get early IRQ mode value for video display.
 *
 * @param[in] ptHandle The handle of video display.
 * @param[out] pbyIRQ Return the early IRQ mode value.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_GetEarlyIRQ(VMF_VDISP_HANDLE_T *ptHandle, unsigned char *pbyIRQ);

/**
 * @brief Function to set keying from video display.
 *
 * @param[in] ptHandle The handle of video display.
 * @param[in] byC0LB The color 0 lower bound.
 * @param[in] byC0UB The color 0 upper bound.
 * @param[in] byC1LB The color 1 lower bound.
 * @param[in] byC1UB The color 1 upper bound.
 * @param[in] byC2LB The color 2 lower bound.
 * @param[in] byC2UB The color 2 upper bound.
 * @param[in] byKeyingEn The boolean variable for enable/disable keying.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_SetKeying(VMF_VDISP_HANDLE_T *ptHandle, unsigned char byC0LB, unsigned char byC0UB, unsigned char byC1LB, unsigned char byC1UB, unsigned char byC2LB, unsigned char byC2UB, unsigned char byKeyingEn);

/**
 * @brief Function to get keying from video display.
 *
 * @param[in] ptHandle The handle of video display.
 * @param[out] pbyC0LB The pointer to color 0 lower bound.
 * @param[out] pbyC0UB The pointer to color 0 upper bound.
 * @param[out] pbyC1LB The pointer to color 1 lower bound.
 * @param[out] pbyC1UB The pointer to color 1 upper bound.
 * @param[out] pbyC2LB The pointer to color 2 lower bound.
 * @param[out] pbyC2UB The pointer to color 2 upper bound.
 * @param[out] pbyKeyingEn Return whether the keying is enabled or not.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_GetKeying(VMF_VDISP_HANDLE_T *ptHandle, unsigned char *pbyC0LB, unsigned char *pbyC0UB, unsigned char *pbyC1LB, unsigned char *pbyC1UB, unsigned char *pbyC2LB, unsigned char *pbyC2UB, unsigned char *pbyKeyingEn);

/**
 * @brief Function to set saturation for video display.
 *
 * @param[in] ptHandle The handle of video display.
 * @param[in] fSaturation The value for saturation.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_SetSaturation(VMF_VDISP_HANDLE_T *ptHandle, float fSaturation);

/**
 * @brief Function to get saturationfor from video display.
 *
 * @param[in] ptHandle The handle of video display.
 * @param[out] pfSaturation The pointer to saturation (0.3 ~ 1.0).
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_GetSaturation(VMF_VDISP_HANDLE_T *ptHandle, float *pfSaturation);

/**
 * @brief Function to set brightness for video display.
 *
 * @param[in] ptHandle The handle of video display.
 * @param[in] sbyBrightness The value for brightness (-127 ~ 127).
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_SetBrightness(VMF_VDISP_HANDLE_T *ptHandle, signed char sbyBrightness);

/**
 * @brief Function to get brightness from video display.
 *
 * @param[in] ptHandle The handle of video display.
 * @param[out] psbyBrightness The pointer to brightness.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_GetBrightness(VMF_VDISP_HANDLE_T *ptHandle, signed char *psbyBrightness);

/**
 * @brief Function to push one frame into the queue of CANVAS layer.
 *
 * @param[in] ptHandle The handle of video display.
 * @param[in] ptSrcBuf The point of VMF_FRAME_BUF_T structure.
 * @param[in] pdwIndex The point of process index of the image buffer.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_ProcessOneFrame(VMF_VDISP_HANDLE_T *ptHandle, const VMF_VIDEO_BUF_T *ptSrcBuf, unsigned int* pdwIndex);

/**
 * @brief Function to set mirror effect for CANVAS layer.
 *
 * @param[in] ptHandle The handle of video display.
 * @param[in] bMirrorEn The boolean variable for enable/disable mirror effect.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_SetMirror(VMF_VDISP_HANDLE_T *ptHandle, unsigned char bMirrorEn);

/**
 * @brief Function to get mirror value for CANVAS layer.
 *
 * @param[in] ptHandle The handle of video display.
 * @param[out] pbMirrorEn Return whether the mirror effect is enabled or not.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_GetMirror(VMF_VDISP_HANDLE_T *ptHandle, unsigned char *pbMirrorEn);

/**
 * @brief Function to set flip effect for CANVAS layer.
 *
 * @param[in] ptHandle The handle of video display.
 * @param[in] bFlipEn The boolean variable for enable/disable flip effect.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_SetFlip(VMF_VDISP_HANDLE_T *ptHandle, unsigned char bFlipEn);

/**
 * @brief Function to get flip value for CANVAS layer.
 *
 * @param[in] ptHandle The handle of video display.
 * @param[out] pbFlipEn Return whether the flip effect is enabled or not.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_GetFlip(VMF_VDISP_HANDLE_T *ptHandle, unsigned char *pbFlipEn);

/*
 * @brief Function to stop CANVAS layer.
 *
 * @param[in] ptHandle The handle of video display.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_Stop(VMF_VDISP_HANDLE_T *ptHandle);

/**
 * @brief Function to push one frame into the queue of PIP layer.
 *
 * @param[in] ptHandle The handle of video display.
 * @param[in] ptSrcBuf The point of VMF_FRAME_BUF_T structure.
 * @param[in] pdwIndex The point of process index of the image buffer.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_PIP_ProcessOneFrame(VMF_VDISP_HANDLE_T *ptHandle, const VMF_VIDEO_BUF_T *ptSrcBuf, unsigned int *pdwIndex);

/**
 * @brief Function to set mirror effect for PIP layer.
 *
 * @param[in] ptHandle The handle of video display.
 * @param[in] byMirrEn The boolean variable for enable/disable mirror effect.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_PIP_SetMirror(VMF_VDISP_HANDLE_T *ptHandle, unsigned char byMirrEn);

/**
 * @brief Function to get mirror value for PIP layer.
 *
 * @param[in] ptHandle The handle of video display.
 * @param[out] pbyMirrEn Return whether the mirror effect is enabled or not.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_PIP_GetMirror(VMF_VDISP_HANDLE_T *ptHandle, unsigned char *pbyMirrEn);

/**
 * @brief Function to set flip effect for PIP layer.
 *
 * @param[in] ptHandle The handle of video display.
 * @param[in] byFlipEn The boolean variable for enable/disable flip effect.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_PIP_SetFlip(VMF_VDISP_HANDLE_T *ptHandle, unsigned char byFlipEn);

/**
 * @brief Function to get flip value for PIP layer.
 *
 * @param[in] ptHandle The handle of video display.
 * @param[out] pbyFlipEn Return whether the flip effect is enabled or not.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_PIP_GetFlip(VMF_VDISP_HANDLE_T *ptHandle, unsigned char *pbyFlipEn);

/**
 * @brief Function to set alpha for PIP layer.
 *
 * @param[in] ptHandle The handle of video display.
 * @param[in] byAlphaVal The value of alpha (range : 0~255).
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_PIP_SetAlpha(VMF_VDISP_HANDLE_T *ptHandle, unsigned char byAlphaVal);

/**
 * @brief Function to get alpha value for PIP layer.
 *
 * @param[in] ptHandle The handle of video display.
 * @param[out] pbyAlphaVal Return the value of alpha.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_PIP_GetAlpha(VMF_VDISP_HANDLE_T *ptHandle, unsigned char *pbyAlphaVal);

/*
 * @brief Function to stop the PIP layer.
 *
 * @param[in] ptHandle The handle of video display.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_PIP_Stop(VMF_VDISP_HANDLE_T *ptHandle);

/**
 * @brief Function to push one frame into the queue of PIP2 layer.
 *
 * @param[in] ptHandle The handle of video display.
 * @param[in] ptSrcBuf The point of VMF_FRAME_BUF_T structure.
 * @param[in] pdwIndex The point of process index of the image buffer.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_PIP2_ProcessOneFrame(VMF_VDISP_HANDLE_T *ptHandle, const VMF_VIDEO_BUF_T *ptSrcBuf, unsigned int *pdwIndex);

/**
 * @brief Function to set mirror effect for PIP2 layer.
 *
 * @param[in] ptHandle The handle of video display.
 * @param[in] byMirrEn The boolean variable for enable/disable mirror effect.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_PIP2_SetMirror(VMF_VDISP_HANDLE_T *ptHandle, unsigned char byMirrEn);

/**
 * @brief Function to get mirror value for PIP2 layer.
 *
 * @param[in] ptHandle The handle of video display.
 * @param[out] pbyMirrEn Return whether the mirror effect is enabled or not.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_PIP2_GetMirror(VMF_VDISP_HANDLE_T *ptHandle, unsigned char *pbyMirrEn);

/**
 * @brief Function to set flip effect for PIP2 layer.
 *
 * @param[in] ptHandle The handle of video display.
 * @param[in] byFlipEn The boolean variable for enable/disable flip effect.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_PIP2_SetFlip(VMF_VDISP_HANDLE_T *ptHandle, unsigned char byFlipEn);

/**
 * @brief Function to get flip value for PIP2 layer.
 *
 * @param[in] ptHandle The handle of video display.
 * @param[out] pbyFlipEn Return whether the flip effect is enabled or not.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_PIP2_GetFlip(VMF_VDISP_HANDLE_T *ptHandle, unsigned char *pbyFlipEn);

/**
 * @brief Function to set alpha for PIP2 layer.
 *
 * @param[in] ptHandle The handle of video display.
 * @param[in] byAlphaVal The value of alpha (range : 0~255).
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_PIP2_SetAlpha(VMF_VDISP_HANDLE_T *ptHandle, unsigned char byAlphaVal);

/**
 * @brief Function to get alpha value for PIP2 layer.
 *
 * @param[in] ptHandle The handle of video display.
 * @param[out] pbyAlphaVal Return the value of alpha.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_PIP2_GetAlpha(VMF_VDISP_HANDLE_T *ptHandle, unsigned char *pbyAlphaVal);

/*
 * @brief Function to stop the PIP2 layer.
 *
 * @param[in] ptHandle The handle of video display.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_PIP2_Stop(VMF_VDISP_HANDLE_T *ptHandle);

/**
 * @brief Function to push one frame into the queue of PM layer.
 *
 * @param[in] ptHandle The handle of video display.
 * @param[in] ptSrcBuf The point of VMF_FRAME_BUF_T structure.
 * @param[in] pdwIndex The point of process index of the image buffer.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_PM_ProcessOneFrame(VMF_VDISP_HANDLE_T *ptHandle, const VMF_VIDEO_BUF_T *ptSrcBuf, unsigned int *pdwIndex);

/**
 * @brief Function to set mirror effect for PM layer.
 *
 * @param[in] ptHandle The handle of video display.
 * @param[in] byMirrEn The boolean variable for enable/disable mirror effect.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_PM_SetMirror(VMF_VDISP_HANDLE_T *ptHandle, unsigned char byMirrEn);

/**
 * @brief Function to get mirror value for PM layer.
 *
 * @param[in] ptHandle The handle of video display.
 * @param[out] pbyMirrEn Return whether the mirror effect is enabled or not.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_PM_GetMirror(VMF_VDISP_HANDLE_T *ptHandle, unsigned char *pbyMirrEn);

/**
 * @brief Function to set flip effect for PM layer.
 *
 * @param[in] ptHandle The handle of video display.
 * @param[in] byFlipEn The boolean variable for enable/disable flip effect.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_PM_SetFlip(VMF_VDISP_HANDLE_T *ptHandle, unsigned char byFlipEn);

/**
 * @brief Function to get flip value for PM layer.
 *
 * @param[in] ptHandle The handle of video display.
 * @param[out] pbyFlipEn Return whether the flip effect is enabled or not.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_PM_GetFlip(VMF_VDISP_HANDLE_T *ptHandle, unsigned char *pbyFlipEn);

/**
 * @brief Function to set mask effect for PM layer.
 *
 * @param[in] ptHandle The handle of video display.
 * @param[in] byColorR The value for channel 0.
 * @param[in] byColorG The value for channel 1.
 * @param[in] byColorB The value for channel 2.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_PM_SetMask(VMF_VDISP_HANDLE_T *ptHandle, unsigned char byColor0, unsigned char byColor1, unsigned char byColor2);

/**
 * @brief Function to get mask value for PM layer.
 *
 * @param[in] ptHandle The handle of video display.
 * @param[in] *pbyColorR The pointer for channel 0.
 * @param[in] *pbyColorG The pointer for channel 1.
 * @param[in] *pbyColorB The pointer for channel 2.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_PM_GetMask(VMF_VDISP_HANDLE_T *ptHandle, unsigned char *pbyColor0, unsigned char*pbyColor1, unsigned char *pbyColor2);

/*
 * @brief Function to stop the PM layer.
 *
 * @param[in] ptHandle The handle of video display.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_PM_Stop(VMF_VDISP_HANDLE_T *ptHandle);

/*
 * @brief Function to calculate the stride of PM layer.
 *
 * @param[in] dwWidth The width of PM video in bit.
 * @return The calculated stride in byte.
 */
unsigned int VMF_VDISP_PM_GetStride(unsigned int dwWidth);

/*
 * @brief Function to set each layer dma sram size.
 *
 * @param[in] ptHandle The handle of video display.
 * @param[in] dwL0P0Size The dma sram size for L0 plane 0
 * @param[in] dwL0P1Size The dma sram size for L0 plane 1
 * @param[in] dwL0P2Size The dma sram size for L0 plane 2
 * @param[in] dwL1P0Size The dma sram size for L1 plane 0
 * @param[in] dwL1P1Size The dma sram size for L1 plane 1
 * @param[in] dwL1P2Size The dma sram size for L1 plane 2
 * @param[in] dwL1P3Size The dma sram size for L1 plane 2
 * @param[in] dwL2P0Size The dma sram size for L2 plane 0
 * @param[in] dwL2P1Size The dma sram size for L2 plane 1
 * @param[in] dwL2P2Size The dma sram size for L2 plane 2
 * @param[in] dwL2P3Size The dma sram size for L2 plane 2
 * @param[in] dwL3P0Size The dma sram size for L3 plane 0
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_Set_SramSize(VMF_VDISP_HANDLE_T *ptHandle, unsigned dwL0P0Size, unsigned dwL0P1Size, unsigned dwL0P2Size, unsigned dwL1P0Size, unsigned dwL1P1Size, unsigned dwL1P2Size, unsigned dwL1P3Size, unsigned dwL2P0Size, unsigned dwL2P1Size, unsigned dwL2P2Size, unsigned dwL2P3Size, unsigned dwL3P0Size);

/*
 * @brief Function to get each layer dma sram size.
 *
 * @param[in] ptHandle The handle of video display.
 * @param[in] pdwL0P0Size The pointer to the dma sram size for L0 plane 0
 * @param[in] pdwL0P1Size The pointer to the dma sram size for L0 plane 1
 * @param[in] pdwL0P2Size The pointer to the dma sram size for L0 plane 2
 * @param[in] pdwL1P0Size The pointer to the dma sram size for L1 plane 0
 * @param[in] pdwL1P1Size The pointer to the dma sram size for L1 plane 1
 * @param[in] pdwL1P2Size The pointer to the dma sram size for L1 plane 2
 * @param[in] pdwL1P3Size The pointer to the dma sram size for L1 plane 2
 * @param[in] pdwL2P0Size The pointer to the dma sram size for L2 plane 0
 * @param[in] pdwL2P1Size The pointer to the dma sram size for L2 plane 1
 * @param[in] pdwL2P2Size The pointer to the dma sram size for L2 plane 2
 * @param[in] pdwL2P3Size The pointer to the dma sram size for L2 plane 2
 * @param[in] pdwL3P0Size The pointer to the dma sram size for L3 plane 0
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_Get_SramSize(VMF_VDISP_HANDLE_T *ptHandle, unsigned *pdwL0P0Size, unsigned *pdwL0P1Size, unsigned *pdwL0P2Size, unsigned *pdwL1P0Size, unsigned *pdwL1P1Size, unsigned *pdwL1P2Size, unsigned *pdwL1P3Size, unsigned *pdwL2P0Size, unsigned *pdwL2P1Size, unsigned *pdwL2P2Size, unsigned *pdwL2P3Size, unsigned *pdwL3P0Size);

/**
 * @brief Function to reset all settings.
 *
 * @param[in] ptHandle The handle of video display.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VDISP_All_Setting_Reset(VMF_VDISP_HANDLE_T *ptHandle);

#ifdef __cplusplus
}
#endif

#endif
