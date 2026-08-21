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
#ifndef VIDEO_ISP_PROCESS_H
#define VIDEO_ISP_PROCESS_H

#ifdef __cplusplus
extern "C" {
#endif


#include <video_buf.h>
#include <config_isp.h>


typedef struct VMF_ISP_HANDLE_T VMF_ISP_HANDLE_T;


/**
 * A structure for ISP initial config
 */
typedef struct
{
	unsigned int dwSrcWidth;
	unsigned int dwSrcHeight;
	unsigned int dwSrcStride;
    unsigned int dwSrcType;
    unsigned int dwDstWidth;
	unsigned int dwDstHeight;
	unsigned int dwDstStride;
    unsigned int dwDstType;
    unsigned int dwMaxSubview;
    VMF_ISP_RS_CONFIG_T tRsConfig;
    const char*  pszParamsDir;
    unsigned int bSliceMode;      //! 0: frame mode, 1: slice mode
} VMF_ISP_INITOPT_T;


/**
 * A structure for ISP input output setting
 */
typedef struct
{
	VMF_VIDEO_BUF_T tInputBuf;
    VMF_VIDEO_BUF_T tOuputMainBuf;
	VMF_VIDEO_BUF_T atOutputRsBuf[VMF_MAX_RESIZE_NUM];

    //! Slice
	unsigned int dwSliceInNum;                           //! Input slice number (in)
	unsigned int dwSliceMainOutNum;                      //! Main output slice number (out)
	unsigned int adwSliceRsOutNum[VMF_MAX_RESIZE_NUM];   //! Resize output slice number (out)
	unsigned int bFrameDone;                             //! Frame complete (out)
} VMF_ISP_STATES_T;

/**
 * @brief Function to initialize ISP.
 *
 * @param[in] ptInitOpt A pointer to the VMF_ISP_INITOPT_T structure.
 * @return The handle of VMF_ISP_HANDLE_T.
 */
VMF_ISP_HANDLE_T* VMF_ISP_Init(VMF_ISP_INITOPT_T* ptInitOpt);

/**
 * @brief Function to process on isp.
 *
 * @param[in] ptIspHandle The handle of VMF_ISP_HANDLE_T.
 * @param[in] ptIspStates A pointer to VMF_ISP_STATES_T. 
 * @return Success: 0  Fail: negative integer.
 */
int VMF_ISP_Process(VMF_ISP_HANDLE_T* ptIspHandle, VMF_ISP_STATES_T* ptIspStates);

/**
 * @brief Function to release ISP.
 *
 * @param[in] ptHandle The handle of VMF_ISP_HANDLE_T.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_ISP_Release(VMF_ISP_HANDLE_T* ptIspHandle);

/**
 * @brief Function to set ISP.
 *
 * @param[in] ptIspHandle The handle of VMF_ISP_HANDLE_T.
 * @param[out] ptIspOption A pointer of VMF_ISP_OPTION_T.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_ISP_SetOption(VMF_ISP_HANDLE_T* ptIspHandle, VMF_ISP_OPTION_T* ptIspOption);


#ifdef __cplusplus
}
#endif

#endif


