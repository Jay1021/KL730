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
#ifndef VMF_IE_ENGINE_H
#define VMF_IE_ENGINE_H
#ifdef __cplusplus
  extern "C" {
#endif

typedef struct VMF_IE_HANDLE_T VMF_IE_HANDLE_T;

typedef enum {
    VMF_IE_IMAGE_FORMAT_RGBA8888 = 0,
    VMF_IE_IMAGE_FORMAT_RGB888,        //! Reserved
    VMF_IE_IMAGE_FORMAT_RGB565,        //! Pixel format BGRA
    VMF_IE_IMAGE_FORMAT_NIR, 

    //! Names with prefixes YUV and YCBCR are planar formats
    VMF_IE_IMAGE_FORMAT_YUV420,        //! Planar YUV420. Default IE input format
    VMF_IE_IMAGE_FORMAT_YUV422,        //! Reserved
    VMF_IE_IMAGE_FORMAT_YUYV422,       //! pack, interleave
    VMF_IE_IMAGE_FORMAT_YCBCR420,
    VMF_IE_IMAGE_FORMAT_YCBCR422,      //! Reserved
    VMF_IE_IMAGE_FORMAT_YCBYCR422,     //! pack, interleave
} VMF_IE_IMAGE_FORMAT;

typedef struct
{
    //! Input(source) virtual/physical address and buffer size
    unsigned char *pbySrcPhyAddr;
    unsigned char *pbySrcVirAddr;
    unsigned int dwSrcBuffSize;

    //! Output(destination) virtual/physical address and buffer size
    unsigned char *pbyDstPhyAddr;
    unsigned char *pbyDstVirAddr;
    unsigned int dwDstBuffSize;
} VMF_IE_STATE_T;

typedef struct
{
    unsigned int dwRawPadTop;                   //! RAW_PAD_TOP
    unsigned int dwRawPadBottom;                //! RAW_PAD_BOTTOM
    unsigned int dwRawPadLeft;                  //! RAW_PAD_LEFT
    unsigned int dwRawPadRight;                 //! RAW_PAD_RIGHT
    float fRawScaleWidth;                       //! RAW_SCALE_WIDTH
    float fRawScaleHeight;                      //! RAW_SCALE_HEIGHT
} VMF_IE_PARAMS_T;

/**
 * A structure for VMF_IE config
 */
typedef struct
{
    //! Input source info
    VMF_IE_IMAGE_FORMAT eSrcImageFormat;
    unsigned int dwSrcWidth;
    unsigned int dwSrcHeight;

    //! Output destination info
    VMF_IE_IMAGE_FORMAT eDstImageFormat;
    unsigned int dwDstWidth;
    unsigned int dwDstHeight;
    unsigned int dwDstAngle;

    //! Crop info
    unsigned int dwCropTop;
    unsigned int dwCropBottom;
    unsigned int dwCropLeft;
    unsigned int dwCropRight;

    unsigned int dwNorMode;
    unsigned int dwPadMode;
} VMF_IE_CONFIG_T;

/**
 * @brief Function to initialize VMF_IE handle.
 *
 * @return The handle of VMF_IE handle.
 */
VMF_IE_HANDLE_T* VMF_IE_Init(void);

/**
 * @brief Function to release a VMF_IE generic handle.
 *
 * @param[in] ptHandle The handle of IE object.
 * @return 0 with no errors, -1 otherwise
 */
int VMF_IE_Release(VMF_IE_HANDLE_T* ptHandle);

/**
 * @brief Function to IE config.
 *
 * @param[in] ptHandle The handle of IE object.
 * @param[in] ptIeConfig The configuration of IE.
 * @return 0 with no errors, -1 otherwise
 */
int VMF_IE_Config(VMF_IE_HANDLE_T* ptHandle, VMF_IE_CONFIG_T *ptIeConfig);

/**
 * @brief Function to IE process frame.
 *
 * @param[in] ptHandle The handle of IE object.
 * @param[in] ptIeState The input & output settings of IE.
 * @return 0 with no errors, -1 otherwise
 */
int VMF_IE_ProcessOneFrame(VMF_IE_HANDLE_T* ptHandle, VMF_IE_STATE_T* ptIeState);

/**
 * @brief Function to IE process frame.
 *
 * @param[in] ptHandle The handle of IE object.
 * @param[out] ptIeParams The process params of IE.
 * @return 0 with no errors, -1 otherwise
 */
int VMF_IE_GetParams(VMF_IE_HANDLE_T* ptHandle, VMF_IE_PARAMS_T* ptIeParams);

/**
 * @brief Function to IE start process frame.
 *
 * @param[in] ptHandle The handle of IE object.
 * @param[in] ptIeState The input & output settings of IE.
 * @return 0 with no errors, -1 otherwise
 */
int VMF_IE_StartOneFrame(VMF_IE_HANDLE_T* ptHandle, VMF_IE_STATE_T* ptIeState);

/**
 * @brief Function to IE process is complete.
 *
 * @param[in] ptHandle The handle of IE object.
 * @return 0 with no errors, -1 otherwise
 */
int VMF_IE_WaitOneFrameComplete(VMF_IE_HANDLE_T* ptHandle);

#ifdef __cplusplus
}
#endif
#endif