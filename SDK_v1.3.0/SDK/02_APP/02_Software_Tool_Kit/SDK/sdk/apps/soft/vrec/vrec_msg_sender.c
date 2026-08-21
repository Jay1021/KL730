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
#include <stdarg.h>
#include <msg_broker.h>

void print_msg(const char *fmt, ...)
{
	va_list ap;		
	va_start(ap, fmt);
	fprintf(stderr, "[%s] ", "vrec_msg_sender");
	vfprintf(stderr, fmt, ap);
	va_end(ap);
}

int main(int argc, char* argv[])
{
	int ch;
	MsgContext tMsgContext;	
	int PreRec = 0;
	
	while ((ch = getopt(argc, argv, "s:")) != -1)
	{
		switch(ch)
		{
			case 's':
			{
				PreRec = atoi(optarg);
			} break;
							
			default:
				print_msg("Usage: %s [-s 1->Start 0->Stop vrec pre recording]  \r\n", argv[0]);
				exit(EXIT_FAILURE);
		}
	}
	
	if(PreRec > 1)
	{
		PreRec = 0;
		print_msg("Usage: -s possible values are 0/1 setting pre recording off \n");
	}
	tMsgContext.bHasResponse = 0;
	tMsgContext.pszHost = "writer";
	tMsgContext.dwHostLen = strlen("writer") + 1;
	if(PreRec)
	{
		tMsgContext.pszCmd = "StartPreRec";
		tMsgContext.dwCmdLen = strlen("StartPreRec") + 1;
	}else
	{
		tMsgContext.pszCmd = "StopPreRec";
		tMsgContext.dwCmdLen = strlen("StopPreRec") + 1;
	}
	tMsgContext.dwDataSize = 0;
	tMsgContext.pbyData = (unsigned char*) NULL;
	print_msg("Vrec send command \n" );	
	
	MsgBroker_SendMsg("/tmp/vrec/command.fifo", &tMsgContext);
	
	return 0;
}
