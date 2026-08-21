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
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include "streamer.h"
#include "source.h"

#if 0
int vsrc_set2Layer(VMF_VSRC_HANDLE_T* handle, unsigned int bEnable)
{
	VMF_VSRC_2LAYER_ISP_CONFIG_T tConfig;
	memset(&tConfig, 0, sizeof(VMF_VSRC_2LAYER_ISP_CONFIG_T));
	tConfig.bEnable = bEnable;
	printf("[streamer] vsrc_set2Layer enable:%u!! \n", bEnable);
	if (bEnable) {
		
	}
	return VMF_VSRC_Set2LayerISP(handle, 0, &tConfig);
}
#endif

VMF_BIND_CONTEXT_T* vsrc_bind(VMF_VSRC_HANDLE_T* handle,  unsigned int outputIndex)
{
	//! init video bind
	VMF_BIND_INITOPT_T tBindOpt;
	memset(&tBindOpt, 0, sizeof(VMF_BIND_INITOPT_T));
	tBindOpt.dwSrcOutputIndex = outputIndex;
	tBindOpt.ptSrcHandle = handle;
	tBindOpt.pfnQueryFunc = (VMF_BIND_QUERY_FUNC) VMF_VSRC_GetInfo;
	tBindOpt.pfnIspFunc = (VMF_BIND_CONFIG_ISP_FUNC) VMF_VSRC_ConfigISP;
	return VMF_BIND_Init(&tBindOpt);
}
