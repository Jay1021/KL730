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
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include <sched.h>
#include <sys/time.h>
#include <errno.h>

#include <sync_ring_buffer.h>
#include <SRBSrc.h>

#include <video_encoder.h>


#define UBUFFER_HEADERSIZE	256
#define CMD_FIFO_PATH_LEN	256

struct TShrdBufSrc
{
	TLiveMediaSrc		tLiveMediaSrc;
	int					iChNo;
	char 				szCmdFiFoPath[CMD_FIFO_PATH_LEN];
	SRB_HANDLE_T*       srb_handle;
	SRB_BUFFER_T        srb_buf;
#ifdef DEBUG
	unsigned int		seq_num;
#endif
};

static inline int SSMBufSrc_EventHandler(TShrdBufSrc *ptShrdBufSrc, int eType)
{
	return RTSPService_EventHandler(ptShrdBufSrc->szCmdFiFoPath, ptShrdBufSrc->iChNo, eType);
}

static inline int SSMBufSrc_ReleaseAndGetBuffer(TShrdBufSrc* ptShrdBufSrc, DataBufInfo* ptBufInfo)
{
	if(ptShrdBufSrc->srb_handle)
	{
		if (SRB_ReturnReceiveReaderBuff(ptShrdBufSrc->srb_handle, &ptShrdBufSrc->srb_buf) < 0)
			return -1;

		if (*(((unsigned int*)ptShrdBufSrc->srb_buf.buffer)) != 0x464e4f43) //! 0x464e4f43 == VMF_FOURCC_CONF
		{			
#ifdef DEBUG
		VMF_VENC_STREAM_DATA_HDR* data_hdr = (VMF_VENC_STREAM_DATA_HDR*) ptShrdBufSrc->srb_buf.buffer;
		if (data_hdr->dwSeqNum - ptShrdBufSrc->seq_num > 1) {
			printf("[%s, %d] Frame skipped, data_hdr->dwSeqNum(%u), ptShrdBufSrc->seq_num(%u)\n", __func__, __LINE__, data_hdr->dwSeqNum, ptShrdBufSrc->seq_num);
		}
		ptShrdBufSrc->seq_num = data_hdr->dwSeqNum;
#endif
			ptBufInfo->pbyHdr = ptShrdBufSrc->srb_buf.buffer;
			ptBufInfo->pbyPayload = ptShrdBufSrc->srb_buf.buffer + UBUFFER_HEADERSIZE;
			return 1;
		}

		//FOURCC_CONF data
		ptBufInfo->pbyPayload = ptShrdBufSrc->srb_buf.buffer + 8;
		//printf("[%s] Get conf data: 0x%08x \n", __func__, *(((unsigned int*)ptBufInfo->pbyPayload)));

		return 0;
	}

	return -1;
}

static inline int SSMBufSrc_ReleaseBuffer(TShrdBufSrc* ptShrdBufSrc, DataBufInfo* ptBufInfo __attribute__((unused)))
{
	if(ptShrdBufSrc->srb_handle)
	{
		SRB_ReturnReaderBuff(ptShrdBufSrc->srb_handle, &ptShrdBufSrc->srb_buf);
	}
	else
	{
		return -1;
	}

	return 0;
}

static inline int SSMBufSrc_WakeUpToTerminate(TShrdBufSrc* ptShrdBufSrc)
{
	if (ptShrdBufSrc->srb_handle)
		SRB_WakeupReader(ptShrdBufSrc->srb_handle);

	return 0;
}

int SSMBufSrc_Release(void** phShrdBufSrc)
{
	TShrdBufSrc *ptShrdBufSrc;
	ptShrdBufSrc = (TShrdBufSrc *)*phShrdBufSrc;

	if (ptShrdBufSrc->srb_handle)
	{
		SRB_Release(ptShrdBufSrc->srb_handle);
		ptShrdBufSrc->srb_handle = NULL;
	}

	free(ptShrdBufSrc);
	*phShrdBufSrc = NULL;

	return 0;
}

int SSMBufSrc_Initial(void** phShrdBufSrc, TShrdBufSrcInitOpts *ptInitOpts)
{
	TShrdBufSrc* ptShrdBufSrc = (TShrdBufSrc *)calloc(1, sizeof(TShrdBufSrc));
	if (ptShrdBufSrc == NULL)
	{
		return -1;
	}
	*phShrdBufSrc = ptShrdBufSrc;

	ptShrdBufSrc->tLiveMediaSrc.pfReleaseAndGetBuf = (PFLMSrcBufCB) SSMBufSrc_ReleaseAndGetBuffer;
	ptShrdBufSrc->tLiveMediaSrc.pfReleaseBuf = (PFLMSrcBufCB) SSMBufSrc_ReleaseBuffer;
	ptShrdBufSrc->tLiveMediaSrc.pfEvntHandler = (PFLMSrcEvntCB) SSMBufSrc_EventHandler;
	ptShrdBufSrc->tLiveMediaSrc.pfWakeUpToTerminate = (PFLMSrcWakeUpToTerminate) SSMBufSrc_WakeUpToTerminate;
	if (ptInitOpts->szSharedBuffer == NULL)
		goto error_handle;

	ptShrdBufSrc->srb_handle = SRB_InitReader(ptInitOpts->szSharedBuffer);
	if(ptShrdBufSrc->srb_handle == NULL) goto error_handle;

	memset(&ptShrdBufSrc->srb_buf, 0, sizeof(SRB_BUFFER_T));

	memset(ptShrdBufSrc->szCmdFiFoPath, 0 , 256);
	// Create command fifo
	if (ptInitOpts->szCmdFiFoPath != NULL)
	{
		char* pcTmp;

		if ((pcTmp=strstr(ptInitOpts->szCmdFiFoPath, "@")) != NULL)
		{
			int	iPathLen;

			ptShrdBufSrc->iChNo	= atoi(++pcTmp);
			iPathLen			= pcTmp-ptInitOpts->szCmdFiFoPath-1;
			memcpy(ptShrdBufSrc->szCmdFiFoPath, ptInitOpts->szCmdFiFoPath, iPathLen);
			ptShrdBufSrc->szCmdFiFoPath[iPathLen] = '\0';
		}
		else
		{
			ptShrdBufSrc->iChNo	= 0;
			snprintf(ptShrdBufSrc->szCmdFiFoPath, CMD_FIFO_PATH_LEN, "%s", ptInitOpts->szCmdFiFoPath);
			ptShrdBufSrc->szCmdFiFoPath[CMD_FIFO_PATH_LEN - 1] = '\0';			
		}
	}

	return 0;
error_handle:
	SSMBufSrc_Release(phShrdBufSrc);
	return -1;
}

int SSMBufSrc_Initial_Wrapper(void** phShrdBufSrc, char* szSharedBuffer, char* szCmdFiFoPath)
{
	TShrdBufSrcInitOpts init_opt;
	init_opt.szSharedBuffer = szSharedBuffer;
	init_opt.szCmdFiFoPath = szCmdFiFoPath;
	return SSMBufSrc_Initial(phShrdBufSrc, &init_opt);
}
