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
#ifndef __RTSP_SERVER_APPLICATION_LOCAL_H__
#define __RTSP_SERVER_APPLICATION_LOCAL_H__
#include <RtspSrvr.h>
#include "ShrdBufSink.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>

typedef struct lmsrc_setting_information
{
	char* szMechanism;
	char* szPath;
	char* szCmdFiFoPath;
} TLMSrcSettingInfo;

typedef struct lmsink_setting_information
{
	char* szMechanism;
	char* szPath;
} TLMSinkSettingInfo;

typedef struct rtsp_server_application
{
	void* hRtspSrvrObj;

	unsigned short usRtspServerPort;
	unsigned short usBlockSize;
	unsigned short usTCPBlockSize;
	unsigned int max_conn_num;
	unsigned int conn_timeout;
	unsigned int httpserver_type;
	unsigned int bIPv6;
	char* szAuthMode;
	char* szUsername;
	char* szPassword;
	char* szPasswdPath;
	char* szHttpFdipcPath;

	// Video Sources Information
	unsigned int dwTotalVTrackNum;
	TLMSrcSettingInfo	*atVideoSettings;
	void** ahVideoSrcs;

	// Audio Sources Information
	unsigned int dwTotalATrackNum;
	TLMSrcSettingInfo	*atAudioSettings;
	void** ahAudioSrcs;

	// MData Sources Information
	unsigned int dwTotalDTrackNum;
	TLMSrcSettingInfo	*atMDataSettings;
	void** ahMDataSrcs;

	// Audio Backchannel Information
	unsigned int dwTotalAudioBackChannelTrackNum;
	TLMSinkSettingInfo	*atAudioBackChannelSettings;
	void** ahAudioBackChannelSinks;
	TRtpMapInfo* ahAudioBackChannelRtpInfos;

	// Access File Information
	unsigned int dwTotalAcsFileNum;
	TAcsFileInfo		*atAcsFileInfo;

	// Initial options for creating the shared ring buffers of media source.
	TLiveMSrcInitOpt *LiveVideoMSrcInitOpts;
	TLiveMSrcInitOpt *LiveAudioMSrcInitOpts;
	TLiveMSrcInitOpt *LiveMDataMSrcInitOpts;

	int bDetectBufOverrun;
	int bSendSpsPpsInRtp;
	int bSendSpsPpsIndividual;
	int bTcpOnly;
} TRtspSrvrApp;

int RtspSrvrApp_LoadConfig(TRtspSrvrApp *ptRtspSrvrApp, const char* pzConfigFile);

#endif // __RTSP_SERVER_APPLICATION_LOCAL_H__
