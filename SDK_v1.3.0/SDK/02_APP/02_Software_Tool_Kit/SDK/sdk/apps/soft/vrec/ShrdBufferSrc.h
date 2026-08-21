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

#ifndef __SHRD_BUFFER_SOURCE_H__
#define __SHRD_BUFFER_SOURCE_H__

#include <sync_ring_buffer.h>
#include <shared_compact_memory.h>
#define UBUFFER_HEADERSIZE	256
#define CMD_FIFO_PATH_LEN	256

#include <avicontainer.h>
#include <mp4container.h>

#ifndef MAKEFOURCC
#define MAKEFOURCC(ch0, ch1, ch2, ch3)  ((unsigned int)(unsigned char)(ch0) | ((unsigned int)(unsigned char)(ch1) << 8) | ((unsigned int)(unsigned char)(ch2) << 16) | ((unsigned int)(unsigned char)(ch3) << 24 ))
#endif
#define FOURCC_CONF (MAKEFOURCC('C','O','N','F'))
#define FOURCC_H265 (MAKEFOURCC('H','2','6','5'))

typedef enum
{
    letNeedIntra,
    letNeedConf,
    letBitstrmStart,
    letBitstrmStop
} ESrcEventType;

typedef struct
{
	char* szSharedBuffer;
	char* szCmdFiFoPath;
} TShrdBufSrcInitOpts;

typedef struct sharedbuffer_source
{
	int	iChNo;
	char szCmdFiFoPath[256];
    SRB_HANDLE_T*       srb_handle;
    SRB_BUFFER_T        srb_buf;
	SCM_HANDLE_T*		scm_handle;
	SCM_BUFFER_T		scm_buf;
} TShrdBufSrc;

typedef struct
{
	unsigned char* pbyHdr;
	unsigned char* pbyPayload;
} DataBufInfo;

typedef enum
{
	SRB,
	SCM
} MEM_TYPE;

extern MEM_TYPE g_eType;

//int ShrdBufferSrc_GetFd(HANDLE hShrdBufSrc);
int ShrdBufferSrc_Initial(void** phShrdBufSrc, TShrdBufSrcInitOpts *ptInitOpts);
int ShrdBufferSrc_Release(void** phShrdBufSrc);
int ShrdBufferSrc_GetBuffer(void* hShrdBufSrc, DataBufInfo* ptUBuffInfo);
int ShrdBufferSrc_ReleaseBuffer(void* hShrdBufSrc);
int ShrdBufferSrc_EventHandler(void* hShrdBufSrc, ESrcEventType eType);
int ShrdBufSrc_WakeUpToTerminate(void* hShrdBufSrc);
int ShrdBufferSrc_ClearWriteBuffer(void* hShrdBufSrc);

#endif // __SHRD_BUFFER_SOURCE_H__

