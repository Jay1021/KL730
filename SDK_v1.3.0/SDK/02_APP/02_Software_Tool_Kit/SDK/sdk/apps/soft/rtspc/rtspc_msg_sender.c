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
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <fcntl.h>
#include <errno.h>
#include <ctype.h>
#include <stdarg.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <msg_broker.h>




void print_msg(const char *fmt, ...)
{
	va_list ap;		
	va_start(ap, fmt);
	fprintf(stderr, "[%s] ", "rtspc_msg_sender");
	vfprintf(stderr, fmt, ap);
	va_end(ap);
}

static int build_msg_host_cmd(MsgContext* ptMsgCtx, int* command)
{
	if (!ptMsgCtx)
		return -1;

	ptMsgCtx->bHasResponse = 0;
	ptMsgCtx->pszHost = "rtspc";
	ptMsgCtx->dwHostLen = strlen("rtspc") + 1;
	ptMsgCtx->pszCmd = "command";
	ptMsgCtx->dwCmdLen = strlen("command") + 1;
	ptMsgCtx->dwDataSize = sizeof(int);
	ptMsgCtx->pbyData = (unsigned char*) command;
	print_msg("send command mode %d\n", *command);	
	return 0;
}

int main(int argc, char* argv[])
{
	int ch;
	MsgContext tMsgContext;
	int command;
	
	while ((ch = getopt(argc, argv, "c:")) != -1)
	{
		switch(ch)
		{
			case 'c':
			{
				command = atoi(optarg);				
			} break;

			
			default:
				print_msg("Usage: %s [-c command] 0:connect 1:disconnect\r\n", argv[0]);
				exit(EXIT_FAILURE);
		}
	}

	build_msg_host_cmd(&tMsgContext, &command);
	MsgBroker_SendMsg("/tmp/rtspc/command.fifo", &tMsgContext);

	return 0;
}

