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
#include <stdint.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include <sched.h>
#include <sys/time.h>
#include <errno.h>

#include "SCMSrc.h"
#include "frame_info.h"
#include "shared_compact_memory.h"
#include "video_encoder.h"

#define CMD_FIFO_PATH_LEN	64
#define addr2uint(x) (uintptr_t)(void *)(x)

struct TScmBuffSrc
{
	TLiveMediaSrc tLiveMediaSrc;
	int iChNo;
	char szCmdFiFoPath[CMD_FIFO_PATH_LEN];
	SCM_HANDLE_T *scm_handle;
	SCM_BUFFER_T scm_buf;
};

static int SCMBufSrc_EventHandler(void *, ELMSrcEventType);
static int SCMBufSrc_ReleaseAndGetBuffer(void*, DataBufInfo *);
static int SCMBufSrc_ReleaseBuffer(void*, DataBufInfo *);
static int SCMBufSrc_WakeUpToTerminate(void *);

int SCMBufSrc_EventHandler(void *pScmBuffSrc, ELMSrcEventType eType)
{
	TScmBuffSrc *ptScmBuffSrc = pScmBuffSrc;

	if (!ptScmBuffSrc)
		return -1;

	return RTSPService_EventHandler(ptScmBuffSrc->szCmdFiFoPath, ptScmBuffSrc->iChNo, eType);
}

int SCMBufSrc_ReleaseAndGetBuffer(void *pScmBuffSrc, DataBufInfo *ptBufInfo)
{
	TScmBuffSrc *ptScmBuffSrc = pScmBuffSrc;
	uint32_t dwFourCC = 0;

	if (!ptScmBuffSrc || !ptScmBuffSrc->scm_handle || !ptBufInfo)
		return -1;

	if (SCM_ReturnReceiveReaderBuff(ptScmBuffSrc->scm_handle, &ptScmBuffSrc->scm_buf) || !ptScmBuffSrc->scm_buf.pbyVirtAddr)
		return -1;

	if ((dwFourCC = *(unsigned int *) ptScmBuffSrc->scm_buf.pbyVirtAddr) != VMF_FOURCC_CONF) {
		ptBufInfo->pbyHdr = ptScmBuffSrc->scm_buf.pbyVirtAddr;
		ptBufInfo->pbyPayload = ptScmBuffSrc->scm_buf.pbyVirtAddr + VMF_VENC_OUTPUT_SCM_HEADER;
		return 1;
	} else {
		ptBufInfo->pbyPayload = ptScmBuffSrc->scm_buf.pbyVirtAddr + (2 * sizeof(unsigned int));
		return 0;
	}
}

int SCMBufSrc_ReleaseBuffer(void *pScmBuffSrc, DataBufInfo *ptBufInfo __attribute__((unused)))
{
	TScmBuffSrc *ptScmBuffSrc = pScmBuffSrc;

	if (!ptScmBuffSrc || !ptScmBuffSrc->scm_handle)
		return -1;

	SCM_ReturnReaderBuff(ptScmBuffSrc->scm_handle, &ptScmBuffSrc->scm_buf);

	return 0;
}

int SCMBufSrc_WakeUpToTerminate(void *pScmBuffSrc)
{
	TScmBuffSrc *ptScmBuffSrc = pScmBuffSrc;

	if (!ptScmBuffSrc || !ptScmBuffSrc->scm_handle)
		return -1;

	SCM_WakeupReader(ptScmBuffSrc->scm_handle);

	return 0;
}

int SCMBufSrc_Initial_Wrapper(void **ppScmBuffSrc, char *szSharedBuffer, char *szCmdFiFoPath)
{
	TShrdBufSrcInitOpts tInitOpts;
	tInitOpts.szSharedBuffer = szSharedBuffer;
	tInitOpts.szCmdFiFoPath = szCmdFiFoPath;
	return SCMBufSrc_Initial(ppScmBuffSrc, &tInitOpts);
}

int SCMBufSrc_Initial(void **ppScmBuffSrc, TShrdBufSrcInitOpts *ptInitOpts)
{
	char *pcAt = NULL;
	int iLen = 0;
	TScmBuffSrc *ptScmBuffSrc = NULL;

	if (!ppScmBuffSrc || !ptInitOpts || !ptInitOpts->szSharedBuffer || !ptInitOpts->szCmdFiFoPath)
		goto exit;

	ptScmBuffSrc = calloc(1, sizeof *ptScmBuffSrc);
	if (!ptScmBuffSrc)
		goto exit;

	*ppScmBuffSrc = ptScmBuffSrc;

	ptScmBuffSrc->scm_handle = SCM_InitReader(ptInitOpts->szSharedBuffer);
	if(!ptScmBuffSrc->scm_handle)
		goto exit;

	ptScmBuffSrc->scm_buf = SCM_BUFFER_T_DEFAULT;

	// Create command fifo
	memset(ptScmBuffSrc->szCmdFiFoPath, 0 , CMD_FIFO_PATH_LEN);
	pcAt = index(ptInitOpts->szCmdFiFoPath, '@');
	iLen = pcAt ? (addr2uint(pcAt) - addr2uint(ptInitOpts->szCmdFiFoPath)) : CMD_FIFO_PATH_LEN;
	ptScmBuffSrc->iChNo = (CMD_FIFO_PATH_LEN - iLen) >= 3 ? atoi(pcAt + 1) : 0;
	strncpy(ptScmBuffSrc->szCmdFiFoPath, ptInitOpts->szCmdFiFoPath, iLen);

	ptScmBuffSrc->tLiveMediaSrc.pfReleaseAndGetBuf = SCMBufSrc_ReleaseAndGetBuffer;
	ptScmBuffSrc->tLiveMediaSrc.pfReleaseBuf = SCMBufSrc_ReleaseBuffer;
	ptScmBuffSrc->tLiveMediaSrc.pfEvntHandler = SCMBufSrc_EventHandler;
	ptScmBuffSrc->tLiveMediaSrc.pfWakeUpToTerminate = SCMBufSrc_WakeUpToTerminate;

	return 0;

exit:
	SCMBufSrc_Release(ppScmBuffSrc);
	return -1;
}

int SCMBufSrc_Release(void **ppScmBuffSrc)
{
	TScmBuffSrc **pptScmBuffSrc = (void *)ppScmBuffSrc;

	if (!pptScmBuffSrc)
		return -1;

	if (*pptScmBuffSrc) {
		if ((*pptScmBuffSrc)->scm_handle) {
			SCM_Release((*pptScmBuffSrc)->scm_handle);
			(*pptScmBuffSrc)->scm_handle = NULL;
		}
		free(*pptScmBuffSrc);
		*pptScmBuffSrc = NULL;
	}

	return 0;
}
