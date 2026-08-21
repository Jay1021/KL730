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
#ifndef ASC_FD_MSG_FORMAT_H
#define ASC_FD_MSG_FORMAT_H

#include <stdlib.h>
#include <config_asc.h>
#include <config_ae.h>
#include <config_awb.h>

#define ASC_TSK_HOST "asc_tsk_host"

#define AE_NAME  "ae"
#define AWB_NAME "awb"
#define ASC_NAME "asc"

#define SET_CMD "set"
#define GET_CMD "get"

#define AE_SET_OPTION (AE_NAME "_" SET_CMD)
#define AE_GET_OPTION (AE_NAME "_" GET_CMD)

#define AWB_SET_OPTION (AWB_NAME "_" SET_CMD)
#define AWB_GET_OPTION (AWB_NAME "_" GET_CMD)

#define ASC_SET_OPTION (ASC_NAME "_" SET_CMD)
#define ASC_GET_OPTION (ASC_NAME "_" GET_CMD)

#define MAX_GRID_NUM (32 * 32)
#define MAX_DEV_NUM (6)
#define TOTAL_GRID_NUM (MAX_DEV_NUM * MAX_GRID_NUM)

#ifdef __cplusplus
extern "C" {
#endif

typedef union {
	int sdwSingleValue;
	VMF_ASC_AWB_MODE_PARAM_T tAwbMode;
	VMF_ASC_BNR2D_PARAM_T tBnr2D;
	VMF_ASC_BNR3D_PARAM_T tBnr3D;
	VMF_ASC_YNR2D_PARAM_T tYnr2D;
	VMF_ASC_YNR3D_PARAM_T tYnr3D;
	VMF_ASC_HLC_PARAM_T tHlc;
	VMF_ASC_DEFOG_PARAM_T tDefog;
	VMF_ASC_SGC_PARAM_T tSgc;
	VMF_ASC_FAS_PARAM_T tFas;
} MSG_ASC_PARAM_T;

typedef union {
	int sdwSingleValue;
	VMF_AE_SPEED_OPTION_T tSpeed;
	VMF_AE_CTRL_OPTION_T tCtrl;
	VMF_AE_SENSOR_INFO_OPTION_T tSensorInfo;
	VMF_AE_STATS_RANGE_OPTION_T tStatsRange;
	VMF_AE_TARGET_EXCHANGE_OPTION_T tTargetExchange;
	VMF_AE_AUTO_IRIS_OPTION_T tIrisCtrl;
	//! ae_iris_info and ae_shutter_info are getting only
	VMF_AE_IRIS_CONTROL_INFO_T tIrisInfo;
	VMF_AE_CURR_SHUTTER_INFO_T tShutterInfo;
	VMF_AE_PREV_SHUTTER_INFO_T tPrevShutterInfo;
	VMF_AE_RESUME_CONTROL_T tResumeControl;
} MSG_AE_PARAM_T;

typedef union {
	VMF_AWB_SPEED_OPTION_T tSpeed;
	VMF_AWB_CTRL_OPTION_T tCtrl;
	VMF_AWB_ASC_PARAM_T tAutoscene;
	VMF_AWB_CTC_OPTION_T tCtc;
	VMF_AWB_INIT_OPTION_T tInit;
    VMF_AWB_PREFERENCE_OPTION_T tPfe;
} MSG_AWB_PARAM_T;

typedef struct {
	unsigned dwIndex;
	union {
		VMF_AE_OPTION_FLAG_T  e;
		VMF_AWB_OPTION_FLAG_T w;
		VMF_ASC_OPTION_FLAG_T a;
		unsigned u;
	} eOptFlag;
	union {
		MSG_AE_PARAM_T  e;
		MSG_AWB_PARAM_T w;
		MSG_ASC_PARAM_T a;
	} tParam;
} MSG_3A_OPTION_T;

#define ASC_MAX_MEM_CNT (1 << 6)

#define TMP_DIR "/tmp"
#define ASCTSK_STEM "3a"

typedef struct {
	size_t zLoc;
	size_t zSize;
	char *szName;
	char *szPfx;
	int eCat;
} MEM_INFO_T;

typedef struct {
	const char *szOptName;
	unsigned dwOptSeq;
	unsigned dwMemCnt;
	MEM_INFO_T atMemInfo[ASC_MAX_MEM_CNT];
} MSG_OPT_INFO_T;

enum { I, F, P, };

enum { AE, AWB, ASC, ALL, };

extern MSG_OPT_INFO_T g_atAeOptInfo[];
extern MSG_OPT_INFO_T g_atAwbOptInfo[];
extern MSG_OPT_INFO_T g_atAscOptInfo[];
extern MSG_OPT_INFO_T *g_apt3aOptInfo[ALL];
extern unsigned g_adw3aOptCnt[ALL];

#ifdef __cplusplus
}
#endif

#endif
