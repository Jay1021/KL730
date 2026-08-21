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
#ifndef VIDEO_IFP_PROCESS_H
#define VIDEO_IFP_PROCESS_H

#ifdef __cplusplus
extern "C" {
#endif

#include <video_buf.h>
#include <config_ifp.h>

typedef struct vmf_ifp_handle_t VMF_IFP_HANDLE_T;


/**
 * A structure for IFP initial config
 */
typedef struct {
	//! input info
	unsigned int dwInputWidth;
	unsigned int dwInputHeight;
	VMF_VIDEO_FORMAT eInputFormat;
	unsigned int dwFourCCPriImgPixFmt;
	char acPqFolder[VMF_MAX_PATH_LENGTH];
} VMF_IFP_INITOPT_T;

/*
 * A data structure for IFP input info
 */
typedef struct { 
	//! luma
	unsigned int dwLumaStride;
} VMF_IFP_INPUT_INFO_T;

/*
 * A data structure for IFP info
 */
typedef struct { 
	unsigned int dwOutYStride;
	unsigned int dwOutYSize;
	unsigned int dwOutUStride;
	unsigned int dwOutUSize;
	unsigned int dwOutVStride;
	unsigned int dwOutVSize;
	//! Mrf map output
	unsigned int dwMrfMapSize;
	unsigned int dwMrfMapStride;
	unsigned char *pbyMrfMapVirtBuff;
} VMF_IFP_OUTPUT_INFO_T;

/**
 * A structure for IFP input output setting
 */
typedef struct {
	VMF_VIDEO_BUF_T *ptInputBuf;
	VMF_VIDEO_BUF_T *ptOutBuf;

	//! luma current input ctrl
	unsigned int dwLumaStride;
	unsigned char *pbyLumaCurBuff;
	unsigned int* pdwLumaCurBuffPhyAddr;
} VMF_IFP_STATES_T;

/**
 * @brief Function to initialize IFP.
 *
 * @param[in] ptInitOpt A pointer to the VMF_IFP_INITOPT_T structure.
 * @return The handle of IFP.
 */
VMF_IFP_HANDLE_T* VMF_IFP_Init(VMF_IFP_INITOPT_T* ptInitOpt);

/**
 * @brief Function to process on ifp.
 *
 * @param[in] ptHandle The handle of IFP.
 * @param[in] ptState A pointer to VMF_IFP_STATES_T structure 
 * @return Success: 0  Fail: negative integer.
 */
int VMF_IFP_Process(VMF_IFP_HANDLE_T *ptHandle, VMF_IFP_STATES_T *ptState);

/**
 * @brief Function to release IFP.
 *
 * @param[in] ptHandle The handle of IFP.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_IFP_Release(VMF_IFP_HANDLE_T *ptHandle);

/**
 * @brief Function to get the output information of IFP.
 *
 * @param[in] ptHandle The handle of IFP.
 * @param[out] ptOutInfo A pointer of VMF_IFP_OUTPUT_INFO_T structure.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_IFP_Get_Output_Info(VMF_IFP_HANDLE_T *ptHandle, VMF_IFP_OUTPUT_INFO_T *ptOutInfo);

/**
 * @brief Function to get the input information of IFP.
 *
 * @param[in] ptHandle The handle of IFP.
 * @param[out] ptOutInfo A pointer of VMF_IFP_OUTPUT_INFO_T structure.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_IFP_Get_Input_Info(VMF_IFP_HANDLE_T *ptHandle, VMF_IFP_INPUT_INFO_T *ptInInfo);

/**
 * @brief Function to set IFP.
 *
 * @param[in] ptHandle The handle of VMF_IFP_HANDLE_T.
 * @param[out] ptOption A pointer of VMF_IFP_OPTION_T.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_IFP_SetOption(VMF_IFP_HANDLE_T* ptHandle, const VMF_IFP_OPTION_T* ptOption);

/**
 * @brief Function to get IFP.
 *
 * @param[in] ptHandle The handle of VMF_IFP_HANDLE_T.
 * @param[out] ptOption A pointer of VMF_IFP_OPTION_T.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_IFP_GetOption(VMF_IFP_HANDLE_T* ptHandle, VMF_IFP_OPTION_T* ptOption);

#ifdef __cplusplus
}
#endif

#endif


