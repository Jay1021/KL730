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
#include "ShrdBufSink.h"
#include <LiveMediaSink.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <errno.h>
#include <assert.h>
#include <alloca.h>
#include <string.h>
#include <pthread.h>
#include <sched.h>
#include <sys/time.h>

#include <sync_ring_buffer.h>
#define UBUFFER_HEADERSIZE 256


#define MAKEFOURCC(ch0, ch1, ch2, ch3)  ((unsigned int)(unsigned char)(ch0) | ((unsigned int)(unsigned char)(ch1) << 8) | ((unsigned int)(unsigned char)(ch2) << 16) | ((unsigned int)(unsigned char)(ch3) << 24 ))

#define FOURCC_EXTEND (MAKEFOURCC('E','X','T','D'))
#define FOURCC_AAC4 (MAKEFOURCC('A','A','C','4'))
#define FOURCC_G711 (MAKEFOURCC('G','7','1','1'))
#define FOURCC_G726 (MAKEFOURCC('G','7','2','6'))
#define FOURCC_ULAW (MAKEFOURCC('U','L','A','W'))
#define FOURCC_ALAW (MAKEFOURCC('A','L','A','W'))

typedef struct
{
	TLiveMediaSink		tLiveMediaSink;
	SRB_HANDLE_T*       srb_handle;
	SRB_BUFFER_T        srb_buf;
	unsigned int		bSuspend;
} TShrdBufSink;

int ShrdBufSink_ComposeHeader(TShrdBufSink* ptShrdBufSink __attribute__((unused)), DataBufInfo* ptBufInfo, const TRtpMapInfo* rtp_map_info, const TRtpDataInfo* rtp_data_info)
{
	uint32_t *pHeader = (uint32_t*)(ptBufInfo->pbyHdr);

	pHeader[0] = FOURCC_EXTEND;
	pHeader[1] = rtp_data_info->data_len;		// Length of payload.
	pHeader[2] = rtp_data_info->rtp_timestamp;	// RTP timestamp.
	pHeader[3] = rtp_map_info->dwClockRate;		// Clock rate.
	pHeader[4] = rtp_map_info->dwChannels;		// The number of channel for audio.

	if(strcmp("PCMU", rtp_map_info->szEncodingName) == 0)
	{
		pHeader[5] = FOURCC_G711;	// Codec type (G.711)
		pHeader[6] = FOURCC_ULAW;	// encoding algorithm.
	}
	else if(strcmp("PCMA", rtp_map_info->szEncodingName) == 0)
	{
		pHeader[5] = FOURCC_G711;	// Codec type (G.711)
		pHeader[6] = FOURCC_ALAW;	// encoding algorithm.
	}
	else if(strncmp("G726-", rtp_map_info->szEncodingName, 5) == 0)
	{
		// G726-40, G726-32, G726-24 and G726-16
		pHeader[5] = FOURCC_G726;				// Codec type (G.726)
		pHeader[6] = atoi(rtp_map_info->szEncodingName + 5);	// Bitrate (kbit/s)
	}
#if 0
	else if(strcmp(rtp_map_info->szEncodingName, "mpeg4-generic") == 0)
	{
	}
#endif
	else
	{
		fprintf(stderr, "[%s, %u]: Unsupport codec type.\n", __func__, __LINE__);
		return -1;
	}

	return 0;
}

int ShrdBufSink_SendAndGetBuffer(TShrdBufSink* ptShrdBufSink, DataBufInfo* ptBufInfo)
{
	if(SRB_SendGetWriterBuff(ptShrdBufSink->srb_handle, &ptShrdBufSink->srb_buf) < 0) {
		return -1;
	}

	ptBufInfo->pbyHdr = ptShrdBufSink->srb_buf.buffer;
	ptBufInfo->pbyPayload = ptShrdBufSink->srb_buf.buffer + UBUFFER_HEADERSIZE;
	return 0;
}

int ShrdBufSink_Initial(void** phShrdBufSink, TShrdBufSinkInitOpts *ptInitOpts)
{
	TShrdBufSink* ptShrdBufSink = (TShrdBufSink *)calloc(1, sizeof(TShrdBufSink));
	if (ptShrdBufSink == NULL)
	{
		return -1;
	}
	*phShrdBufSink = ptShrdBufSink;

	ptShrdBufSink->tLiveMediaSink.pfSendAndGetBuf = (PFLMSinkBufCB) ShrdBufSink_SendAndGetBuffer;
	ptShrdBufSink->tLiveMediaSink.pfComposeHeader = (PFLMSinkComposeHeaderCB) ShrdBufSink_ComposeHeader;

	if (ptInitOpts->szSharedBuffer == NULL)
		goto error_handle;

	ptShrdBufSink->srb_handle = SRB_InitWriter(ptInitOpts->szSharedBuffer, ptInitOpts->buf_size, ptInitOpts->num_of_ring_buf);
	if(ptShrdBufSink->srb_handle == NULL)
		goto error_handle;

	memset(&ptShrdBufSink->srb_buf, 0, sizeof(SRB_BUFFER_T));

	return 0;
error_handle:

	ShrdBufSink_Release(phShrdBufSink);
	return -1;
}

int ShrdBufSink_Release(void** phShrdBufSink)
{
	TShrdBufSink *ptShrdBufSink;
	ptShrdBufSink = (TShrdBufSink *)*phShrdBufSink;

	if (ptShrdBufSink->srb_handle)
	{
		SRB_Release(ptShrdBufSink->srb_handle);
		ptShrdBufSink->srb_handle = NULL;
	}
	free(ptShrdBufSink);
	*phShrdBufSink = NULL;

	return 0;
}
