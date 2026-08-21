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


#define _GNU_SOURCE
#include <pthread.h>


#include "RtspClnt.h"
#include "RtspClnt_App.h"
#include "ubuffer.h"


#include <mem_broker.h>
#include <video_decoder.h>
#include <video_display.h>
#include <resize.h>
#include <video_encoder.h>
#include <ssm_info.h>
#include <sync_shared_memory.h>

extern BOOL g_bTerminate;
#define DEC_BUF_SIZE (2)

#define addr2uint(x) (uintptr_t)(void *)(x)

static char *g_aszTMode[rctmNum] = {
    "UDP", "TCP", "HTTP", "HTTPS", "Multicase", "Auto"
};

#define SRB_VENC_PIN     "venc_srb_1_rtspc"  //! VMF_VideoEnc Output pin
#define DEC_PIN          "dec_1"       //! 
#define YUV420_ASSIGN_PHY_BUFFER(DSTADDR, SRCADDR, YSIZE, LEN) \
  for (unsigned int i = (0); i < (LEN); i++) { \
    (DSTADDR[i])[0] = (unsigned char *)MemBroker_GetPhysAddr(SRCADDR[i]); \
	(DSTADDR[i])[1] = (unsigned char *)MemBroker_GetPhysAddr(SRCADDR[i] + (YSIZE)); \
	(DSTADDR[i])[2] = (unsigned char *)MemBroker_GetPhysAddr(SRCADDR[i] + (YSIZE) + (YSIZE>>2)); \
  } 

static SCODE rcapp_status_cb(HANDLE hHndl, ERtspClntStatus eStatus);
static SCODE rcapp_video_cb(HANDLE hHndl, TRtspClntUBufInfo *ptUBufInfo);
static SCODE rcapp_video_getbuf_cb(HANDLE hHndl, TRtspClntUBufInfo *ptUBufInfo);
static SCODE rcapp_video_rlsbuf_cb(HANDLE hHndl, TRtspClntUBufInfo *ptUBufInfo);
static SCODE rcapp_video_resetbuf_cb(HANDLE, TRtspClntUBufInfo *);
static SCODE rcapp_audio_cb(HANDLE hHndl, TRtspClntUBufInfo *ptUBufInfo);
static SCODE rcapp_audio_getbuf_cb(HANDLE hHndl, TRtspClntUBufInfo *ptUBufInfo);
static SCODE rcapp_audio_rlsbuf_cb(HANDLE hHndl, TRtspClntUBufInfo *ptUBufInfo);
static SCODE rcapp_mdat_cb(HANDLE hHndl, TRtspClntUBufInfo *ptUBufInfo);
static SCODE rcapp_mdat_getbuf_cb(HANDLE hHndl, TRtspClntUBufInfo *ptUBufInfo);
static SCODE rcapp_mdat_rlsbuf_cb(HANDLE hHndl, TRtspClntUBufInfo *ptUBufInfo);


static void* video_srb_reader(void *pParam);
static void* resize_voc_reader(void *pParam);



static VMF_VDISP_HANDLE_T* init_video_display(int dwWidth, int dwHeight, int dwStride, VMF_VDISP_FRAME_MODE eFrameMode, VMF_VDISP_VOC_ID eVocID)
{
	VMF_VDISP_INITOPT_T tDisplayOpt;
	VMF_VDISP_HANDLE_T* tDisplayHandler;
	memset(&tDisplayOpt, 0, sizeof(VMF_VDISP_INITOPT_T));

	tDisplayOpt.atLayInfo[VMF_VDISP_L0].dwFormat = FOURCC_YM12;
	tDisplayOpt.atLayInfo[VMF_VDISP_L0].dwWidth  = dwWidth;
	tDisplayOpt.atLayInfo[VMF_VDISP_L0].dwHeight = dwHeight;
	tDisplayOpt.atLayInfo[VMF_VDISP_L0].dwStride = dwStride;

	tDisplayOpt.eFrameMode = eFrameMode;
	tDisplayOpt.eVocID = eVocID;

	tDisplayHandler = VMF_VDISP_Init(&tDisplayOpt);
	if (!tDisplayHandler) {
		printf("%s init vdisp failed \n", __func__);
		return NULL;
	} 

	return tDisplayHandler;
}

TRcApp *rcapp_new(TRcAppConf *ptConf)
{
    TRcApp              *ptRcApp;
    TRtspClntInitOpts   tInitOpt={0};

    if(!ptConf) return NULL;

    ptRcApp = (TRcApp*)calloc(1, sizeof(TRcApp));
    if(ptRcApp == NULL)
    {
        printf("[%s:%s:%d] ""alloc fail""\n", __func__, __FILE__, __LINE__);
        return ptRcApp;
    }

    ptRcApp->dwId       = ptConf->dwId;
    ptRcApp->dwTMode    = ptConf->dwTMode;
    ptRcApp->dwMMode    = ptConf->dwMMode;
    ptRcApp->dwVRsWidth = ptConf->dwVocWidth;
	ptRcApp->dwVRsHeight = ptConf->dwVocHeight;
	ptRcApp->dwVRsStride = VMF_64_ALIGN(ptConf->dwVocStride);
    ptRcApp->szURL      = strdup(ptConf->szURL);
    ptRcApp->szUsername = strdup(ptConf->szUsername);
    ptRcApp->szPassword = strdup(ptConf->szPassword);
    ptRcApp->szIspPath  = strdup(ptConf->szIspPath);
    ptRcApp->bDump      = ptConf->bDump;
    ptRcApp->bReceiveOnly = ptConf->bReceiveOnly;
    ptRcApp->eFrameMode = ptConf->eFrameMode;
    ptRcApp->eVocID = ptConf->eVocID;
    ptRcApp->dwVWidth = ptConf->dwEncWidth;
    ptRcApp->dwVHeight = ptConf->dwEncHeight;
    ptRcApp->dwVFps	= ptConf->dwEncFps;

	if(ptConf->szUserDefineVFile) {
		unsigned int userFileSize = (ptRcApp->dwVRsStride*ptRcApp->dwVRsHeight*3)>>1;
		if(NULL == (ptRcApp->pbyUserVBuf=(unsigned char *)MemBroker_GetMemory(userFileSize, VMF_ALIGN_TYPE_DEFAULT))){
			printf("Allocate user define input frame buffer fail !!\n");
			goto error_handle;
		}
		ptRcApp->pbyUserPBuf = MemBroker_GetPhysAddr(ptRcApp->pbyUserVBuf);
		FILE* pfRawdata = NULL;
		pfRawdata = fopen(ptConf->szUserDefineVFile, "r");
		if (!pfRawdata) {
			printf("[%s:%s:%d] ""load user define VOC file %s error""\n", __func__, __FILE__, __LINE__, ptConf->szUserDefineVFile);
			goto error_handle;
		}
		size_t dwSize = fread(ptRcApp->pbyUserVBuf, 1, userFileSize, pfRawdata);
		fclose(pfRawdata);

		if(!dwSize) {
			printf("[%s:%s:%d] ""Read user define VOC file error""\n", __func__, __FILE__, __LINE__);
			goto error_handle;
		}

		MemBroker_CacheCopyBack(ptRcApp->pbyUserVBuf, userFileSize);
	}
	
    if(ptRcApp->bDump == TRUE)
    {
        ptRcApp->pfV = fopen(ptConf->szVFile, "w");
        if(ptRcApp->pfV == NULL)
        {
            printf("[%s:%s:%d] ""open file %s fail""\n", __func__, __FILE__, __LINE__, ptConf->szVFile);
            goto error_handle;
        }
        ptRcApp->pfA = fopen(ptConf->szAFile, "w");
        if(ptRcApp->pfA == NULL)
        {
            printf("[%s:%s:%d] ""open file %s fail""\n", __func__, __FILE__, __LINE__, ptConf->szAFile);
            goto error_handle;
        }
    }

    tInitOpt.hStatusCBContext   = (HANDLE)ptRcApp;
    tInitOpt.hVideoCBContext    = (HANDLE)ptRcApp;
    tInitOpt.hAudioCBContext    = (HANDLE)ptRcApp;
    tInitOpt.hMdatCBContext     = (HANDLE)ptRcApp;

    tInitOpt.pfStatusCB         = rcapp_status_cb;

    tInitOpt.pfVideoCB          = rcapp_video_cb;
    tInitOpt.pfVideoGetBufCB    = rcapp_video_getbuf_cb;
    tInitOpt.pfVideoReleaseBufCB= rcapp_video_rlsbuf_cb;
    tInitOpt.pfVideoResetBufCB	= rcapp_video_resetbuf_cb;

    tInitOpt.pfAudioCB          = rcapp_audio_cb;
    tInitOpt.pfAudioGetBufCB    = rcapp_audio_getbuf_cb;
    tInitOpt.pfAudioReleaseBufCB= rcapp_audio_rlsbuf_cb;

    tInitOpt.pfMdatCB          = rcapp_mdat_cb;
    tInitOpt.pfMdatGetBufCB    = rcapp_mdat_getbuf_cb;
    tInitOpt.pfMdatReleaseBufCB= rcapp_mdat_rlsbuf_cb;
    if(RtspClnt_Initial(&ptRcApp->hRtspClnt, &tInitOpt) != S_OK)
    {
        printf("[%s:%s:%d] ""init rtspclnt fail""\n", __func__, __FILE__, __LINE__);
        goto error_handle;
    }
	
	ptRcApp->dwRingSize = 4;
	unlink("/dev/shm/"SRB_VENC_PIN);
	ptRcApp->ptVideoWriter = SRB_InitWriter(SRB_VENC_PIN, BUFFER_SIZE+VMF_VENC_OUTPUT_SRB_HEADER, ptRcApp->dwRingSize);

	
    return ptRcApp;
error_handle:
    rcapp_delete(ptRcApp);
    return NULL;
}

void rcapp_delete(TRcApp *ptRcApp)
{
    if(!ptRcApp) return;

 	ptRcApp->bUserDisplay = 0;
	
    if(ptRcApp->pfV != NULL)
    {
        fflush(ptRcApp->pfV);
        fclose(ptRcApp->pfV);
    }
    if(ptRcApp->pfA != NULL)
    {
        fflush(ptRcApp->pfA);
        fclose(ptRcApp->pfA);
    }

    if (ptRcApp->tVideoReaderTid) {
    	if (ptRcApp->ptVideoReader) {
			SRB_WakeupReader(ptRcApp->ptVideoReader);
		}
		pthread_join(ptRcApp->tVideoReaderTid, NULL);
	}

    if(ptRcApp->hRtspClnt != NULL)
    {
        RtspClnt_Release(&ptRcApp->hRtspClnt);
    }

    if(ptRcApp->ptVideoWriter)
	    SRB_Release(ptRcApp->ptVideoWriter);
	

    free(ptRcApp->szURL);
    free(ptRcApp->szUsername);
    free(ptRcApp->szPassword);
    free(ptRcApp->szIspPath);
    if(NULL != ptRcApp->pbyUserVBuf)
		MemBroker_FreeMemory(ptRcApp->pbyUserVBuf);
	free(ptRcApp);
}

SCODE rcapp_connect(TRcApp *ptRcApp)
{
    TRtspClntConnOpts   tOpt;

    tOpt.szServerURL    = ptRcApp->szURL;
    tOpt.szUsername     = ptRcApp->szUsername;
    tOpt.szPassword     = ptRcApp->szPassword;
    tOpt.eTransportMode = ptRcApp->dwTMode;
    tOpt.eMediaMode     = ptRcApp->dwMMode;
    RtspClnt_SetConnOptions(ptRcApp->hRtspClnt, &tOpt);

    RtspClnt_Start(ptRcApp->hRtspClnt);
	ptRcApp->bUserDisplay = 0;
    return S_OK;
}
SCODE rcapp_disconnect(TRcApp *ptRcApp)
{
	ptRcApp->bUserDisplay = 1;
	if(!ptRcApp->bReceiveOnly && ptRcApp->ptDecSsmReaderHandle)
		SSM_Reader_Wakeup(ptRcApp->ptDecSsmReaderHandle);
    RtspClnt_Stop(ptRcApp->hRtspClnt);
    return S_OK;
}
static SCODE rcapp_status_cb(HANDLE hHndl, ERtspClntStatus eStatus)
{
	TRcApp *ptApp = (TRcApp*)hHndl;
	
	switch(eStatus)
	{
		case rcsConnecting:
			printf("Client-%u CB status %s connecting...\n", ptApp->dwId, g_aszTMode[ptApp->dwTMode]);
			break;
		case rcsConnected:
			printf("Client-%u CB status connected...\n", ptApp->dwId);
			break;
		case rcsDisconnected:
			printf("Client-%u CB status disconnected...\n", ptApp->dwId);
			break;
		case rcsDisconnecting:
			printf("Client-%u CB status disconnecting...\n", ptApp->dwId);
			break;
		default:
			ptApp->bUserDisplay = 1;
			if(!ptApp->bReceiveOnly)
				SSM_Reader_Wakeup(ptApp->ptDecSsmReaderHandle);
			printf("Client-%u CB status error!\n", ptApp->dwId);
			break;
	}
	return S_OK;
}
static SCODE rcapp_video_cb(HANDLE hHndl, TRtspClntUBufInfo *ptUBufInfo)
{
	TUBuffer	*ptUBuf;
	TRcApp      *ptApp = (TRcApp*)hHndl;

	ptUBuf = (TUBuffer*)ptUBufInfo->pbyUBufHdr;
	if (!ptUBuf)
	{
		printf("%s: pbyUBufHdr is NULL!\n", __func__);
		return S_FAIL;
	}
	
	if(ptUBuf->dwDataType == FOURCC_CONF)
	{
		ptApp->dwVType = ptUBuf->dwFollowingDataType;
		if(ptUBuf->dwFollowingDataType == FOURCC_MP4V)
		{
			TUBufferConfMP4V *ptMp4Conf;
			ptMp4Conf = (TUBufferConfMP4V*)ptUBufInfo->pbyUBufHdr;
			printf("width=%u, height=%u, profile_level=%u\n", ptMp4Conf->dwWidth, ptMp4Conf->dwHeight, ptMp4Conf->dwProfileLevel);
			printf("Client-%u get mp4v conf\n", ptApp->dwId);
		}
        else if(ptUBuf->dwFollowingDataType == FOURCC_JPEG)
        {
            TUBufferConfJPEG *ptJpgConf;
            ptJpgConf = (TUBufferConfJPEG*)ptUBufInfo->pbyUBufHdr;
			printf("width=%u, height=%u\n", ptJpgConf->dwWidth, ptJpgConf->dwHeight);
			printf("Client-%u get jpeg conf\n", ptApp->dwId);
        }
		else if(ptUBuf->dwFollowingDataType == FOURCC_H264)
		{
			TUBufferConfH264 *pt264Conf;
			pt264Conf = (TUBufferConfH264*)ptUBufInfo->pbyUBufHdr;
			if (pt264Conf->dwWidth) ptApp->dwVWidth = pt264Conf->dwWidth;
			if (pt264Conf->dwHeight) ptApp->dwVHeight = pt264Conf->dwHeight;
			if (pt264Conf->dwFps) ptApp->dwVFps = pt264Conf->dwFps;
			printf("width=%u, height=%u fps=%u\n", pt264Conf->dwWidth, pt264Conf->dwHeight, pt264Conf->dwFps);
			printf("Client-%u get h264 conf\n", ptApp->dwId);
		}
		else if(ptUBuf->dwFollowingDataType == FOURCC_H265)
		{
			TUBufferConfH265 *pt265Conf;
			pt265Conf = (TUBufferConfH265*)ptUBufInfo->pbyUBufHdr;
			ptApp->dwVWidth = pt265Conf->dwWidth;
			ptApp->dwVHeight = pt265Conf->dwHeight;
			ptApp->dwVFps = pt265Conf->dwFps;
			printf("width=%u, height=%u fps=%u\n", pt265Conf->dwWidth, pt265Conf->dwHeight, pt265Conf->dwFps);
			printf("Client-%u get h265 conf\n", ptApp->dwId);
		}
		else
		{
			printf("Client-%u get video conf\n", ptApp->dwId);
		}

		if(ptApp->bCountV == FALSE)
		{
			ptApp->bCountV = TRUE;
			gettimeofday(&(ptApp->tvVFps), NULL);

			//unlink("/dev/shm/"SRB_VENC_PIN);
			//ptApp->ptVideoWriter = SRB_InitWriter(SRB_VENC_PIN, BUFFER_SIZE, ptApp->dwRingSize);
			//SRB_SendGetWriterBuff(ptApp->ptVideoWriter, &ptApp->tVideoWriterSrbBuf);

			if(!ptApp->bReceiveOnly) {
				//! stream is start, create thread to handle stream
				if (ptApp->tVideoReaderTid == 0) {	
					pthread_create(&ptApp->tVideoReaderTid, NULL, video_srb_reader, ptApp);	
					pthread_setname_np(ptApp->tVideoReaderTid,"v_srb_reader");
				}
			}
		}
	}

	if(ptUBuf->dwDataType == FOURCC_H264 || ptUBuf->dwDataType == FOURCC_H265 || ptUBuf->dwDataType == FOURCC_MP4V || ptUBuf->dwDataType == FOURCC_JPEG)
	{
		if(ptUBuf->bIsBoundary == FALSE)
		{
			ptApp->dwVFrameSize += ptUBuf->dwSize;
		}
		else
		{
			ptApp->dwVFrameSize += ptUBuf->dwSize;
			//printf("Client-%d V Frame Size: %d bytes\n", ptApp->dwId, ptApp->dwVFrameSize);
			if(ptApp->bCountV == TRUE)
			{
				struct timeval tvNow;
				++ptApp->dwVCount;
				ptApp->dwVByteRate += ptApp->dwVFrameSize;
				gettimeofday(&tvNow, NULL);
				if((tvNow.tv_sec-(ptApp->tvVFps).tv_sec) >= 1)
				{
					time_t tTime;
					char *szTime;

					tTime = time(NULL);
					szTime=strdup(ctime(&tTime));
					szTime[strlen(szTime)-1]=' ';

					(ptApp->tvVFps).tv_sec	= tvNow.tv_sec;
					(ptApp->tvVFps).tv_usec	= tvNow.tv_usec;
					printf("%s, fps = %u, ", szTime, ptApp->dwVCount);
					(ptApp->dwVByteRate > 1000) ? printf("byterate = %u KB\n", ptApp->dwVByteRate/1000) : printf("byterate = %u B\n", ptApp->dwVByteRate);
					ptApp->dwVCount = 0;
					ptApp->dwVByteRate = 0;

					free(szTime);

				}
			}
			else
			{
				printf("[%s:%s:%d] Error\n", __func__, __FILE__, __LINE__);
			}
			ptApp->dwVFrameSize = 0;
		}
	}
//	printf("HdrLen=%lu PldLen=%d\n", ptUBufInfo->dwUBufHdrLen, ptUBufInfo->dwUBufPayloadLen);
	#if 0
	if(ptApp->bDump == TRUE)
	{	//Dump packetage
		if(ptUBufInfo->pbyUBufHdr != NULL && ptUBufInfo->dwUBufHdrLen > 0)
		{
			fwrite(ptUBufInfo->pbyUBufHdr, ptUBufInfo->dwUBufHdrLen, 1, ptApp->pfV);
		}
		if(ptUBufInfo->pbyUBufPayload != NULL && ptUBufInfo->dwUBufPayloadLen > 0)
		{
			fwrite(ptUBufInfo->pbyUBufPayload, ptUBufInfo->dwUBufPayloadLen, 1, ptApp->pfV);
		}
	}
	#else
	{	//Dump H264 streamer
		static unsigned int dwSeqNum = 0;
		if (g_bTerminate) {
			return S_FAIL;
		}
		if (ptUBuf->dwFollowingDataType == FOURCC_H264) {
			if (ptUBufInfo->dwUBufHdrLen > 0) {
				if(ptUBuf->dwDataType == FOURCC_CONF)
				{	//! SPS PPS
					dwSeqNum = 0;
					int remain_length = (int)ptUBufInfo->dwUBufHdrLen - (int)sizeof(TUBufferConfH264);
					if (remain_length > 0) {
						BYTE* pdata = ptUBufInfo->pbyUBufHdr + sizeof(TUBufferConfH264);
						SHORT* pdata_length = (SHORT*)(ptUBufInfo->pbyUBufHdr + sizeof(TUBufferConfH264));

						//! setting header member
						VMF_VENC_H264_STREAM_HDR* hdr = (VMF_VENC_H264_STREAM_HDR*)ptApp->tVideoWriterSrbBuf.buffer;
						hdr->dwConfFourCC = FOURCC_CONF;
						hdr->dwTotalSize = addr2uint(&(((VMF_VENC_H264_STREAM_HDR*)0)->abySpsData)) - 8;
						hdr->dwH264FourCC = FOURCC_H264;
						hdr->dwEncWidth = ptApp->dwVWidth;
						hdr->dwEncHeight = ptApp->dwVHeight;
						hdr->bIsSvc = 0;
						while (remain_length > 0) {
							char nal[4] = {0x00,0x00,0x00,0x01};
							if(ptApp->bDump == TRUE) {
								fwrite(nal, 1, 4, ptApp->pfV);
								fwrite(pdata + 2, *pdata_length, 1, ptApp->pfV);
							}
							//! fill conf data
							hdr->dwTotalSize = hdr->dwTotalSize + *pdata_length + 4;
							if ( (pdata[2]&0x1F) == 7) { //!SPS
								hdr->dwSpsSize = *pdata_length + 4;
								memcpy(ptApp->tVideoWriterSrbBuf.buffer + hdr->dwTotalSize, nal, 4);
								memcpy(ptApp->tVideoWriterSrbBuf.buffer + hdr->dwTotalSize + 4, pdata + 2, *pdata_length);
							}else if( (pdata[2]&0x1F) == 8) { //!PPS
								hdr->dwPpsSize = *pdata_length + 4;
								memcpy(ptApp->tVideoWriterSrbBuf.buffer + hdr->dwTotalSize, nal, 4);
								memcpy(ptApp->tVideoWriterSrbBuf.buffer + hdr->dwTotalSize + 4, pdata + 2, *pdata_length);
							}else {
								printf("%s: H264 Encode Conf get no support type 0x%2x\n", __func__, pdata[2]);
							}

							remain_length = remain_length - *(pdata_length) - 2;
							pdata = pdata + *(pdata_length) + 2;
							pdata_length = (SHORT*)pdata;
						}
						memcpy(ptApp->abyVConf, ptApp->tVideoWriterSrbBuf.buffer, hdr->dwTotalSize + 8);
						MemBroker_CacheFlush(ptApp->tVideoWriterSrbBuf.buffer, hdr->dwTotalSize + 8);
						//SRB_SendGetWriterBuff(ptApp->ptVideoWriter, &ptApp->tVideoWriterSrbBuf);
					}
				}
			}
			if(ptUBufInfo->pbyUBufPayload != NULL && ptUBufInfo->dwUBufPayloadLen > 0)
			{	//! I, P frame
				if(ptUBuf->dwDataType == FOURCC_H264) {
				 	int remain_length = (int)ptUBufInfo->dwUBufPayloadLen;
					if (remain_length) {
						BYTE* pdata = ptUBufInfo->pbyUBufPayload;
						DWORD dwdatalength = *(DWORD*)(ptUBufInfo->pbyUBufPayload);
						VMF_VENC_STREAM_DATA_HDR* hdr = (VMF_VENC_STREAM_DATA_HDR*)ptApp->tVideoWriterSrbBuf.buffer;
						hdr->dwDataBytes = 0;
						while (remain_length > 0) {
							char nal[4] = {0x00,0x00,0x00,0x01};
							if(ptApp->bDump == TRUE) {
								fwrite(nal, 1, 4, ptApp->pfV);
								fwrite(pdata + 4, dwdatalength, 1, ptApp->pfV);
							}
							//! setting header member
							//VMF_VENC_STREAM_DATA_HDR* hdr = (VMF_VENC_STREAM_DATA_HDR*)ptApp->tVideoWriterSrbBuf.buffer;
							hdr->dwFourCC = FOURCC_H264;
							hdr->dwDataBytes += dwdatalength + 4;
							hdr->dwSeqNum = dwSeqNum;
							hdr->dwFrameSec = 1 + (dwSeqNum * (1000000/ptApp->dwVFps))/1000000;
							hdr->dwFrameUSec = (dwSeqNum * (1000000/ptApp->dwVFps))%1000000;
							dwSeqNum++;

							//! fill stream data
							memcpy(ptApp->tVideoWriterSrbBuf.buffer+VMF_VENC_OUTPUT_SRB_HEADER, nal, 4);
							//memcpy(ptApp->tVideoWriterSrbBuf.buffer+VMF_VENC_OUTPUT_SRB_HEADER+4, pdata + 4, *pdata_length);
							//MemBroker_CacheFlush(ptApp->tVideoWriterSrbBuf.buffer, hdr->dwDataBytes+VMF_VENC_OUTPUT_SRB_HEADER);
							//SRB_SendGetWriterBuff(ptApp->ptVideoWriter, &ptApp->tVideoWriterSrbBuf);

							remain_length = remain_length - dwdatalength - 4;
							BYTE* pTmpdata = pdata;
							pdata = pdata + dwdatalength + 4;
							dwdatalength = *(DWORD*)pdata;
							memcpy(pTmpdata, nal, 4);
							//MemBroker_CacheFlush(pTmpdata, 4);
							//if (remain_length != 0)
							//printf("last remain %d. .data length %d \n",remain_length, dwdatalength);
						}
						MemBroker_CacheFlush(ptApp->tVideoWriterSrbBuf.buffer, hdr->dwDataBytes+VMF_VENC_OUTPUT_SRB_HEADER);
					}
				}
			}
		} 
		else if (ptUBuf->dwFollowingDataType == FOURCC_H265) {
			if (ptUBufInfo->dwUBufHdrLen > 0) {
				if(ptUBuf->dwDataType == FOURCC_CONF)
				{	//! VPS SPS PPS
					dwSeqNum = 0;
					int remain_length = (int)ptUBufInfo->dwUBufHdrLen - (int)sizeof(TUBufferConfH265);
					if (remain_length) {
						BYTE* pdata = ptUBufInfo->pbyUBufHdr + sizeof(TUBufferConfH265);
						SHORT* pdata_length = (SHORT*)(ptUBufInfo->pbyUBufHdr + sizeof(TUBufferConfH265));
						//! setting header member
						VMF_VENC_H265_STREAM_HDR* hdr = (VMF_VENC_H265_STREAM_HDR*)ptApp->tVideoWriterSrbBuf.buffer;
						hdr->dwConfFourCC = FOURCC_CONF;
						hdr->dwTotalSize = addr2uint(&(((VMF_VENC_H265_STREAM_HDR*)0)->abyVpsData)) - 8;
						hdr->dwH265FourCC = FOURCC_H265;
						hdr->dwEncWidth = ptApp->dwVWidth;
						hdr->dwEncHeight = ptApp->dwVHeight;
						hdr->bIsSvc = 0;
						while (remain_length > 0) {
							char nal[4] = {0x00,0x00,0x00,0x01};
							if(ptApp->bDump == TRUE) {
								fwrite(nal, 1, 4, ptApp->pfV);
								fwrite(pdata + 2, *pdata_length, 1, ptApp->pfV);
							}
							//! fill conf data
							hdr->dwTotalSize = hdr->dwTotalSize + *pdata_length + 4;
							if ( ((pdata[2]>>1)&0x3F) == 32) { //!VPS
								hdr->dwVpsSize = *pdata_length + 4;
								memcpy(ptApp->tVideoWriterSrbBuf.buffer + hdr->dwTotalSize, nal, 4);
								memcpy(ptApp->tVideoWriterSrbBuf.buffer + hdr->dwTotalSize + 4, pdata + 2, *pdata_length);
							}else if( ((pdata[2]>>1)&0x3F) == 33) { //!SPS
								hdr->dwSpsSize = *pdata_length + 4;
								memcpy(ptApp->tVideoWriterSrbBuf.buffer + hdr->dwTotalSize, nal, 4);
								memcpy(ptApp->tVideoWriterSrbBuf.buffer + hdr->dwTotalSize + 4, pdata + 2, *pdata_length);
							}else if( ((pdata[2]>>1)&0x3F) == 34) { //!PPS
								hdr->dwPpsSize = *pdata_length + 4;
								memcpy(ptApp->tVideoWriterSrbBuf.buffer + hdr->dwTotalSize, nal, 4);
								memcpy(ptApp->tVideoWriterSrbBuf.buffer + hdr->dwTotalSize + 4, pdata + 2, *pdata_length);
							}else {
								printf("%s: H265 Encode Conf get no support type 0x%2x\n", __func__, pdata[2]);
							}

							remain_length = remain_length - *(pdata_length) - 2;
							pdata = pdata + *(pdata_length) + 2;
							pdata_length = (SHORT*)pdata;
						}
						memcpy(ptApp->abyVConf, ptApp->tVideoWriterSrbBuf.buffer, hdr->dwTotalSize + 8);
						MemBroker_CacheFlush(ptApp->tVideoWriterSrbBuf.buffer, hdr->dwTotalSize+8);
						//SRB_SendGetWriterBuff(ptApp->ptVideoWriter, &ptApp->tVideoWriterSrbBuf);
					}
				}
			}
			if(ptUBufInfo->pbyUBufPayload != NULL && ptUBufInfo->dwUBufPayloadLen > 0)
			{	//! I, P frame
				if(ptUBuf->dwDataType == FOURCC_H265) {
					int remain_length = (int)ptUBufInfo->dwUBufPayloadLen;
					if (remain_length) {
						BYTE* pdata = ptUBufInfo->pbyUBufPayload;
						DWORD* pdata_length = (DWORD*)(ptUBufInfo->pbyUBufPayload);
						
						while (remain_length > 0) {
							char nal[4] = {0x00,0x00,0x00,0x01};
							if(ptApp->bDump == TRUE) {
								fwrite(nal, 1, 4, ptApp->pfV);
								fwrite(pdata + 4, *pdata_length, 1, ptApp->pfV);
							}
							//! setting header member
							VMF_VENC_STREAM_DATA_HDR* hdr = (VMF_VENC_STREAM_DATA_HDR*)ptApp->tVideoWriterSrbBuf.buffer;
							hdr->dwFourCC = FOURCC_H265;
							hdr->dwDataBytes = *pdata_length + 4;
							hdr->dwSeqNum = dwSeqNum;
							hdr->dwFrameSec = 1 + (dwSeqNum * (1000000/ptApp->dwVFps))/1000000;
							hdr->dwFrameUSec = (dwSeqNum * (1000000/ptApp->dwVFps))%1000000;
							dwSeqNum++;

							//! fill stream data
							memcpy(ptApp->tVideoWriterSrbBuf.buffer+VMF_VENC_OUTPUT_SRB_HEADER, nal, 4);
							//memcpy(ptApp->tVideoWriterSrbBuf.buffer+VMF_VENC_OUTPUT_SRB_HEADER+4, pdata + 4, *pdata_length);
							MemBroker_CacheFlush(ptApp->tVideoWriterSrbBuf.buffer, hdr->dwDataBytes+VMF_VENC_OUTPUT_SRB_HEADER);
							//SRB_SendGetWriterBuff(ptApp->ptVideoWriter, &ptApp->tVideoWriterSrbBuf);	

												

							remain_length = remain_length - *(pdata_length) - 4;
							pdata = pdata + *(pdata_length) + 4;
							pdata_length = (DWORD*)pdata;
						}
					}
				}
			}
		}
	}
	#endif

	return S_OK;
}
static SCODE rcapp_video_getbuf_cb(HANDLE hHndl, TRtspClntUBufInfo *ptUBufInfo)
{
	TRcApp *ptApp = (TRcApp*)hHndl;
//	printf("in CB GetVB Hdr\n");
//	printf("in CB GetVB Payload\n");
	SRB_SendGetWriterBuff(ptApp->ptVideoWriter, &ptApp->tVideoWriterSrbBuf);

	ptUBufInfo->pbyUBufHdr		= ptApp->abyVHdrBuf;
	ptUBufInfo->pbyUBufPayload	= ptApp->abyVBuf = ptApp->tVideoWriterSrbBuf.buffer+VMF_VENC_OUTPUT_SRB_HEADER;
	
	ptUBufInfo->dwUBufHdrLen	= BUFHDR_SIZE;
	ptUBufInfo->dwUBufPayloadLen= BUFFER_SIZE;
	//static int count = 0;
	//printf("\n[rcapp_video_getbuf_cb] ptApp->abyVBuf %p frame count %d\n",(void*)ptApp->abyVBuf,count);
	//count++;
	return S_OK;
}
static SCODE rcapp_video_rlsbuf_cb(HANDLE hHndl, TRtspClntUBufInfo *ptUBufInfo)
{
	TRcApp *ptApp = (TRcApp*)hHndl;
	
	if(ptUBufInfo->pbyUBufHdr != NULL)
	{
		//printf("in CB RelVB Hdr\n");
		ptUBufInfo->pbyUBufHdr = NULL;
	}
	if(ptUBufInfo->pbyUBufPayload != NULL)
	{
		//printf("in CB RelVB Payload\n");
		ptUBufInfo->pbyUBufPayload = NULL;
	}
	ptApp->dwVRelTimes++;
	if(ptApp->dwVRelTimes == 100)
	{
		printf("Client-%u CB RelVB %u times\n", ptApp->dwId, ptApp->dwVRelTimes);
		ptApp->dwVRelTimes = 0;
	}
	return S_OK;
}
static SCODE rcapp_audio_cb(HANDLE hHndl, TRtspClntUBufInfo *ptUBufInfo)
{
	TUBuffer    *ptUBuf;
	TRcApp      *ptApp = (TRcApp*)hHndl;
	
	ptUBuf = (TUBuffer*)ptUBufInfo->pbyUBufHdr;
	if (!ptUBuf)
	{
		printf("Client-%u: pbyUBufHdr is NULL!\n", ptApp->dwId);
		return S_FAIL;
	}

	ptApp->dwACount++;
	if(ptApp->dwACount == 100)
	{
		//printf("Client-%lu CB get Audio 100\n", ptApp->dwId);
		ptApp->dwACount = 0;
	}
	
	if(ptUBuf->dwDataType == FOURCC_CONF)
	{
		if(ptUBuf->dwFollowingDataType == FOURCC_AAC4)
			printf("Client-%u get aac4 conf\n", ptApp->dwId);
		else if(ptUBuf->dwFollowingDataType == FOURCC_GAMR)
			printf("Client-%u get gamr conf\n", ptApp->dwId);
		else
			printf("Client-%u get audio conf\n", ptApp->dwId);
	}
	if(ptApp->bDump == TRUE)
	{
		if(ptUBufInfo->dwUBufHdrLen > 0)
		{
			fwrite(ptUBufInfo->pbyUBufHdr, ptUBufInfo->dwUBufHdrLen, 1, ptApp->pfA);
		}
		if(ptUBufInfo->pbyUBufPayload != NULL && ptUBufInfo->dwUBufPayloadLen > 0)
		{
			fwrite(ptUBufInfo->pbyUBufPayload, ptUBufInfo->dwUBufPayloadLen, 1, ptApp->pfA);
		}
	}
	return S_OK;
}
static SCODE rcapp_audio_getbuf_cb(HANDLE hHndl, TRtspClntUBufInfo *ptUBufInfo)
{
	TRcApp *ptApp = (TRcApp*)hHndl;
//	printf("in CB GetAB Hdr\n");
//	printf("in CB GetAB Payload\n");
	ptUBufInfo->pbyUBufHdr		= ptApp->abyABufHdr;
	ptUBufInfo->pbyUBufPayload	= ptApp->abyABuf;
	
	ptUBufInfo->dwUBufHdrLen	= BUFHDR_SIZE;
	ptUBufInfo->dwUBufPayloadLen= BUFFER_SIZE;
	
	return S_OK;
}
static SCODE rcapp_audio_rlsbuf_cb(HANDLE hHndl, TRtspClntUBufInfo *ptUBufInfo)
{
	TRcApp *ptApp = (TRcApp*)hHndl;
	
	if(ptUBufInfo->pbyUBufHdr != NULL)
	{
		//printf("in CB RelAB Hdr\n");
		ptUBufInfo->pbyUBufHdr = NULL;
	}
	if(ptUBufInfo->pbyUBufPayload != NULL)
	{
		//printf("in CB RelAB Payload\n");
		ptUBufInfo->pbyUBufPayload = NULL;
	}
	ptApp->dwARelTimes++;
	if(ptApp->dwARelTimes == 100)
	{
		printf("Client-%u CB RelAB %u times\n", ptApp->dwId, ptApp->dwARelTimes);
		ptApp->dwARelTimes = 0;
	}
	return S_OK;
}

static SCODE rcapp_mdat_cb(HANDLE hHndl, TRtspClntUBufInfo *ptUBufInfo)
{
	TUBuffer    *ptUBuf;
	TRcApp      *ptApp = (TRcApp*)hHndl;
	
	ptUBuf = (TUBuffer*)ptUBufInfo->pbyUBufHdr;
	if (!ptUBuf)
	{
		printf("Client-%u: pbyUBufHdr is NULL!\n", ptApp->dwId);
		return S_FAIL;
	}

	if(ptUBuf->dwDataType == FOURCC_CONF)
	{
		if(ptUBuf->dwFollowingDataType == FOURCC_MDAT)
			printf("Client-%u get mdat conf\n", ptApp->dwId);
	}
	return S_OK;
}
static SCODE rcapp_mdat_getbuf_cb(HANDLE hHndl, TRtspClntUBufInfo *ptUBufInfo)
{
	TRcApp *ptApp = (TRcApp*)hHndl;

	ptUBufInfo->pbyUBufHdr		= ptApp->abyMBufHdr;
	ptUBufInfo->pbyUBufPayload	= ptApp->abyMBuf;
	
	ptUBufInfo->dwUBufHdrLen	= BUFHDR_SIZE;
	ptUBufInfo->dwUBufPayloadLen= BUFFER_SIZE;
	return S_OK;
}
static SCODE rcapp_mdat_rlsbuf_cb(HANDLE hHndl, TRtspClntUBufInfo *ptUBufInfo)
{
	TRcApp *ptApp = (TRcApp*)hHndl;

	if(ptUBufInfo->pbyUBufHdr != NULL)
	{
		ptUBufInfo->pbyUBufHdr = NULL;
	}
	if(ptUBufInfo->pbyUBufPayload != NULL)
	{
		ptUBufInfo->pbyUBufPayload = NULL;
	}
	ptApp->dwMRelTimes++;
	if(ptApp->dwMRelTimes == 100)
	{
		printf("Client-%u CB RelMB %u times\n", ptApp->dwId, ptApp->dwMRelTimes);
		ptApp->dwMRelTimes = 0;
	}
	return S_OK;
}

static SCODE rcapp_video_resetbuf_cb(HANDLE hHndl, TRtspClntUBufInfo *ptUBufInfo)
{
	TRcApp *ptRcApp = (TRcApp*)hHndl;
	
	ptUBufInfo->pbyUBufHdr		= ptRcApp->abyVHdrBuf;
	ptUBufInfo->pbyUBufPayload	= ptRcApp->abyVBuf = ptRcApp->tVideoWriterSrbBuf.buffer+VMF_VENC_OUTPUT_SRB_HEADER;
	
	ptUBufInfo->dwUBufHdrLen	= BUFHDR_SIZE;
	ptUBufInfo->dwUBufPayloadLen= BUFFER_SIZE;
	
	return S_OK;
}

static void ssm_clear_header(unsigned char* virt_addr, unsigned int buf_size, void* pUserData)
{
	VMF_VSRC_SSM_OUTPUT_INFO_T* vsrc_ssm_writer_info = (VMF_VSRC_SSM_OUTPUT_INFO_T*) pUserData;

	if (buf_size > VMF_MAX_SSM_HEADER_SIZE)
		memset(virt_addr, 0, VMF_MAX_SSM_HEADER_SIZE);

	VMF_VSRC_SSM_SetInfo(virt_addr, vsrc_ssm_writer_info);	
}

void* video_srb_reader(void *pParam)
{
	int ret = 0;
	int index = 0;
	int dwDecodeBufWidth = 0;
	int dwDecodeBufHeight = 0;
	int dwDecSize = 0;
	TRcApp*	ptRcApp = (TRcApp*) pParam;
	VMF_VSRC_SSM_OUTPUT_INFO_T tDecSsmOutInfo;
	SSM_BUFFER_T tDecWriterSsmBuffer;
	static int bStartConf = 0;
	VMF_VENC_STREAM_DATA_HDR* hdr;
	VMF_VDEC_HANDLE_T *ptVideoDecoder = NULL;
	VMF_H26XDEC_STATE_T* ptH26xDecState = NULL;
	VMF_VIDEO_BUF_T tFrameInfo[DEC_BUF_SIZE];
	//unsigned char* pbyOutFrameInfo[DEC_BUF_SIZE] = {NULL};
	//unsigned char* pszDecOutPhyTable[DEC_BUF_SIZE][3];
	VMF_VDEC_INITOPT_T vdec_opt;
	//vdec_opt.dwMaxWidth = ptRcApp->dwVWidth;
	vdec_opt.dwMaxWidth = VMF_64_ALIGN(ptRcApp->dwVWidth);
	vdec_opt.dwMaxHeight = VMF_16_ALIGN(ptRcApp->dwVHeight);
	vdec_opt.dwResizeWidth = VMF_64_ALIGN(ptRcApp->dwVRsWidth);
	vdec_opt.dwResizeHeight = VMF_16_ALIGN(ptRcApp->dwVRsHeight);
	SSM_WRITER_INIT_OPTION_T tSsmInit;
	SSM_HANDLE_T* ptSsmWriterHandle = NULL;
	SRB_BUFFER_T srb_buf;
	//unsigned char* pcPreBuffer = NULL;
	VMF_DMA_1D_INIT_T tInit;
	VMF_DMA_DESCRIPTOR_T* pDesc = NULL;
	VMF_DMA_ADDR_T tDmaAddr;
	VMF_DMA_HANDLE_T* hDma = NULL;
#ifdef DEC_PROFILE
	struct timeval tvNow, tvNext;
	float fSpend = 0.0;
#endif
	memset(&tDecWriterSsmBuffer, 0, sizeof(SSM_BUFFER_T));
	memset(&srb_buf, 0, sizeof(SRB_BUFFER_T));	
	memset(tFrameInfo, 0, sizeof(VMF_VIDEO_BUF_T)*DEC_BUF_SIZE);
	tInit.dwFormatFlag = 0;
	pDesc = VMF_DMA_Descriptor_Create(DMA_1D, &tInit);
	memset(&tDmaAddr, 0, sizeof(VMF_DMA_ADDR_T));
	hDma = VMF_DMA_Init(1,128);
	
	if (ptRcApp->dwVType == FOURCC_H264) {
        vdec_opt.eCodecType = VMF_VDEC_CODEC_TYPE_H264;
		ptVideoDecoder = VMF_VDEC_Init(&vdec_opt);
	} else if (ptRcApp->dwVType == FOURCC_H265) {
        vdec_opt.eCodecType = VMF_VDEC_CODEC_TYPE_H265;
		ptVideoDecoder = VMF_VDEC_Init(&vdec_opt);
	} else {
		printf("Decode no support this type\n");
		goto RELEASE;
	}
	
	if(!ptVideoDecoder) {
		printf("Decoder init failed \n");
		goto RELEASE;
	}

	dwDecodeBufWidth = VMF_64_ALIGN(ptRcApp->dwVRsWidth);
	dwDecodeBufHeight = VMF_16_ALIGN(ptRcApp->dwVRsHeight);
	dwDecSize = dwDecodeBufWidth*dwDecodeBufHeight*3>>1;

    /*
	for (int i=0;i<DEC_BUF_SIZE;i++) {
		pbyOutFrameInfo[i] = (unsigned char *)MemBroker_GetMemory(dwDecSize, VMF_ALIGN_TYPE_128_BYTE);
		if (!pbyOutFrameInfo[i]) {
			printf("Allocate output frame buffer fail !!\n" );
			goto RELEASE;
		} 

		memset(pbyOutFrameInfo[i], 0, dwDecSize);
	}
    */

	//! initial ssm writer
	memset(&tDecSsmOutInfo, 0, sizeof(VMF_VSRC_SSM_OUTPUT_INFO_T));
	tDecSsmOutInfo.dwYStride = dwDecodeBufWidth;
	tDecSsmOutInfo.dwYSize =dwDecodeBufWidth*dwDecodeBufHeight;
	tDecSsmOutInfo.dwUVSize = tDecSsmOutInfo.dwYSize>>2;
	tDecSsmOutInfo.dwOffset[0] = VMF_MAX_SSM_HEADER_SIZE;
	tDecSsmOutInfo.dwOffset[1] = tDecSsmOutInfo.dwOffset[0] + tDecSsmOutInfo.dwYSize;
	tDecSsmOutInfo.dwOffset[2] = tDecSsmOutInfo.dwOffset[1] + tDecSsmOutInfo.dwUVSize;
	tDecSsmOutInfo.dwWidth = ptRcApp->dwVWidth;
	tDecSsmOutInfo.dwHeight = ptRcApp->dwVHeight;
	
	//! init output decoder frame 
	for (int i=0;i<DEC_BUF_SIZE;i++) {
		tFrameInfo[i].eVideoFormat = VMF_FRAME_FORMAT_NORMAL_YUV420;
		tFrameInfo[i].dwWidth = ptRcApp->dwVWidth;
		tFrameInfo[i].dwHeight = ptRcApp->dwVHeight;
	}
	
	memset(&tSsmInit, 0, sizeof(SSM_WRITER_INIT_OPTION_T));
	tSsmInit.name      = DEC_PIN;
	tSsmInit.buf_size  = VMF_MAX_SSM_HEADER_SIZE + dwDecSize;
	tSsmInit.ring_buffer_num = 4;
	tSsmInit.alignment = VMF_ALIGN_TYPE_DEFAULT;
	tSsmInit.pUserData = &tDecSsmOutInfo;
	tSsmInit.fp_setup_buffer = ssm_clear_header;
	ptSsmWriterHandle = SSM_Writer_Init(&tSsmInit);
	if (ptSsmWriterHandle == NULL) {
		printf(" init !!\n" );
		goto RELEASE;

	}

	SSM_Writer_SendGetBuff(ptSsmWriterHandle, &tDecWriterSsmBuffer);
	ptRcApp->ptVideoReader = SRB_InitReader(SRB_VENC_PIN);
	ptH26xDecState = VMF_VDEC_GetState(ptVideoDecoder);	
	//YUV420_ASSIGN_PHY_BUFFER(pszDecOutPhyTable, pbyOutFrameInfo, tDecSsmOutInfo.dwYSize, DEC_BUF_SIZE);
	
	pthread_create(&ptRcApp->tResizeVocTid, NULL, resize_voc_reader, ptRcApp);
	pthread_setname_np(ptRcApp->tResizeVocTid, "voc_reader");

	while (!g_bTerminate) {
		ret = SRB_ReturnReceiveReaderBuff(ptRcApp->ptVideoReader, &srb_buf);
		if (ret) continue;

		hdr = (VMF_VENC_STREAM_DATA_HDR*)srb_buf.buffer;
		if (!hdr || hdr->dwFourCC == FOURCC_CONF) {
			continue;
		}

		//! To avoid H265 decode get first frame not contain conf
		if (!bStartConf) {
			if (ptRcApp->dwVType == FOURCC_H265 && ((srb_buf.buffer[VMF_VENC_OUTPUT_SRB_HEADER + 4] >> 1) & 0x3F) == 0x20 /*VPS*/ ) {
				bStartConf = 1;
				printf("***FOURCC_H265 first frame nal type %x***\n",srb_buf.buffer[VMF_VENC_OUTPUT_SRB_HEADER + 4]);
			} else if (ptRcApp->dwVType == FOURCC_H264 && (srb_buf.buffer[VMF_VENC_OUTPUT_SRB_HEADER + 4] & 0x1F) == 0x7 /*SPS*/ ){
				if (hdr->dwDataBytes < 64) {
					//printf("nalu too short\n");
					continue;
				}
				bStartConf = 1;
				printf("***FOURCC_H264 first frame nal type %x***\n",srb_buf.buffer[VMF_VENC_OUTPUT_SRB_HEADER + 4]);
			} else {
				//printf("***[Error] Must first frame is Key frame***\n"); 
				//pause();
				continue; 
			}
		}
        /*
		if (pcPreBuffer != tDecWriterSsmBuffer.buffer || dwDecodeBufWidth < 2048) {
			tFrameInfo[index].apbyVirtAddr[0] = VMF_MAX_SSM_HEADER_SIZE + tDecWriterSsmBuffer.buffer;
			tFrameInfo[index].apbyVirtAddr[1] = tFrameInfo[index].apbyVirtAddr[0] + tDecSsmOutInfo.dwYSize;
			tFrameInfo[index].apbyVirtAddr[2] = tFrameInfo[index].apbyVirtAddr[1] + tDecSsmOutInfo.dwUVSize;
			tFrameInfo[index].apbyPhysAddr[0] = VMF_MAX_SSM_HEADER_SIZE + tDecWriterSsmBuffer.buffer_phys_addr;
			tFrameInfo[index].apbyPhysAddr[1] = tFrameInfo[index].apbyPhysAddr[0] + tDecSsmOutInfo.dwYSize;
			tFrameInfo[index].apbyPhysAddr[2] = tFrameInfo[index].apbyPhysAddr[1] + tDecSsmOutInfo.dwUVSize;
		} else {
			tFrameInfo[index].apbyVirtAddr[0] = pbyOutFrameInfo[index];
			tFrameInfo[index].apbyVirtAddr[1] = tFrameInfo[index].apbyVirtAddr[0] + tDecSsmOutInfo.dwYSize;
			tFrameInfo[index].apbyVirtAddr[2] = tFrameInfo[index].apbyVirtAddr[1] + tDecSsmOutInfo.dwUVSize;
			tFrameInfo[index].apbyPhysAddr[0] = pszDecOutPhyTable[index][0];
			tFrameInfo[index].apbyPhysAddr[1] = pszDecOutPhyTable[index][1];
			tFrameInfo[index].apbyPhysAddr[2] = pszDecOutPhyTable[index][2];
		}
		*/

        ptH26xDecState->tStreamBuf.dwSize = hdr->dwDataBytes;
        ptH26xDecState->tStreamBuf.ulVirtAddr = (unsigned long)srb_buf.buffer + VMF_VENC_OUTPUT_SRB_HEADER;
        ptH26xDecState->tStreamBuf.ulPhysAddr = (unsigned long)MemBroker_GetPhysAddr((void*)ptH26xDecState->tStreamBuf.ulVirtAddr);
#ifdef DEC_PROFILE
		gettimeofday(&tvNow, NULL);
#endif
		ret = VMF_VDEC_ProcessOneFrame(ptVideoDecoder);
		if (ret) {
			printf("H26xDec OneFrame failed Error result is %d \n", ret);
			//goto RELEASE;
			bStartConf = 1;
            continue;
		}
#ifdef DEC_PROFILE
		gettimeofday(&tvNext, NULL);
		fSpend = ((tvNext.tv_sec - tvNow.tv_sec) * 1000000 + tvNext.tv_usec) -  tvNow.tv_usec;
		printf("P1 Spend %f fps (%.3f us), start %ld, %ld, end %ld, %ld.\n",1000000/fSpend ,fSpend, tvNow.tv_sec, tvNow.tv_usec, tvNext.tv_sec,  tvNext.tv_usec );
#endif
        tFrameInfo[index].eVideoFormat = VMF_FRAME_FORMAT_NORMAL_YUV420;
		tFrameInfo[index].dwWidth = ptH26xDecState->tFrameBuf.dwWidth;
		tFrameInfo[index].dwHeight = ptH26xDecState->tFrameBuf.dwHeight;;
		tFrameInfo[index].apbyVirtAddr[0] = (void*)(ptH26xDecState->tFrameBuf.ulVirtYAddr);
		tFrameInfo[index].apbyVirtAddr[1] = (void*)(ptH26xDecState->tFrameBuf.ulVirtCbAddr);
		tFrameInfo[index].apbyVirtAddr[2] = (void*)(ptH26xDecState->tFrameBuf.ulVirtCrAddr);
		tFrameInfo[index].apbyPhysAddr[0] = (void*)(ptH26xDecState->tFrameBuf.ulPhysYAddr);
		tFrameInfo[index].apbyPhysAddr[1] = (void*)(ptH26xDecState->tFrameBuf.ulPhysCbAddr);
		tFrameInfo[index].apbyPhysAddr[2] = (void*)(ptH26xDecState->tFrameBuf.ulPhysCrAddr);


        #if 0
		if(dwDecodeBufWidth >= 2048 && pcPreBuffer == tDecWriterSsmBuffer.buffer) {
			//memcpy(tDecWriterSsmBuffer.buffer, tFrameInfo[index].apbyVirtAddr[0], dwDecSize);
			tDmaAddr.pbySrcYPhysAddr = tFrameInfo[index].apbyPhysAddr[0];
			tDmaAddr.pbyDstYPhysAddr = VMF_MAX_SSM_HEADER_SIZE + tDecWriterSsmBuffer.buffer_phys_addr;
			tDmaAddr.dwTransSize = dwDecSize;
			
			if(0 == VMF_DMA_Descriptor_Update_Addr(pDesc, &tDmaAddr)) {
				VMF_DMA_Setup(hDma, &pDesc, 1);
				VMF_DMA_Process(hDma);
			}
		} else {
			pcPreBuffer = tDecWriterSsmBuffer.buffer;
		}
		#else
		tDmaAddr.pbySrcYPhysAddr = tFrameInfo[index].apbyPhysAddr[0];
		tDmaAddr.pbyDstYPhysAddr = VMF_MAX_SSM_HEADER_SIZE + tDecWriterSsmBuffer.buffer_phys_addr;
		tDmaAddr.dwTransSize = dwDecSize;
		
		if(0 == VMF_DMA_Descriptor_Update_Addr(pDesc, &tDmaAddr)) {
			VMF_DMA_Setup(hDma, &pDesc, 1);
			VMF_DMA_Process(hDma);
		}
        #endif
		SSM_Writer_SendGetBuff(ptSsmWriterHandle, &tDecWriterSsmBuffer);
		index = (index+1)%DEC_BUF_SIZE;
#ifdef DEC_PROFILE
		gettimeofday(&tvNext, NULL);
		fSpend = ((tvNext.tv_sec - tvNow.tv_sec) * 1000000 + tvNext.tv_usec) -  tvNow.tv_usec;
		printf("P2 Spend %f fps (%.3f us), start %ld, %ld, end %ld, %ld.\n",1000000/fSpend ,fSpend, tvNow.tv_sec, tvNow.tv_usec, tvNext.tv_sec,  tvNext.tv_usec );
#endif
	}

	if (ptRcApp->tResizeVocTid) {
		if(ptRcApp->ptDecSsmReaderHandle)
			SSM_Reader_Wakeup(ptRcApp->ptDecSsmReaderHandle);
		pthread_join(ptRcApp->tResizeVocTid, NULL);
	}

RELEASE:

	if (ptVideoDecoder)
		VMF_VDEC_Release(ptVideoDecoder);
	
	if (ptRcApp->ptVideoReader) {
		SRB_ReturnReaderBuff(ptRcApp->ptVideoReader, &srb_buf);
		SRB_Release(ptRcApp->ptVideoReader);
		ptRcApp->ptVideoReader = NULL;	
	}

	if (ptSsmWriterHandle) {
		SSM_Release(ptSsmWriterHandle);
	}

/*
	for (int i=0;i<DEC_BUF_SIZE;i++) {
		if (pbyOutFrameInfo[i]) {
			MemBroker_FreeMemory(pbyOutFrameInfo[i]);
		}
	}
*/

	if(hDma)
		VMF_DMA_Release(hDma);
	if(pDesc)
		VMF_DMA_Descriptor_Destroy(pDesc);

	return NULL;
}

void* resize_voc_reader(void *pParam)
{
	VMF_VDISP_HANDLE_T* ptDisplayHandle = NULL;
	VMF_VIDEO_BUF_T aDisOutBuf[VMF_VIDEO_DISPLAY_MIN_QUEUE_SIZE];
	unsigned int dwDisIndex = 0;	
	SSM_BUFFER_T tDecReaderSsmBuffer;
    VMF_VSRC_SSM_OUTPUT_INFO_T tVsrcSsmInfo;
	TRcApp *ptRcApp  = (TRcApp *)pParam;

	int dwDecYSize = VMF_32_ALIGN(ptRcApp->dwVRsWidth) * VMF_16_ALIGN(ptRcApp->dwVRsHeight);
	int dwDecUSize = dwDecYSize>>2;
	int dwVocYSize = ptRcApp->dwVRsStride * ptRcApp->dwVRsHeight;
	int dwVocUSize = dwVocYSize>>2;
	int ret = 0;
	
	ptDisplayHandle = init_video_display(ptRcApp->dwVRsWidth, ptRcApp->dwVRsHeight, VMF_64_ALIGN(ptRcApp->dwVRsWidth), ptRcApp->eFrameMode, ptRcApp->eVocID);
	if (!ptDisplayHandle) {
		printf("[%s] voc handle init failed \n", __func__);
		goto RELEASE;
	}
	
	memset(aDisOutBuf, 0, sizeof aDisOutBuf);
	ptRcApp->ptDecSsmReaderHandle = SSM_Reader_Init(DEC_PIN);
	if (!ptRcApp->ptDecSsmReaderHandle) {
		printf("[%s] init dec ssm reader handle failed\n", __func__);
		goto RELEASE;
	}

	memset(&tDecReaderSsmBuffer, 0, sizeof(SSM_BUFFER_T));
	while(!g_bTerminate) 
	{
		if(0 == ptRcApp->bUserDisplay) {
			ret = SSM_Reader_ReturnReceiveBuff(ptRcApp->ptDecSsmReaderHandle, &tDecReaderSsmBuffer);
			if (ret) continue;

            VMF_VSRC_SSM_GetInfo(tDecReaderSsmBuffer.buffer, &tVsrcSsmInfo);
			aDisOutBuf[dwDisIndex].apbyVirtAddr[0] = tVsrcSsmInfo.dwOffset[0] + tDecReaderSsmBuffer.buffer;
			aDisOutBuf[dwDisIndex].apbyVirtAddr[1] = aDisOutBuf[dwDisIndex].apbyVirtAddr[0] + dwDecYSize;
			aDisOutBuf[dwDisIndex].apbyVirtAddr[2] = aDisOutBuf[dwDisIndex].apbyVirtAddr[1] + dwDecUSize;
			aDisOutBuf[dwDisIndex].apbyPhysAddr[0] = tVsrcSsmInfo.dwOffset[0] + tDecReaderSsmBuffer.buffer_phys_addr;
			aDisOutBuf[dwDisIndex].apbyPhysAddr[1] = aDisOutBuf[dwDisIndex].apbyPhysAddr[0] + dwDecYSize;
			aDisOutBuf[dwDisIndex].apbyPhysAddr[2] = aDisOutBuf[dwDisIndex].apbyPhysAddr[1] + dwDecUSize;
			VMF_VDISP_ProcessOneFrame(ptDisplayHandle, &aDisOutBuf[dwDisIndex], &dwDisIndex); // Display one frame
		}
		else {
			aDisOutBuf[dwDisIndex].apbyVirtAddr[0] = ptRcApp->pbyUserVBuf;
			aDisOutBuf[dwDisIndex].apbyVirtAddr[1] = aDisOutBuf[dwDisIndex].apbyVirtAddr[0] + dwVocYSize;
			aDisOutBuf[dwDisIndex].apbyVirtAddr[2] = aDisOutBuf[dwDisIndex].apbyVirtAddr[1] + dwVocUSize;
			aDisOutBuf[dwDisIndex].apbyPhysAddr[0] = ptRcApp->pbyUserPBuf;
			aDisOutBuf[dwDisIndex].apbyPhysAddr[1] = aDisOutBuf[dwDisIndex].apbyPhysAddr[0] + dwVocYSize;
			aDisOutBuf[dwDisIndex].apbyPhysAddr[2] = aDisOutBuf[dwDisIndex].apbyPhysAddr[1] + dwVocUSize;
			VMF_VDISP_ProcessOneFrame(ptDisplayHandle, &aDisOutBuf[dwDisIndex], &dwDisIndex); // Display one frame
		}
		
	}

	VMF_VDISP_Stop(ptDisplayHandle);

RELEASE:

	if (ptDisplayHandle)
		VMF_VDISP_Release(ptDisplayHandle);

	if (ptRcApp->ptDecSsmReaderHandle) {
		SSM_Reader_ReturnBuff(ptRcApp->ptDecSsmReaderHandle, &tDecReaderSsmBuffer);
		SSM_Release(ptRcApp->ptDecSsmReaderHandle);
		ptRcApp->ptDecSsmReaderHandle = NULL;
	}
	return NULL;
}

