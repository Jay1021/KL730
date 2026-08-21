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
#include "RtspSrvrApp_local.h"
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/types.h>
#include <msg_broker.h>
#include "SRBSrc.h"

#define RTSPSERVER_DEFAULT_PORT 554

static SHRDBUF_SRC_INIT_FUNC shrdbuf_src_init_func = NULL;
static SHRDBUF_SRC_RELEASE_FUNC shrdbuf_src_release_func = NULL;
static PFLMSrcBufInitCB live_msrc_buf_init = NULL;
static PFLMSrcBufReleaseCB live_msrc_buf_release = NULL;
static int RtspVideoChannelMask = 0, RtspVideoChannelFirst = 0;
static int RtspAudioChannelMask = 0, RtspAudioChannelFirst = 0;

int RtspSrvrApp_ReleaseConfData(TRtspSrvrApp *ptRtspSrvrApp)
{
	unsigned int i;

	if (ptRtspSrvrApp->szHttpFdipcPath != NULL)
	{
		free(ptRtspSrvrApp->szHttpFdipcPath);
		ptRtspSrvrApp->szHttpFdipcPath = NULL;
	}

	if (ptRtspSrvrApp->szAuthMode != NULL)
	{
		free(ptRtspSrvrApp->szAuthMode);
		ptRtspSrvrApp->szAuthMode = NULL;
	}

	if (ptRtspSrvrApp->szUsername != NULL)
	{
		free(ptRtspSrvrApp->szUsername);
		ptRtspSrvrApp->szUsername = NULL;
	}
	if (ptRtspSrvrApp->szPassword != NULL)
	{
		free(ptRtspSrvrApp->szPassword);
		ptRtspSrvrApp->szPassword = NULL;
	}
	if (ptRtspSrvrApp->szPasswdPath != NULL)
	{
		free(ptRtspSrvrApp->szPasswdPath);
		ptRtspSrvrApp->szPasswdPath = NULL;
	}
	if (ptRtspSrvrApp->atVideoSettings != NULL)
	{
		for (i=0; i < ptRtspSrvrApp->dwTotalVTrackNum; ++i)
		{
			if (ptRtspSrvrApp->atVideoSettings[i].szMechanism != NULL)
			{
				free(ptRtspSrvrApp->atVideoSettings[i].szMechanism);
			}
			if (ptRtspSrvrApp->atVideoSettings[i].szPath != NULL)
			{
				free(ptRtspSrvrApp->atVideoSettings[i].szPath);
			}
			if (ptRtspSrvrApp->atVideoSettings[i].szCmdFiFoPath != NULL)
			{
				free(ptRtspSrvrApp->atVideoSettings[i].szCmdFiFoPath);
			}
		}
		free(ptRtspSrvrApp->atVideoSettings);
		ptRtspSrvrApp->atVideoSettings = NULL;
	}

	if (ptRtspSrvrApp->atAudioSettings != NULL)
	{
		for (i=0; i < ptRtspSrvrApp->dwTotalATrackNum; ++i)
		{
			if (ptRtspSrvrApp->atAudioSettings[i].szMechanism != NULL)
			{
				free(ptRtspSrvrApp->atAudioSettings[i].szMechanism);
			}
			if (ptRtspSrvrApp->atAudioSettings[i].szPath != NULL)
			{
				free(ptRtspSrvrApp->atAudioSettings[i].szPath);
			}
			if (ptRtspSrvrApp->atAudioSettings[i].szCmdFiFoPath != NULL)
			{
				free(ptRtspSrvrApp->atAudioSettings[i].szCmdFiFoPath);
			}
		}
		free(ptRtspSrvrApp->atAudioSettings);
		ptRtspSrvrApp->atAudioSettings = NULL;
	}

	if (ptRtspSrvrApp->atMDataSettings != NULL)
	{
		for (i=0; i < ptRtspSrvrApp->dwTotalDTrackNum; ++i)
		{
			if (ptRtspSrvrApp->atMDataSettings[i].szMechanism != NULL)
			{
				free(ptRtspSrvrApp->atMDataSettings[i].szMechanism);
			}
			if (ptRtspSrvrApp->atMDataSettings[i].szPath != NULL)
			{
				free(ptRtspSrvrApp->atMDataSettings[i].szPath);
			}
			if (ptRtspSrvrApp->atMDataSettings[i].szCmdFiFoPath != NULL)
			{
				free(ptRtspSrvrApp->atMDataSettings[i].szCmdFiFoPath);
			}
		}
		free(ptRtspSrvrApp->atMDataSettings);
		ptRtspSrvrApp->atMDataSettings = NULL;
	}

	if (ptRtspSrvrApp->atAudioBackChannelSettings != NULL)
	{
		for (i=0; i < ptRtspSrvrApp->dwTotalAudioBackChannelTrackNum; ++i)
		{
			if (ptRtspSrvrApp->atAudioBackChannelSettings[i].szMechanism != NULL)
			{
				free(ptRtspSrvrApp->atAudioBackChannelSettings[i].szMechanism);
			}
			if (ptRtspSrvrApp->atAudioBackChannelSettings[i].szPath != NULL)
			{
				free(ptRtspSrvrApp->atAudioBackChannelSettings[i].szPath);
			}
		}
		free(ptRtspSrvrApp->atAudioBackChannelSettings);
		ptRtspSrvrApp->atAudioBackChannelSettings = NULL;
	}

	if (ptRtspSrvrApp->atAcsFileInfo != NULL)
	{
		for (i=0; i < ptRtspSrvrApp->dwTotalAcsFileNum; ++i)
		{
			if (ptRtspSrvrApp->atAcsFileInfo[i].szAccessName != NULL)
			{
				free(ptRtspSrvrApp->atAcsFileInfo[i].szAccessName);
			}
			if (ptRtspSrvrApp->atAcsFileInfo[i].szMltcstIP != NULL)
			{
				free(ptRtspSrvrApp->atAcsFileInfo[i].szMltcstIP);
			}
		}
		free(ptRtspSrvrApp->atAcsFileInfo);
		ptRtspSrvrApp->atAcsFileInfo = NULL;
	}

	if(ptRtspSrvrApp->LiveVideoMSrcInitOpts != NULL)
	{
		free(ptRtspSrvrApp->LiveVideoMSrcInitOpts);
		ptRtspSrvrApp->LiveVideoMSrcInitOpts = NULL;
	}

	if(ptRtspSrvrApp->LiveAudioMSrcInitOpts != NULL)
	{
		free(ptRtspSrvrApp->LiveAudioMSrcInitOpts);
		ptRtspSrvrApp->LiveAudioMSrcInitOpts = NULL;
	}

	if(ptRtspSrvrApp->LiveMDataMSrcInitOpts != NULL)
	{
		free(ptRtspSrvrApp->LiveMDataMSrcInitOpts);
		ptRtspSrvrApp->LiveMDataMSrcInitOpts = NULL;
	}

	return 0;
}

int RtspSrvrApp_Destruct(TRtspSrvrApp *ptRtspSrvrApp)
{
	unsigned int i;

	if (!ptRtspSrvrApp)	return -1;

	if (ptRtspSrvrApp->hRtspSrvrObj != NULL)
	{
		RtspSrvr_Release(&ptRtspSrvrApp->hRtspSrvrObj);
	}

	RtspSrvrApp_ReleaseConfData(ptRtspSrvrApp);

	if (ptRtspSrvrApp->ahVideoSrcs != NULL)
	{
		for (i=0; i < ptRtspSrvrApp->dwTotalVTrackNum; ++i)
		{
			if (ptRtspSrvrApp->ahVideoSrcs[i] != NULL)
			{
				shrdbuf_src_release_func(&(ptRtspSrvrApp->ahVideoSrcs[i]));
			}
		}
		free(ptRtspSrvrApp->ahVideoSrcs);
	}

	if (ptRtspSrvrApp->ahAudioSrcs != NULL)
	{
		for (i=0; i < ptRtspSrvrApp->dwTotalATrackNum; ++i)
		{
			if (ptRtspSrvrApp->ahAudioSrcs[i] != NULL)
			{
				shrdbuf_src_release_func(&(ptRtspSrvrApp->ahAudioSrcs[i]));
			}
		}
		free(ptRtspSrvrApp->ahAudioSrcs);
	}

	if (ptRtspSrvrApp->ahMDataSrcs != NULL)
	{
		for (i=0; i < ptRtspSrvrApp->dwTotalDTrackNum; ++i)
		{
			if (ptRtspSrvrApp->ahMDataSrcs[i] != NULL)
			{
				shrdbuf_src_release_func(&(ptRtspSrvrApp->ahMDataSrcs[i]));
			}
		}
		free(ptRtspSrvrApp->ahMDataSrcs);
	}

	if (ptRtspSrvrApp->ahAudioBackChannelSinks != NULL)
	{
		for (i=0; i < ptRtspSrvrApp->dwTotalAudioBackChannelTrackNum; ++i)
		{
			if (ptRtspSrvrApp->ahAudioBackChannelSinks[i] != NULL)
			{
				ShrdBufSink_Release(&(ptRtspSrvrApp->ahAudioBackChannelSinks[i]));
			}
		}
		free(ptRtspSrvrApp->ahAudioBackChannelSinks);
	}

	if(ptRtspSrvrApp->ahAudioBackChannelRtpInfos != NULL)
	{
		for (i=0; i < ptRtspSrvrApp->dwTotalAudioBackChannelTrackNum; ++i)
		{
			if(ptRtspSrvrApp->ahAudioBackChannelRtpInfos[i].szEncodingName != NULL)
			{
				free(ptRtspSrvrApp->ahAudioBackChannelRtpInfos[i].szEncodingName);
			}
		}
		free(ptRtspSrvrApp->ahAudioBackChannelRtpInfos);
	}

	memset(ptRtspSrvrApp, 0, sizeof(TRtspSrvrApp));

	return 0;
}

int RtspSrvrApp_InitialRtspSrvrObj(TRtspSrvrApp *ptRtspSrvrApp)
{
	TRtspSrvrInitOpts	tInitOpts;
	TShrdBufSrcInitOpts	tShrdBufSrcInitOpts;
	TShrdBufSinkInitOpts	tShrdBufSinkInitOpts;
	PTAcsFileInfo		*aptAcsFileInfo=NULL;
	int				sRet;
	unsigned int i;

	if (!ptRtspSrvrApp)
		return -1;

	if (ptRtspSrvrApp->dwTotalAcsFileNum > 0)
	{
		aptAcsFileInfo = (PTAcsFileInfo *)calloc(ptRtspSrvrApp->dwTotalAcsFileNum, sizeof(PTAcsFileInfo));
		if (aptAcsFileInfo == NULL)
			goto error_handle;

		for (i=0;i < ptRtspSrvrApp->dwTotalAcsFileNum; ++i)
		{
			aptAcsFileInfo[i] = &(ptRtspSrvrApp->atAcsFileInfo[i]);
		}
	}
	else
	{
		printf("[RtspServer] No any access file availabe!\n");
		goto error_handle;
	}

	for (i=0;i < ptRtspSrvrApp->dwTotalVTrackNum; ++i)
	{
		if (strcasecmp(ptRtspSrvrApp->atVideoSettings[i].szMechanism, "sharedbuffer") == 0)
		{
			tShrdBufSrcInitOpts.szSharedBuffer = ptRtspSrvrApp->atVideoSettings[i].szPath;
			tShrdBufSrcInitOpts.szCmdFiFoPath = ptRtspSrvrApp->atVideoSettings[i].szCmdFiFoPath;

			if (shrdbuf_src_init_func(&(ptRtspSrvrApp->ahVideoSrcs[i]), &tShrdBufSrcInitOpts) != 0)
			{
				printf("[RtspServer] shrdbuf_src_init_func error! vidoe track %d", i);
			}
		}
		else
		{
			printf("[RtspServer] Warning! Inactive Video Src %d\n", i);
		}
	}

	for (i=0;i < ptRtspSrvrApp->dwTotalATrackNum; ++i)
	{
		if (strcasecmp(ptRtspSrvrApp->atAudioSettings[i].szMechanism, "sharedbuffer") == 0)
		{
			tShrdBufSrcInitOpts.szSharedBuffer = ptRtspSrvrApp->atAudioSettings[i].szPath;
			tShrdBufSrcInitOpts.szCmdFiFoPath = ptRtspSrvrApp->atAudioSettings[i].szCmdFiFoPath;

			if (shrdbuf_src_init_func(&(ptRtspSrvrApp->ahAudioSrcs[i]), &tShrdBufSrcInitOpts) != 0)
			{
				printf("[RtspServer] shrdbuf_src_init_func error! audio track %d", i);
			}
		}
		else
		{
			printf("[RtspServer] Warning! Inactive Audio Src %d\n", i);
		}
	}

	for (i=0;i < ptRtspSrvrApp->dwTotalDTrackNum; ++i)
	{
		if (strcasecmp(ptRtspSrvrApp->atMDataSettings[i].szMechanism, "sharedbuffer") == 0)
		{
			tShrdBufSrcInitOpts.szSharedBuffer = ptRtspSrvrApp->atMDataSettings[i].szPath;
			tShrdBufSrcInitOpts.szCmdFiFoPath = ptRtspSrvrApp->atMDataSettings[i].szCmdFiFoPath;

			if (shrdbuf_src_init_func(&(ptRtspSrvrApp->ahMDataSrcs[i]), &tShrdBufSrcInitOpts) != 0)
			{
				printf("[RtspServer] shrdbuf_src_init_func error! mdata track %d", i);
			}
		}
		else
		{
			printf("[RtspServer] Warning! Inactive MData Src %d\n", i);
		}
	}

	for(i=0; i < ptRtspSrvrApp->dwTotalAudioBackChannelTrackNum; ++i)
	{
		if(strcasecmp(ptRtspSrvrApp->atAudioBackChannelSettings[i].szMechanism, "sharedbuffer") == 0)
		{
			tShrdBufSinkInitOpts.szSharedBuffer = ptRtspSrvrApp->atAudioBackChannelSettings[i].szPath;
			tShrdBufSinkInitOpts.buf_size = 4 * 4 * 1024;
			tShrdBufSinkInitOpts.num_of_ring_buf = 4;

			if(ShrdBufSink_Initial(&(ptRtspSrvrApp->ahAudioBackChannelSinks[i]), &tShrdBufSinkInitOpts) != 0)
			{
				printf("[RtspServer] ShrdBufSink_Initial error! audio track %d", i);
			}
		}
		else
		{
			printf("[RtspServer] Warning! Inactive Audio back channel %d\n", i);
		}
	}

	memset(&tInitOpts, 0, sizeof(TRtspSrvrInitOpts));
	tInitOpts.szSrvIPAddr				= NULL;
	tInitOpts.usSrvListenPort			= ptRtspSrvrApp->usRtspServerPort;
	tInitOpts.usBlockSize				= ptRtspSrvrApp->usBlockSize;
	tInitOpts.usTCPBlockSize			= ptRtspSrvrApp->usTCPBlockSize;
	tInitOpts.max_conn_num				= ptRtspSrvrApp->max_conn_num;
	tInitOpts.conn_timeout				= ptRtspSrvrApp->conn_timeout;
	tInitOpts.httpserver_type			= ptRtspSrvrApp->httpserver_type;
	tInitOpts.bIPv6						= ptRtspSrvrApp->bIPv6;
	tInitOpts.usRtpStartPort			= 8888;
	tInitOpts.ahLiveVSrc				= ptRtspSrvrApp->ahVideoSrcs;
	tInitOpts.iLiveVSrcNum				= ptRtspSrvrApp->dwTotalVTrackNum;
	tInitOpts.ahLiveASrc				= ptRtspSrvrApp->ahAudioSrcs;
	tInitOpts.iLiveASrcNum				= ptRtspSrvrApp->dwTotalATrackNum;
	tInitOpts.ahLiveDSrc				= ptRtspSrvrApp->ahMDataSrcs;
	tInitOpts.iLiveDSrcNum				= ptRtspSrvrApp->dwTotalDTrackNum;
	tInitOpts.ahLiveAudioBackChannel 			= ptRtspSrvrApp->ahAudioBackChannelSinks;
	tInitOpts.ahLiveAudioBackChannelRTPInfo 		= ptRtspSrvrApp->ahAudioBackChannelRtpInfos;
	tInitOpts.iLiveAudioBackChannelNum 			= ptRtspSrvrApp->dwTotalAudioBackChannelTrackNum;
	tInitOpts.aptAcsFileInfo			= aptAcsFileInfo;
	tInitOpts.iAcsFileInfoNum			= ptRtspSrvrApp->dwTotalAcsFileNum;
	tInitOpts.szAuthMode				= ptRtspSrvrApp->szAuthMode;
	tInitOpts.szUsername				= ptRtspSrvrApp->szUsername;
	tInitOpts.szPassword				= ptRtspSrvrApp->szPassword;
	tInitOpts.szPasswdPath				= ptRtspSrvrApp->szPasswdPath;
	tInitOpts.szRtspOverHttpFdipcPath	= ptRtspSrvrApp->szHttpFdipcPath;

	tInitOpts.LiveVideoMSrcInitOpts = ptRtspSrvrApp->LiveVideoMSrcInitOpts;
	tInitOpts.LiveAudioMSrcInitOpts = ptRtspSrvrApp->LiveAudioMSrcInitOpts;
	tInitOpts.LiveMDataMSrcInitOpts = ptRtspSrvrApp->LiveMDataMSrcInitOpts;

	tInitOpts.live_msrc_buf_init = live_msrc_buf_init;
	tInitOpts.live_msrc_buf_release = live_msrc_buf_release;

	tInitOpts.bDetectBufOverrun = ptRtspSrvrApp->bDetectBufOverrun;
	tInitOpts.bSendSpsPpsInRtp = ptRtspSrvrApp->bSendSpsPpsInRtp;
	tInitOpts.bSendSpsPpsIndividual = ptRtspSrvrApp->bSendSpsPpsIndividual;
	tInitOpts.bTcpOnly = ptRtspSrvrApp->bTcpOnly;

	printf("[RtspServer] listen port is %hu\n", tInitOpts.usSrvListenPort);
	printf("[RtspServer] rtp start port is %hu\n", tInitOpts.usRtpStartPort);
	printf("[RtspServer] fdipc path is %s\n", ptRtspSrvrApp->szHttpFdipcPath);
	printf("[RtspServer] authenticate mode is %s\n", ptRtspSrvrApp->szAuthMode);
	printf("[RtspServer] connection timeout is %hu (10 to 300)\n", ptRtspSrvrApp->conn_timeout);

	sRet = RtspSrvr_Initial(&ptRtspSrvrApp->hRtspSrvrObj, &tInitOpts);
	if (sRet != 0)
	{
		printf("RtspSrvr_Initial fail!\n");
		goto error_handle;
	}

	free(aptAcsFileInfo);
	return 0;

error_handle:
	if (aptAcsFileInfo != NULL)
		free(aptAcsFileInfo);
	return -1;
}

int RtspSrvrApp_Construct(TRtspSrvrApp *ptRtspSrvrApp, const char *szConfFileName, int bTcpOnly)
{
	if ((!ptRtspSrvrApp) || (!szConfFileName))	return -1;

	memset(ptRtspSrvrApp, 0, sizeof(TRtspSrvrApp));

	ptRtspSrvrApp->usRtspServerPort = RTSPSERVER_DEFAULT_PORT;
	ptRtspSrvrApp->bTcpOnly = bTcpOnly;

	if (RtspSrvrApp_LoadConfig(ptRtspSrvrApp, szConfFileName) != 0)
	{
		goto error_handle;
	}

	if (RtspSrvrApp_InitialRtspSrvrObj(ptRtspSrvrApp) != 0)
	{
		goto error_handle;
	}

	return 0;

error_handle:

	RtspSrvrApp_Destruct(ptRtspSrvrApp);
	return -1;
}

int RtspSrvrApp_Initial(void** phRtspSrvrApp, const char *szConfFileName, int bTcpOnly)
{
	TRtspSrvrApp *ptRtspSrvrApp;

	if ((!phRtspSrvrApp) || (!szConfFileName))	return -1;

	if ((ptRtspSrvrApp=(TRtspSrvrApp *)malloc(sizeof(TRtspSrvrApp))) == NULL)
	{
		return -1;
	}
	*phRtspSrvrApp = ptRtspSrvrApp;

	if (RtspSrvrApp_Construct(ptRtspSrvrApp, szConfFileName, bTcpOnly) != 0)
	{
		free(ptRtspSrvrApp);
		*phRtspSrvrApp = NULL;
		return -1;
	}

	return 0;
}

int RtspSrvrApp_Release(void** phRtspSrvrApp)
{
	TRtspSrvrApp *ptRtspSrvrApp;

	if ((!phRtspSrvrApp) || (!(ptRtspSrvrApp=(TRtspSrvrApp *)*phRtspSrvrApp)))	return -1;

	RtspSrvrApp_Destruct(ptRtspSrvrApp);
	free(ptRtspSrvrApp);
	*phRtspSrvrApp = NULL;

	return 0;
}

int RtspSrvrApp_Start(void* hRtspSrvrApp)
{
	TRtspSrvrApp *ptRtspSrvrApp;

	if (!(ptRtspSrvrApp=(TRtspSrvrApp *)hRtspSrvrApp))	return -1;

	if (RtspSrvr_Start(ptRtspSrvrApp->hRtspSrvrObj) != 0)
	{
		printf("RtspSrvr_Start fail!\n");
		return -1;
	}

	return 0;
}

int RtspSrvrApp_Stop(void* hRtspSrvrApp)
{
	TRtspSrvrApp *ptRtspSrvrApp;

	if (!(ptRtspSrvrApp=(TRtspSrvrApp *)hRtspSrvrApp))	return -1;

	if (RtspSrvr_Stop(ptRtspSrvrApp->hRtspSrvrObj) != 0)
	{
		printf("RtspSrvr_Stop fail!\n");
		return -1;
	}

	return 0;
}

int RtspSrvrApp_Reconfig(void* hRtspSrvrApp, char* szConfigFile, int bTcpOnly)
{
	if (RtspSrvrApp_Stop(hRtspSrvrApp) != 0)
	{
		printf("RtspSrvr_Stop fail!\n");
		return -1;
	}

	if (RtspSrvrApp_Destruct((TRtspSrvrApp *)hRtspSrvrApp) != 0)
	{
		printf("RtspSrvr_Destruct fail!\n");
		return -1;
	}

	if (RtspSrvrApp_Construct((TRtspSrvrApp *)hRtspSrvrApp, szConfigFile, bTcpOnly) != 0)
	{
		printf("RtspSrvr_Construct fail!\n");
		return -1;
	}

	if (RtspSrvrApp_Start(hRtspSrvrApp) != 0)
	{
		printf("RtspSrvr_Start fail!\n");
		return -1;
	}

	return 0;
}

static void *hRtspSrvrApp = NULL;
static int   bRtspRunOnTcp = 0;

int RTSPService_Start(const rtsp_service_initopt_t* opt)
{
	if (hRtspSrvrApp || !opt || !opt->shrdbuf_src_init_func || !opt->shrdbuf_src_release_func || !opt->szConfigFile)
	{
		return -1;
	}

	shrdbuf_src_init_func = opt->shrdbuf_src_init_func;
	shrdbuf_src_release_func = opt->shrdbuf_src_release_func;
	live_msrc_buf_init = opt->live_msrc_buf_init;
	live_msrc_buf_release = opt->live_msrc_buf_release;
	bRtspRunOnTcp = opt->bTcpOnly;

	if (RtspSrvrApp_Initial(&hRtspSrvrApp, opt->szConfigFile, opt->bTcpOnly) != 0)
	{
		fprintf(stderr, "RtspSrvrApp_Initial error!\n");
		return -1;
	}

	if (RtspSrvrApp_Start(hRtspSrvrApp) != 0)
	{
		fprintf(stderr, "RtspSrvrApp_Start error!\n");
		RtspSrvrApp_Release(&hRtspSrvrApp);
		hRtspSrvrApp = NULL;
		return -1;
	}

	return 0;
}

int RTSPService_Stop()
{
	if (!hRtspSrvrApp)
	{
		return -1;
	}

	if (RtspSrvrApp_Stop(hRtspSrvrApp) != 0)
	{
		fprintf(stderr, "RtspSrvrApp_Stop error!\n");
	}

	RtspSrvrApp_Release(&hRtspSrvrApp);
	hRtspSrvrApp = NULL;

	return 0;
}

int RTSPService_GetChannelMasks(int index)
{
	if (index == 0)
		return RtspVideoChannelMask;
	else
		return RtspAudioChannelMask;
}

int RTSPService_GetChannelFirst(int index)
{
	if (index == 0)
		return RtspVideoChannelFirst;
	else
		return RtspAudioChannelFirst;
}
int RtspService_Reconfig(char* szConfigFile)
{
	if (hRtspSrvrApp)
	{
		return RtspSrvrApp_Reconfig(hRtspSrvrApp, szConfigFile, bRtspRunOnTcp);
	}
	else
	{
		return -1;
	}
}

int RTSPService_EventHandler(const char* szCmdFiFoPath, int iChNo, ELMSrcEventType eType)
{
	char host[64] = { 0 };
	pid_t rtsp_pid = getpid();
	MsgContext msg_context;
	sprintf(host, "encoder%d", iChNo);
	msg_context.pszHost = host;
	msg_context.dwHostLen = strlen(host) + 1;
	msg_context.dwDataSize = sizeof(pid_t);
	msg_context.pbyData = (unsigned char *)&rtsp_pid;
	msg_context.bHasResponse = 1;

	switch(eType)
	{
		case letNeedIntra:
			msg_context.pszCmd = "forceIntra";
			msg_context.dwCmdLen = 11;
			break;
		case letNeedConf:
			msg_context.pszCmd = "forceCI";
			msg_context.dwCmdLen = 8;
			break;
		case letBitstrmStart:
			msg_context.pszCmd = "start";
			msg_context.dwCmdLen = 6;
			break;
		case letBitstrmStop:
			msg_context.pszCmd = "stop";
			msg_context.dwCmdLen = 5;
			break;
		default:
			return 0;
	}

	if (MsgBroker_SendMsg(szCmdFiFoPath, &msg_context)) {
		//fprintf(stderr, "%s send %s is not work\n", __FUNCTION__ , msg_context.pszCmd);
		return -1;
	}

	return 0;
}

int RTSPService_Suspend()
{
	TRtspSrvrApp *ptRtspSrvrApp = NULL;
	//unsigned int i = 0;

	if (!hRtspSrvrApp)
	{
		return -1;
	}
	ptRtspSrvrApp = (TRtspSrvrApp*)hRtspSrvrApp;

	if (RtspSrvr_Suspend(ptRtspSrvrApp->hRtspSrvrObj) != 0)
	{
		fprintf(stderr, "RtspSrvr_Suspend error!\n");
		return -1;
	}
	return 0;
}

int RTSPService_Resume()
{
	TRtspSrvrApp *ptRtspSrvrApp = NULL;
	//unsigned int i = 0;

	if (!hRtspSrvrApp)
	{
		return -1;
	}

	ptRtspSrvrApp = (TRtspSrvrApp*)hRtspSrvrApp;

	if (RtspSrvr_Resume(ptRtspSrvrApp->hRtspSrvrObj) != 0)
	{
		fprintf(stderr, "RtspSrvr_Resume error!\n");
		return -1;
	}
	return 0;
}
