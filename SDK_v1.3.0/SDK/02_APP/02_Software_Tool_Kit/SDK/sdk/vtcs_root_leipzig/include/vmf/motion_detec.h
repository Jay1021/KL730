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

#ifndef MOTION_DETEC_H
#define MOTION_DETEC_H

#include <video_buf.h>

#ifdef __cplusplus
extern "C" {
#endif

#define VMF_MD_WIDOW_SIZE (32)
#define VMF_MD_MAP_SIZE (1)
#define VMF_MD_MAP_POINT_SIZE (6)
#define VMF_MD_BG_SIZE (12)

typedef struct vmf_md_handle_t VMF_MD_HANDLE_T;

/**
 * A structure for motion detection information
 */
typedef struct {
	//! Motion trigger flag
	uint8_t abMotionTrigger[VMF_MD_WIDOW_SIZE]; 
} VMF_MD_INFO_T;

/**
 *
 * A enumeration for motion detection type
 */
typedef enum {	
	//! motion detection type: window
	VMF_MD_TYPE_WINDOW = 0,
	//! motion detection type: map
	VMF_MD_TYPE_MAP,
	//! motion detection type: background
	VMF_MD_TYPE_BACKGROUND,
	//! motion detection type: unsupport 
	VMF_MD_UNSUPPORT_TYPE
} VMF_MD_TYPE;

/**
 *
 * A enumeration for motion detection option flag 
 */
typedef enum {	
	//! set option
	//! md option: set window info 
	VMF_MD_OPTION_SET_WINDOW_INFO = 0,
	//! md option: set map info
	VMF_MD_OPTION_SET_MAP_INFO,
	//! md option: set background info
	VMF_MD_OPTION_SET_BG_INFO,

	//! get option 
	//! md option: total block 
	VMF_MD_OPTION_GET_TOTAL_BLOCK,
	//! md option: coordinate check 
	VMF_MD_OPTION_COORDINATE_CHECK,
	//! md option: unsupport
	VMF_MD_OPTION_UNSUPPORT
} VMF_MD_OPTION_FLAG;

/**
 * A enumeration for motion bg detection level
 */
typedef enum {
	VMF_MD_BG_LOW = 0,
	VMF_MD_BG_MED,
	VMF_MD_BG_HIGH,
	VMF_MD_BG_UNSUPPORT
}VMF_MD_BG_LEVEL;

/**
 * A structure for motion detection window
 */
typedef struct {
	//! Motion window enable flag, 0: diable, 1: enable
	uint32_t bEnable;   
	 //! Horizontal start position of window
	uint32_t dwStartX; 
	//! Vertical start position of window
	uint32_t dwStartY; 
	//! Window width 
	uint32_t dwWidth;
	//! Window height   
	uint32_t dwHeight;  
	//! Window Threshold: 0~1000
	uint32_t dwWindowThr; 
	//! Window Object size: 0~1000
	uint32_t dwObjectSize;
} VMF_MD_WINDOW_T;

/**
 * A structure for motion detection map
 */
typedef struct { 
	//! A data for map points
	VMF_POINT_T atPoints[VMF_MD_MAP_POINT_SIZE];
	//! A data for map threshold: 0~1000
	uint32_t dwMapThr;
	//! A data for map object size: 0~1000
	uint32_t dwObjectSize;
} VMF_MD_MAP_T;

/**
 * A structure for motion detection background mode 
 */
typedef struct {
	//! background threshold
	uint32_t dwBgThr;
	//! background objectsize
	uint32_t dwBgObjectSize;
	//! backgroung trigger time (ms)
	uint32_t dwBgTriggerTime;
	//! background detection level
	VMF_MD_BG_LEVEL eBgDetecLevel;
} VMF_MD_BG_T;

/**
 * A structure for motion detection init 
 */
typedef struct {
	//! Motion detection type
	VMF_MD_TYPE eMdType;
	//! video width 
	uint32_t dwVideoWidth;
	//! video height
	uint32_t dwVideoHeight;
	//! motion detect stride 
	uint32_t dwMdStride;
	//! Motion detection data: window/map/bg data
	void *pvMDData;
	//! Motion detection data size 
	//! Window mode: support max 32 window
	//! Map mode: support one map. 
	//! Background mode: "dwDataSize" is no use in bg mode.
	uint32_t dwDataSize;
} VMF_MD_INITOPT_T;

/**
 * A structure for motion detection state 
 */
typedef struct {
	//! input motion detection data 
	unsigned char *pbyMdVAddr;
	//! input Motion detected second
	uint32_t dwSec;
	//! input Motion detected usecond  
	uint32_t dwUSec;
	//! output motion detection data
	VMF_MD_INFO_T tMdInfo;
} VMF_MD_STATE_T;

/**
 * A structure for motion detection option 
 */
typedef struct {
	//! motion detection info flag 
	VMF_MD_OPTION_FLAG eMdFlag;
	//! a data array for motion detection data 
	unsigned long adwData[4];
} VMF_MD_OPTION_T;

/**
 * @brief Function to init motion detection handle.
 *
 * @param[in] ptInit A pointer to the VMF_MD_INITOPT_T structure.
 * @return Success: ptHandle  Fail: NULL.
 */
VMF_MD_HANDLE_T *VMF_MD_Init(const VMF_MD_INITOPT_T *ptInit);

/**
* @brief Function to get motion detection setting.
*
* @param[in] ptHandle A pointer to VMF_MD_HANDLE_T structure. 
* @param[in] ptOption A pointer to VMF_MD_OPTION_T structure. 
* @return Success: 0  Fail: negative integer.
*/
int VMF_MD_GetOptions(VMF_MD_HANDLE_T *ptHandle, VMF_MD_OPTION_T *ptOption);

/**
* @brief Function to set motion detection setting.
*
* @param[in] ptHandle A pointer to VMF_MD_HANDLE_T structure. 
* @param[in] ptOption A pointer to VMF_MD_OPTION_T structure. 
* @return Success: 0  Fail: negative integer.
*/
int VMF_MD_SetOptions(VMF_MD_HANDLE_T *ptHandle, const VMF_MD_OPTION_T *ptOption);

/**
 * @brief Function to init motion detection handle.
 *
 * @param[in] ptHandle A pointer to the VMF_MD_HANDLE_T structure.
 * @param[in] ptState A pointer to the VMF_MD_STATE_T structure.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_MD_ProcessOneFrame(VMF_MD_HANDLE_T *ptHandle, VMF_MD_STATE_T *ptState);

/**
 * @brief Function to release motion detection handle.
 *
 * @param[in] ptHandle A pointer to VMF_MD_HANDLE_T structure. 
 * @return Success: 0  Fail: negative integer.
 *
 */
int VMF_MD_Release(VMF_MD_HANDLE_T *ptHandle);

#ifdef __cplusplus
}
#endif

#endif
