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
#include <iniparser.h>

int RtspSrvrApp_LoadConfig(TRtspSrvrApp *ptRtspSrvrApp, const char* pzConfigFile)
{
    dictionary* ini = iniparser_load(pzConfigFile);
    if (!ini)
    {
        printf("load ini file:%s failed\n", pzConfigFile);
        return -1;
    }

	//General Section
	ptRtspSrvrApp->usRtspServerPort = iniparser_getint(ini, "General:port", 554);
	ptRtspSrvrApp->usBlockSize = iniparser_getint(ini, "General:blocksize", 1448);
	ptRtspSrvrApp->usTCPBlockSize = iniparser_getint(ini, "General:tcp_blocksize", 8000);
	ptRtspSrvrApp->max_conn_num = iniparser_getint(ini, "General:max_conn_num", 10);
	ptRtspSrvrApp->conn_timeout = iniparser_getint(ini, "General:conn_timeout", 60);
	ptRtspSrvrApp->bIPv6 = iniparser_getint(ini, "General:ipv6_support", 0);
	ptRtspSrvrApp->bDetectBufOverrun = iniparser_getint(ini, "General:detect_buffer_overrun", 0);
	ptRtspSrvrApp->bSendSpsPpsInRtp = iniparser_getint(ini, "General:send_sps_pps_in_rtp", 1);
	ptRtspSrvrApp->bSendSpsPpsIndividual = iniparser_getint(ini, "General:send_sps_pps_individual", 0);
	const char* str = iniparser_getstring(ini, "General:auth_mode", NULL);
	if (str)
		ptRtspSrvrApp->szAuthMode = strdup(str);
	else
		ptRtspSrvrApp->szAuthMode = strdup("none");

	str = iniparser_getstring(ini, "General:user_name", NULL);
	if (str)
		ptRtspSrvrApp->szUsername = strdup(str);
	else
		ptRtspSrvrApp->szUsername = strdup("none");

	str = iniparser_getstring(ini, "General:password", NULL);
	if (str)
		ptRtspSrvrApp->szPassword = strdup(str);
	else
		ptRtspSrvrApp->szPassword = strdup("none");

	str = iniparser_getstring(ini, "General:rtsps_passwd_path", NULL);
	if (str)
		ptRtspSrvrApp->szPasswdPath = strdup(str);
	else
		ptRtspSrvrApp->szPasswdPath = strdup("none");

	ptRtspSrvrApp->httpserver_type = iniparser_getint(ini, "General:http_server_type", 0);
	str = iniparser_getstring(ini, "General:http_fdipc_sock", NULL);
	if (str)
		ptRtspSrvrApp->szHttpFdipcPath = strdup(str);
	else
		ptRtspSrvrApp->szHttpFdipcPath = strdup("/tmp/rtspsrv_fdipc.sck");

	ptRtspSrvrApp->dwTotalVTrackNum = iniparser_getint(ini, "VideoTrackInfo:total_num", 0);
	ptRtspSrvrApp->dwTotalATrackNum = iniparser_getint(ini, "AudioTrackInfo:total_num", 0);
	ptRtspSrvrApp->dwTotalDTrackNum = iniparser_getint(ini, "MDataTrackInfo:total_num", 0);
	ptRtspSrvrApp->dwTotalAudioBackChannelTrackNum = iniparser_getint(ini, "AudioBackChannelTrackInfo:total_num", 0);
	ptRtspSrvrApp->dwTotalAcsFileNum = iniparser_getint(ini, "StreamInfo:total_num", 0);

	if (ptRtspSrvrApp->dwTotalVTrackNum > 0)
	{
		ptRtspSrvrApp->atVideoSettings = (TLMSrcSettingInfo *)calloc(ptRtspSrvrApp->dwTotalVTrackNum, sizeof(TLMSrcSettingInfo));
		ptRtspSrvrApp->ahVideoSrcs = (void**)calloc(ptRtspSrvrApp->dwTotalVTrackNum, sizeof(void*));
		ptRtspSrvrApp->LiveVideoMSrcInitOpts = (TLiveMSrcInitOpt*)calloc(ptRtspSrvrApp->dwTotalVTrackNum, sizeof(TLiveMSrcInitOpt));
	}

	if (ptRtspSrvrApp->dwTotalATrackNum > 0)
	{
		ptRtspSrvrApp->atAudioSettings = (TLMSrcSettingInfo *)calloc(ptRtspSrvrApp->dwTotalATrackNum, sizeof(TLMSrcSettingInfo));
		ptRtspSrvrApp->ahAudioSrcs = (void**)calloc(ptRtspSrvrApp->dwTotalATrackNum, sizeof(void*));
		ptRtspSrvrApp->LiveAudioMSrcInitOpts = (TLiveMSrcInitOpt*)calloc(ptRtspSrvrApp->dwTotalATrackNum, sizeof(TLiveMSrcInitOpt));
	}

	if (ptRtspSrvrApp->dwTotalDTrackNum > 0)
	{
		ptRtspSrvrApp->atMDataSettings = (TLMSrcSettingInfo *)calloc(ptRtspSrvrApp->dwTotalDTrackNum, sizeof(TLMSrcSettingInfo));
		ptRtspSrvrApp->ahMDataSrcs = (void**)calloc(ptRtspSrvrApp->dwTotalDTrackNum, sizeof(void*));
		ptRtspSrvrApp->LiveMDataMSrcInitOpts = (TLiveMSrcInitOpt*)calloc(ptRtspSrvrApp->dwTotalDTrackNum, sizeof(TLiveMSrcInitOpt));
	}

	if(ptRtspSrvrApp->dwTotalAudioBackChannelTrackNum > 0)
	{
		ptRtspSrvrApp->atAudioBackChannelSettings = (TLMSinkSettingInfo *)calloc(ptRtspSrvrApp->dwTotalAudioBackChannelTrackNum, sizeof(TLMSinkSettingInfo));
		ptRtspSrvrApp->ahAudioBackChannelSinks = (void**)calloc(ptRtspSrvrApp->dwTotalAudioBackChannelTrackNum, sizeof(void*));
		ptRtspSrvrApp->ahAudioBackChannelRtpInfos = (TRtpMapInfo*)calloc(ptRtspSrvrApp->dwTotalAudioBackChannelTrackNum, sizeof(TRtpMapInfo));
	}

	if (ptRtspSrvrApp->dwTotalAcsFileNum > 0)
	{
		ptRtspSrvrApp->atAcsFileInfo = (TAcsFileInfo *)calloc(ptRtspSrvrApp->dwTotalAcsFileNum, sizeof(TAcsFileInfo));
	}

	char keyname[128];
	unsigned int i;
	for (i = 0; i < ptRtspSrvrApp->dwTotalVTrackNum; ++i)
	{
		sprintf(keyname, "VideoTrack%d:path", i);
		str = iniparser_getstring(ini, keyname, NULL);
		if (str)
		{
			ptRtspSrvrApp->LiveVideoMSrcInitOpts[i].szSharedBuffer = ptRtspSrvrApp->atVideoSettings[i].szPath = strdup(str);
			ptRtspSrvrApp->atVideoSettings[i].szMechanism = strdup("sharedbuffer");
			printf("video track%d use mechanism: %s\n", i, ptRtspSrvrApp->atVideoSettings[i].szMechanism);
			printf("video track%d path: %s\n", i, ptRtspSrvrApp->atVideoSettings[i].szPath);
		}

		sprintf(keyname, "VideoTrack%d:command_fifo", i);
		str = iniparser_getstring(ini, keyname, NULL);
		if (str)
		{
			ptRtspSrvrApp->LiveVideoMSrcInitOpts[i].szCmdFiFoPath = ptRtspSrvrApp->atVideoSettings[i].szCmdFiFoPath = strdup(str);
			printf("video track%d cmd fifo: %s\n", i, ptRtspSrvrApp->atVideoSettings[i].szCmdFiFoPath);
		}
	}

	for (i = 0; i < ptRtspSrvrApp->dwTotalATrackNum; ++i)
	{
		sprintf(keyname, "AudioTrack%d:path", i);
		str = iniparser_getstring(ini, keyname, NULL);
		if (str)
		{
			ptRtspSrvrApp->LiveAudioMSrcInitOpts[i].szSharedBuffer = ptRtspSrvrApp->atAudioSettings[i].szPath = strdup(str);
			ptRtspSrvrApp->atAudioSettings[i].szMechanism = strdup("sharedbuffer");
			printf("audio track%d use mechanism: %s\n", i, ptRtspSrvrApp->atAudioSettings[i].szMechanism);
			printf("audio track%d path: %s\n", i, ptRtspSrvrApp->atAudioSettings[i].szPath);
		}

		sprintf(keyname, "AudioTrack%d:command_fifo", i);
		str = iniparser_getstring(ini, keyname, NULL);
		if (str)
		{
			ptRtspSrvrApp->LiveAudioMSrcInitOpts[i].szCmdFiFoPath = ptRtspSrvrApp->atAudioSettings[i].szCmdFiFoPath = strdup(str);
			printf("audio track%d cmd fifo: %s\n", i, ptRtspSrvrApp->atAudioSettings[i].szCmdFiFoPath);
		}
	}

	for (i = 0; i < ptRtspSrvrApp->dwTotalDTrackNum; ++i)
	{
		sprintf(keyname, "MDataTrack%d:path", i);
		str = iniparser_getstring(ini, keyname, NULL);
		if (str)
		{
			ptRtspSrvrApp->LiveMDataMSrcInitOpts[i].szSharedBuffer = ptRtspSrvrApp->atMDataSettings[i].szPath = strdup(str);
			ptRtspSrvrApp->atMDataSettings[i].szMechanism = strdup("sharedbuffer");
			printf("mdata track%d use mechanism: %s\n", i, ptRtspSrvrApp->atMDataSettings[i].szMechanism);
			printf("mdata track%d path: %s\n", i, ptRtspSrvrApp->atMDataSettings[i].szPath);
		}

		sprintf(keyname, "MDataTrack%d:command_fifo", i);
		str = iniparser_getstring(ini, keyname, NULL);
		if (str)
		{
			ptRtspSrvrApp->LiveMDataMSrcInitOpts[i].szCmdFiFoPath = ptRtspSrvrApp->atMDataSettings[i].szCmdFiFoPath = strdup(str);
			printf("mdata track%d cmd fifo: %s\n", i, ptRtspSrvrApp->atMDataSettings[i].szCmdFiFoPath);
		}
	}

	for (i = 0; i < ptRtspSrvrApp->dwTotalAudioBackChannelTrackNum; ++i)
	{
		snprintf(keyname, sizeof(keyname), "AudioBackChannelTrack%d:path", i);
		str = iniparser_getstring(ini, keyname, NULL);
		if (str)
		{
			ptRtspSrvrApp->atAudioBackChannelSettings[i].szPath = strdup(str);
			ptRtspSrvrApp->atAudioBackChannelSettings[i].szMechanism = strdup("sharedbuffer");

			printf("audio back channel track%d use mechanism: %s\n", i, ptRtspSrvrApp->atAudioBackChannelSettings[i].szMechanism);
			printf("audio back channel track%d path: %s\n", i, ptRtspSrvrApp->atAudioBackChannelSettings[i].szPath);
		}

		snprintf(keyname, sizeof(keyname), "AudioBackChannelTrack%d:rtp_encoding_name", i);
		str = iniparser_getstring(ini, keyname, "PCMU");
		ptRtspSrvrApp->ahAudioBackChannelRtpInfos[i].szEncodingName = strdup(str);

		snprintf(keyname, sizeof(keyname), "AudioBackChannelTrack%d:rtp_payload_type", i);
		ptRtspSrvrApp->ahAudioBackChannelRtpInfos[i].dwPayloadType = iniparser_getint(ini, keyname, 0);

		snprintf(keyname, sizeof(keyname), "AudioBackChannelTrack%d:clock_rate", i);
		ptRtspSrvrApp->ahAudioBackChannelRtpInfos[i].dwClockRate = iniparser_getint(ini, keyname, 8000);

		snprintf(keyname, sizeof(keyname), "AudioBackChannelTrack%d:channels", i);
		ptRtspSrvrApp->ahAudioBackChannelRtpInfos[i].dwChannels = iniparser_getint(ini, keyname, 1);

		printf("audio back channel track%d: payload type = %d, encoding name = %s, clock rate = %d, channels = %d\n", i, ptRtspSrvrApp->ahAudioBackChannelRtpInfos[i].dwPayloadType, ptRtspSrvrApp->ahAudioBackChannelRtpInfos[i].szEncodingName, ptRtspSrvrApp->ahAudioBackChannelRtpInfos[i].dwClockRate, ptRtspSrvrApp->ahAudioBackChannelRtpInfos[i].dwChannels);
	}

	for (i = 0; i < ptRtspSrvrApp->dwTotalAcsFileNum; ++i)
	{
		sprintf(keyname, "Stream%d:accessname", i);
		str = iniparser_getstring(ini, keyname, NULL);
		if (str)
			ptRtspSrvrApp->atAcsFileInfo[i].szAccessName = strdup(str);

		sprintf(keyname, "Stream%d:videotrack", i);
		ptRtspSrvrApp->atAcsFileInfo[i].iVTrackNo = iniparser_getint(ini, keyname, -1);

		sprintf(keyname, "Stream%d:audiotrack", i);
		ptRtspSrvrApp->atAcsFileInfo[i].iATrackNo = iniparser_getint(ini, keyname, -1);

		sprintf(keyname, "Stream%d:mdatatrack", i);
		ptRtspSrvrApp->atAcsFileInfo[i].iDTrackNo = iniparser_getint(ini, keyname, -1);

		sprintf(keyname, "Stream%d:audiobackchanneltrack", i);
		ptRtspSrvrApp->atAcsFileInfo[i].iAudioBackChannelTrackNo = iniparser_getint(ini, keyname, -1);

		sprintf(keyname, "Stream%d:multicast", i);
		ptRtspSrvrApp->atAcsFileInfo[i].bMltcstEnable = iniparser_getint(ini, keyname, 0);
		if (ptRtspSrvrApp->atAcsFileInfo[i].bMltcstEnable)
		{
			sprintf(keyname, "Stream%d:multicast_ipaddr", i);
			str = iniparser_getstring(ini, keyname, NULL);
			if (str)
				ptRtspSrvrApp->atAcsFileInfo[i].szMltcstIP = strdup(str);

			sprintf(keyname, "Stream%d:multicast_ttl", i);
			ptRtspSrvrApp->atAcsFileInfo[i].byMltcstTTL = iniparser_getint(ini, keyname, 15);

			sprintf(keyname, "Stream%d:multicast_vport", i);
			ptRtspSrvrApp->atAcsFileInfo[i].usMltcstVideoPort = iniparser_getint(ini, keyname, 0);

			sprintf(keyname, "Stream%d:multicast_aport", i);
			ptRtspSrvrApp->atAcsFileInfo[i].usMltcstAudioPort = iniparser_getint(ini, keyname, 0);

			sprintf(keyname, "Stream%d:multicast_mport", i);
			ptRtspSrvrApp->atAcsFileInfo[i].usMltcstMDataPort = iniparser_getint(ini, keyname, 0);

			sprintf(keyname, "Stream%d:multicast_bcport", i);
			ptRtspSrvrApp->atAcsFileInfo[i].usMltcstAudioBackChannelPort = iniparser_getint(ini, keyname, 0);
		}

		printf("stream%d access file: %s, video track %d, audio track %d, mdata track %d, audio back channel %d\n",
				i, ptRtspSrvrApp->atAcsFileInfo[i].szAccessName,
				ptRtspSrvrApp->atAcsFileInfo[i].iVTrackNo,
				ptRtspSrvrApp->atAcsFileInfo[i].iATrackNo,
				ptRtspSrvrApp->atAcsFileInfo[i].iDTrackNo,
				ptRtspSrvrApp->atAcsFileInfo[i].iAudioBackChannelTrackNo);
		if (!ptRtspSrvrApp->atAcsFileInfo[i].szMltcstIP)
		{
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wformat-overflow"
			printf("multicst ip %s, ttl %hhu, video port %hu, audio port %hu, mdata port %hu\n",
					ptRtspSrvrApp->atAcsFileInfo[i].szMltcstIP,
					ptRtspSrvrApp->atAcsFileInfo[i].byMltcstTTL,
					ptRtspSrvrApp->atAcsFileInfo[i].usMltcstVideoPort,
					ptRtspSrvrApp->atAcsFileInfo[i].usMltcstAudioPort,
					ptRtspSrvrApp->atAcsFileInfo[i].usMltcstMDataPort);
#pragma GCC diagnostic pop
		}
	}

	iniparser_freedict(ini);
	return 0;
}

