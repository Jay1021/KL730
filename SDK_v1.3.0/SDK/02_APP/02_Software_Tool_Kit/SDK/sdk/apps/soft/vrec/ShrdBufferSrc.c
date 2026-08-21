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
#include <assert.h>
#include <string.h>
#include <stdlib.h>
#include <sys/types.h> 
#include <unistd.h>

#include <msg_broker.h>

#include "ShrdBufferSrc.h"

MEM_TYPE g_eType = SRB;

int ShrdBufferSrc_Initial(void** phShrdBufSrc, TShrdBufSrcInitOpts *ptInitOpts)
{
	TShrdBufSrc					*ptShrdBufSrc;

	assert(phShrdBufSrc && ptInitOpts);

	ptShrdBufSrc = (TShrdBufSrc *)calloc(1, sizeof(TShrdBufSrc));
	if (ptShrdBufSrc == NULL)
	{
		return 0;
	}
	*phShrdBufSrc = ptShrdBufSrc;
	
	if (ptInitOpts->szSharedBuffer == NULL)
		goto error_handle;

	if (SRB == g_eType)
	{
		ptShrdBufSrc->srb_handle = SRB_InitReader(ptInitOpts->szSharedBuffer);
		memset(&ptShrdBufSrc->srb_buf, 0, sizeof(SRB_BUFFER_T));
	} else if (SCM == g_eType)
	{
		ptShrdBufSrc->scm_handle = SCM_InitReader(ptInitOpts->szSharedBuffer);
		ptShrdBufSrc->scm_buf = SCM_BUFFER_T_DEFAULT;
	}

	memset(ptShrdBufSrc->szCmdFiFoPath, 0 , CMD_FIFO_PATH_LEN);
	// Create command fifo
	if (ptInitOpts->szCmdFiFoPath != NULL)
	{
		char* pcTmp;

		if ((pcTmp=strstr(ptInitOpts->szCmdFiFoPath, "@")) != NULL)
		{
			int	iPathLen;

			ptShrdBufSrc->iChNo	= atoi(++pcTmp);
			iPathLen			= pcTmp - ptInitOpts->szCmdFiFoPath - 1;
			memcpy(ptShrdBufSrc->szCmdFiFoPath, ptInitOpts->szCmdFiFoPath, iPathLen);
			ptShrdBufSrc->szCmdFiFoPath[iPathLen] = '\0';
		}
		else
		{
			ptShrdBufSrc->iChNo	= 0;
			snprintf(ptShrdBufSrc->szCmdFiFoPath, CMD_FIFO_PATH_LEN, "%s", ptInitOpts->szCmdFiFoPath);
			ptShrdBufSrc->szCmdFiFoPath[CMD_FIFO_PATH_LEN - 1] = '\0';
		}
		printf("[%s:%d] path name is %s, channel no is %d\n", 
						__func__, __LINE__, ptShrdBufSrc->szCmdFiFoPath, ptShrdBufSrc->iChNo);
	}

	return 1;
error_handle:

	ShrdBufferSrc_Release(phShrdBufSrc);
	return 0;
}

int ShrdBufferSrc_Release(void** phShrdBufSrc)
{
	TShrdBufSrc *ptShrdBufSrc;
	ptShrdBufSrc = (TShrdBufSrc *)*phShrdBufSrc;

	if (SRB == g_eType && ptShrdBufSrc->srb_handle)
	{
		SRB_Release(ptShrdBufSrc->srb_handle);
		ptShrdBufSrc->srb_handle = NULL;
	} else if (SCM == g_eType && ptShrdBufSrc->scm_handle)
	{
		SCM_Release(ptShrdBufSrc->scm_handle);
		ptShrdBufSrc->scm_handle = NULL;
	}
	free(ptShrdBufSrc);
	*phShrdBufSrc = NULL;

	return 1;
}

int ShrdBufferSrc_EventHandler(void* hShrdBufSrc, ESrcEventType eType)
{
	TShrdBufSrc *ptShrdBufSrc = (TShrdBufSrc *)hShrdBufSrc;
	char host[64] = { 0 };
	pid_t connect_pid = getpid();
	MsgContext msg_context;
	sprintf(host, "encoder%d", ptShrdBufSrc->iChNo);
	msg_context.pszHost = host;
	msg_context.dwHostLen = strlen(host) + 1;
	msg_context.dwDataSize = sizeof(pid_t);
	msg_context.pbyData = (unsigned char *)&connect_pid;
	msg_context.bHasResponse = 0;

	switch(eType)
	{
		case letNeedIntra:
			printf("Need Intra\n");
			msg_context.pszCmd = "forceIntra";
			msg_context.dwCmdLen = 11;
			break;
		case letNeedConf:
			printf("Need Conf\n");
			msg_context.pszCmd = "forceCI";
			msg_context.dwCmdLen = 8;
			break;
		case letBitstrmStart:
			printf("Bitstrm start\n");
			msg_context.pszCmd = "start";
			msg_context.dwCmdLen = 6;
			break;
		case letBitstrmStop:
			printf("Bitstrm stop\n");
			msg_context.pszCmd = "stop";
			msg_context.dwCmdLen = 5;
			break;
		default:
			return 0;
	}
	
	if (MsgBroker_SendMsg(ptShrdBufSrc->szCmdFiFoPath, &msg_context))
		return 1;
	return 0;
}

int ShrdBufferSrc_GetBuffer(void* hShrdBufSrc, DataBufInfo *ptBufInfo)
{
	TShrdBufSrc* ptShrdBufSrc = (TShrdBufSrc *)hShrdBufSrc;
	unsigned char *pbyBuffer = NULL;

	if ( (SRB == g_eType && (SRB_ReturnReceiveReaderBuff(ptShrdBufSrc->srb_handle, &ptShrdBufSrc->srb_buf) || !(pbyBuffer = ptShrdBufSrc->srb_buf.buffer)))
		|| (SCM == g_eType && (SCM_ReturnReceiveReaderBuff(ptShrdBufSrc->scm_handle, &ptShrdBufSrc->scm_buf) || !(pbyBuffer = ptShrdBufSrc->scm_buf.pbyVirtAddr))) )
		return 0;

	ptBufInfo->pbyHdr = pbyBuffer;
	if (*(((unsigned int*)pbyBuffer)) != FOURCC_CONF)
	{
		ptBufInfo->pbyPayload = pbyBuffer + UBUFFER_HEADERSIZE;
		return 1;
	}

	//FOURCC_CONF data
	ptBufInfo->pbyPayload = pbyBuffer + 2 * sizeof(unsigned int);

	return 2;
}

int ShrdBufferSrc_ReleaseBuffer(void* hShrdBufSrc)
{
	TShrdBufSrc *ptShrdBufSrc;
	ptShrdBufSrc = (TShrdBufSrc *)hShrdBufSrc;
	if (SRB == g_eType)
		SRB_ReturnReaderBuff(ptShrdBufSrc->srb_handle, &ptShrdBufSrc->srb_buf);
	else if (SCM == g_eType)
		SCM_ReturnReaderBuff(ptShrdBufSrc->scm_handle, &ptShrdBufSrc->scm_buf);

	return 1;
}

int ShrdBufferSrc_ClearWriteBuffer(void* hShrdBufSrc)
{
	TShrdBufSrc *ptShrdBufSrc;
	ptShrdBufSrc = (TShrdBufSrc *)hShrdBufSrc;
	SRB_ClearWriterBuffer(ptShrdBufSrc->srb_handle);
	return 1;
}

int ShrdBufSrc_WakeUpToTerminate(void* hShrdBufSrc)
{
	TShrdBufSrc *ptShrdBufSrc;
	ptShrdBufSrc = (TShrdBufSrc *)hShrdBufSrc;
	if (SRB == g_eType && ptShrdBufSrc->srb_handle)
		SRB_WakeupReader(ptShrdBufSrc->srb_handle);
	else if (SCM == g_eType && ptShrdBufSrc->scm_handle)
		SCM_WakeupReader(ptShrdBufSrc->scm_handle);

    return 1;
}
