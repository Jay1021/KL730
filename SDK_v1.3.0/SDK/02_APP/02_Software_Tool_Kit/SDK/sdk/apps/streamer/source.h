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
#ifndef VSRC_API_H
#define VSRC_API_H

#include "fec.h"
#include <video_bind.h>

#define MAX_SENSOR_CHANNEL 3

typedef struct
{
	VMF_VSRC_HANDLE_T*			handle;
	VMF_VSRC_INITOPT_T			initopt;
	VMF_VSRC_FRONTEND_CONFIG_T	frontConfig[2];
  	VMF_VSRC_V360_INIT_CONFIG_T V360InitConfig; //! V360 initial extra config
	VMF_BIND_CONTEXT_T* 		bind_handle;
	unsigned int 				sensorCfgCount;
	char*						sensorCfg[MAX_SENSOR_CHANNEL];
	char*						resourceDir;
	unsigned int 				vic_width;
	unsigned int 				vic_height;
	unsigned int 				init_fec_mode;
	unsigned int 				init_fec_app_type;
	unsigned int                hw_cache_ctrl;
}VSource;

extern VSource gSource;

//int vsrc_set2Layer(VMF_VSRC_HANDLE_T* handle, unsigned int bEnable);

VMF_BIND_CONTEXT_T* vsrc_bind(VMF_VSRC_HANDLE_T* handle, unsigned int outputIndex);

#endif
