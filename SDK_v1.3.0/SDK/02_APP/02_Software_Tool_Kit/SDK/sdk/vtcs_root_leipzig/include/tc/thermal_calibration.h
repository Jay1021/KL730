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

#ifndef THERMAL_CALIBRATION_H
#define THERMAL_CALIBRATION_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DEFECT_PIXELS (1024)

typedef struct vmf_thermal_calibration_handle_t VMF_TCLI_HANDLE_T;

/**
 * A structure for thermal calibration defect pixel positioin.
 */
typedef struct {
	//! A data of defect pixel position X 
	uint32_t dwX;
	//! A data of defect pixel position Y
	uint32_t dwY;
} VMF_TCLI_DEFECT_PIXEL_POS_T;

/**
 * A structure for thermal calibration defect pixel infomation.
 */
typedef struct {
	//! A data of defect pixels numbers (MAX number: 1024)
	uint32_t dwDpNums;
	//! A array of defect pixel position
	VMF_TCLI_DEFECT_PIXEL_POS_T atDpsPos[DEFECT_PIXELS];
} VMF_TCLI_DEFECT_PIXELS_T;

/**
 * A structure for thermal calibration initial option.
 */
typedef struct {
	//! Thermal image width
	uint32_t dwWidth; 
	//! Thermal image height
	uint32_t dwHeight; 
	//! Thermal image stride
	uint32_t dwStride;
	//! A data of Capture count 
	uint32_t dwCaptureCount;
	//! A data of calibration initial file 
	char *pszCaliInitFile;
	//! A data of defect pixels
	VMF_TCLI_DEFECT_PIXELS_T tTcliDps;	
} VMF_TCLI_INITOPT_T;

/**
 * A structure for thermal calibration frame.
 */
typedef struct {
	//! A data of Vtemp data
	int32_t dwVtemp;
	//! A data of temperature data
	float fTemperature;
	//! A data of Vic raw data
	int16_t *psRaw;
} VMF_TCLI_CALIFRAME_T;

/**
 * A structure for thermal calibration frame condition.
 */
typedef enum {
	CALIFRAME_BT_1 = 0, 
	CALIFRAME_BT_2 = 1, 
	CALIFRAME_AT_1 = 2, 
	CALIFRAME_AT_2 = 3, 
} VMF_TCLI_CALIFRAME_CONDITION_T;

/**
 * A structure for thermal calibration frame option.
 */
typedef struct {
	//! A data of first frame
	bool bFirstFrame;
	//! A data of calibration condition
	VMF_TCLI_CALIFRAME_CONDITION_T eCaliFrameCdt;
	//! A data of Calibration frame
	VMF_TCLI_CALIFRAME_T tCaliFrame;
} VMF_TCLI_CALIFRAME_OPTION_T;

/**
 * A structure for thermal calibration Nuc table.
 */
typedef struct {
	//! A data of NUC table
	uint8_t *pbyBuf;
	//! A data of defect pixels table
	VMF_TCLI_DEFECT_PIXELS_T tTcliDps;	
} VMF_TCLI_NUC_TABLE_T;

/**
 * A structure for thermal calibration config.
 */
typedef struct {
	//! A data of vtemp correction enable flag
	bool bVCEnable;
	//! A data defect pixel detection enable flag	
	bool bDpdEnable;
	//! A data of table size of NUC table
	uint32_t dwTableSize;
} VMF_TCLI_CONFIG_T;

/**
 * @brief Function to initialize thermal calibration handle.
 *
 * @param[in] ptInit A pointer to the VMF_TC_TCLI_INITOPT_T structure.
 * @return The handle of VMF Thermal Calibration handle.
 */
VMF_TCLI_HANDLE_T *VMF_TCLI_Init(const VMF_TCLI_INITOPT_T *ptInit);	

/**
 * @brief Function to get thermal calibration config.
 *
 * @param[in] ptHandle The handle of VMF Thermal Calibration handle.
 * @param[in] ptConfig A pointer to the VMF_TCLI_CONFIG_T structure.
 * @return Success: 0, Fail: negative integer.
 */
int VMF_TCLI_GetCaliConfig(VMF_TCLI_HANDLE_T *ptHandle, VMF_TCLI_CONFIG_T *ptConfig);

/**
 * @brief Function to set thermal calibration frame.
 *
 * @param[in] ptHandle The handle of VMF Thermal Calibration handle.
 * @param[in] ptCaliOpt A pointer to the VMF_TCLI_CALIFRAME_OPTION_T structure.
 * @return Success: 0, Fail: negative integer.
 */
int VMF_TCLI_SetCaliFrame(VMF_TCLI_HANDLE_T *ptHandle, VMF_TCLI_CALIFRAME_OPTION_T *ptCaliOpt);

/**
 * @brief Function to generate NUC table.
 *
 * @param[in] ptHandle The handle of VMF Thermal Calibration handle.
 * @param[in] ptNucTable A pointer to the VMF_TCLI_NUC_TABLE_T structure.
 * @return Success: 0, Fail: negative integer.
 */
int VMF_TCLI_Calibration(VMF_TCLI_HANDLE_T *ptHandle, VMF_TCLI_NUC_TABLE_T *ptNucTable);

/**
 * @brief Function to release thermal calibration handle.
 *
 * @param[in] ptHandle The handle of VMF Thermal Calibration handle.
 * @return Success: 0, Fail: negative integer.
 */
int VMF_TCLI_Release(VMF_TCLI_HANDLE_T *ptHandle);

#ifdef __cplusplus
}
#endif

#endif
