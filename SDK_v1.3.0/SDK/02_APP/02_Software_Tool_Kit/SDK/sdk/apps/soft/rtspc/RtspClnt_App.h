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


#ifndef __RTSP_CLIENT_APP__
#define __RTSP_CLIENT_APP__

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <sys/time.h>
#include <semaphore.h>

#include "rtspc_common.h"
#include "sync_ring_buffer.h"
#include "sync_shared_memory.h"
#include <video_display.h>


#define VMF_VENC_OUTPUT_SRB_HEADER		256           //! SRB header size
#define VMF_VENC_OUTPUT_SRB_CONF		(256+512)           //! SRB header size
#define BUFHDR_SIZE     256
#define BUFFER_SIZE     (2560*1920)

typedef struct rtsp_client_app_conf
{
    DWORD   dwId;
    DWORD   dwTMode;    //transport mode
    DWORD   dwMMode;    //media mode
    DWORD	dwVocWidth;
    DWORD	dwVocHeight;
    DWORD	dwVocStride;
    DWORD   dwEncWidth;
    DWORD   dwEncHeight;
    DWORD   dwEncFps;
    char    *szURL;
    char    *szUsername;
    char    *szPassword;
    char    *szIspPath;
    BOOL    bDump;
    char    *szVFile;
    char    *szAFile;
	char    *szUserDefineVFile;
    unsigned int bReceiveOnly;
    VMF_VDISP_FRAME_MODE eFrameMode;
    VMF_VDISP_VOC_ID eVocID;
} TRcAppConf;

struct rtsp_client_app
{
    //conf info
    DWORD           dwId;
    DWORD           dwTMode;
    DWORD           dwMMode;
    char            *szURL;
    char            *szUsername;
    char            *szPassword;
    char            *szIspPath;
    BOOL            bDump;
    FILE            *pfV;
    FILE            *pfA;
	//app data
	DWORD           dwACount;
	DWORD           dwVCount;
	DWORD           dwVRelTimes;
	DWORD           dwARelTimes;
    DWORD           dwMRelTimes;
	DWORD           dwVFrameSize;
	DWORD           dwVByteRate;
	BOOL            bCountV;
	BOOL            bCountA;
	struct timeval  tvVFps;
	struct timeval  tvAFps;
    HANDLE          hRtspClnt;
    BYTE            abyVHdrBuf[BUFHDR_SIZE];
    BYTE*           abyVBuf;
    BYTE            abyABufHdr[BUFHDR_SIZE];
    BYTE            abyABuf[BUFFER_SIZE];
    BYTE            abyMBufHdr[BUFHDR_SIZE];
    BYTE            abyMBuf[BUFFER_SIZE];
	//handle stream and decode and display
	DWORD           dwRingSize;
	DWORD			dwVType;
    DWORD           dwVWidth;
    DWORD           dwVHeight;
    DWORD           dwVRsWidth;
    DWORD           dwVRsHeight;
    DWORD           dwVRsStride;
    DWORD           dwVFps;
    BYTE            abyVConf[VMF_VENC_OUTPUT_SRB_CONF];
    pthread_t		tVideoReaderTid;
    SRB_HANDLE_T	*ptVideoWriter;
    SRB_HANDLE_T	*ptVideoReader;
    SRB_BUFFER_T 	tVideoWriterSrbBuf;
	SSM_HANDLE_T	*ptDecSsmReaderHandle;
	pthread_t 		tResizeVocTid;
	BOOL            bUserDisplay;
    BYTE*           pbyUserVBuf;
    BYTE*           pbyUserPBuf;
    unsigned int    bReceiveOnly;
    VMF_VDISP_FRAME_MODE eFrameMode;
    VMF_VDISP_VOC_ID eVocID;
};

typedef struct rtsp_client_app TRcApp;

TRcApp *rcapp_new(TRcAppConf *ptConf);
void rcapp_delete(TRcApp *ptRcApp);
SCODE rcapp_connect(TRcApp *ptRcApp);
SCODE rcapp_disconnect(TRcApp *ptRcApp);
SCODE rcap_init_voc(TRcApp *ptRcApp);
#endif//__RTSP_CLIENT_APP__

