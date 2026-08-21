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
#ifndef __RTSP_SERVER_APPLICATION_H__
#define __RTSP_SERVER_APPLICATION_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "RtspSrvrApp_local.h"

typedef struct
{
    char* szSharedBuffer;
    char* szCmdFiFoPath;
} TShrdBufSrcInitOpts;

typedef int (*SHRDBUF_SRC_INIT_FUNC)(void** phShrdBufSrc, TShrdBufSrcInitOpts *ptInitOpts);
typedef int (*SHRDBUF_SRC_RELEASE_FUNC)(void** phShrdBufSrc);

typedef struct
{
    SHRDBUF_SRC_INIT_FUNC shrdbuf_src_init_func;
    SHRDBUF_SRC_RELEASE_FUNC shrdbuf_src_release_func;
	PFLMSrcBufInitCB live_msrc_buf_init;
	PFLMSrcBufReleaseCB live_msrc_buf_release;

    const char *szConfigFile;
    int bTcpOnly;
} rtsp_service_initopt_t;

int RTSPService_Start(const rtsp_service_initopt_t* opt);
int RTSPService_Stop();
int RTSPService_Suspend();
int RTSPService_Resume();

int RTSPService_EventHandler(const char* szCmdFiFoPath, int iChNo, ELMSrcEventType eType);
int RTSPService_GetChannelMasks(int index);
int RTSPService_GetChannelFirst(int index);
int RtspService_Reconfig(char* szConfigFile);
#ifdef __cplusplus
}
#endif

#endif // __RTSP_SERVER_APPLICATION_H__
