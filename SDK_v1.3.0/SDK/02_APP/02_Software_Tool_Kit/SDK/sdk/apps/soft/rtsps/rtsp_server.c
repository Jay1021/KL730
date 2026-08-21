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
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <stdlib.h>
#include "RtspSrvrApp.h"
#include "SRBSrc.h"
#include "SCMSrc.h"
#include "msg_broker.h"
#include "vmf_log.h"

#define RTSPSERVER_DEFAULT_CONFIG_FILE		"stream_server_config.ini"
#define RTSP_CMD_FIFO 	"/tmp/rtsp_command.fifo"
#define RTSP_HOST_NAME          "rtsps"
#define CMD_CHANGE_CONFIG       "ChangeConfig"

typedef enum rtsp_server_command_type
{
	rscServerShutDown,
	rscReloadConfigFile,
	rscNoCommand
} ERtspServerCmnd;

typedef enum
{
	SRB,
	SCM
} MEM_TYPE;

int g_iCommand=rscNoCommand;
static int g_bTerminate = 0;

void rtsp_server_sighandler(int signo)
{
	printf("[rtsp_server] receive SIGNAL: %d\n", signo);
	if (signo == SIGHUP)
	{
		g_iCommand = rscReloadConfigFile;
	}
	else
	{		
		g_bTerminate = 1;
	}
}

/*void rtsp_server_signal(int signum, void (*handler)(int))
{
	struct sigaction sigaInst;

	sigaInst.sa_flags = 0;
	sigfillset(&sigaInst.sa_mask);
	sigaInst.sa_handler = handler;

	sigaction(signum, &sigaInst, NULL);
}*/

void print_usage(void)
{
	fprintf(stderr,	"Usage:\n"
					"    RtspSrvrApp [-D] [-c config_file][-h][-t mode]\n"
					"Options:\n"
					"    -D                 Run as Daemon\n"
					"    -c config_file     Configuration file of Rtsp Server\n"
					"    -t 0/1             0(SRB mode)/1(SCM mode)\n"
					"    -h                 This help\n");
}

void rtsp_msg_callback(MsgContext* msg_context, void* user_data __attribute__((__unused__)))
{
	if( !strcasecmp(msg_context->pszHost, SR_MODULE_NAME) ){
		if( !strcasecmp(msg_context->pszCmd, SUSPEND_CMD) ) {
			RTSPService_Suspend(); //! suspend

			MsgBroker_SuspendAckMsg();
		}else if( !strcasecmp(msg_context->pszCmd, RESUME_CMD) ) {
			RTSPService_Resume(); //! resume	

		}
	} else if (!strcasecmp(msg_context->pszHost, RTSP_HOST_NAME)) {
		if (!strcasecmp(msg_context->pszCmd, CMD_CHANGE_CONFIG))
		{
			char config_file[256];
			memcpy(config_file, msg_context->pbyData, msg_context->dwDataSize);
			config_file[msg_context->dwDataSize] = 0;
			printf("[RTSP] Change Configuration to %s\n", config_file);
			RtspService_Reconfig(config_file);
		}
	}

	if (msg_context->bHasResponse)
		msg_context->dwDataSize = 0;
}

int main(int argc, char *argv[])
{
	// void* hRtspSrvrApp;
	unsigned int bIsDaemon = 0;
	char* szConfigFile=NULL;
	int		iUseDefaultConfigFile=0;
	int		i;
	int     bTcpOnly = 0;
	MEM_TYPE eType = SRB;

	while ((i=getopt(argc, argv, "Dc:t:hT")) != -1) {
		switch(i) {
		case 'D':
			bIsDaemon = 1;
			break;
		case 'c':
			szConfigFile = strdup(optarg);
			break;
		case 't':
			eType = (MEM_TYPE)atoi(optarg);
			break;
		case 'T':
			bTcpOnly = 1;
			break;
		case 'h':
		default:
			print_usage();
			goto exit_program_1;
		}
	}	
	/* run as Daemon*/
	if (bIsDaemon)
		daemon(1, 1);

	if (szConfigFile == NULL) {
		iUseDefaultConfigFile = 1;
		szConfigFile = RTSPSERVER_DEFAULT_CONFIG_FILE;
	}

	signal(SIGINT, rtsp_server_sighandler);
	signal(SIGHUP, rtsp_server_sighandler);
	signal(SIGTERM, rtsp_server_sighandler);
	//signal(SIGSEGV, rtsp_server_sighandler);
	signal(SIGPIPE, SIG_IGN);

	rtsp_service_initopt_t opt;
	opt.bTcpOnly = bTcpOnly;
	opt.szConfigFile = szConfigFile;
	switch (eType) {
	case SRB:
		opt.shrdbuf_src_init_func = SSMBufSrc_Initial;
		opt.shrdbuf_src_release_func = SSMBufSrc_Release;
		opt.live_msrc_buf_init = SSMBufSrc_Initial_Wrapper;
		opt.live_msrc_buf_release = SSMBufSrc_Release;
		break;
	case SCM:
		opt.shrdbuf_src_init_func = SCMBufSrc_Initial;
		opt.shrdbuf_src_release_func = SCMBufSrc_Release;
		opt.live_msrc_buf_init = SCMBufSrc_Initial_Wrapper;
		opt.live_msrc_buf_release = SCMBufSrc_Release;
		break;
	default:
		goto exit_program_1;
		break;
	}

	RTSPService_Start(&opt);

	MsgBroker_RegisterMsg(RTSP_CMD_FIFO);
	MsgBroker_Run(RTSP_CMD_FIFO, rtsp_msg_callback, NULL, &g_bTerminate);
	MsgBroker_UnRegisterMsg();

	RTSPService_Stop();

exit_program_1:
	if (szConfigFile && !iUseDefaultConfigFile)
		free(szConfigFile);

	return 0;
}
