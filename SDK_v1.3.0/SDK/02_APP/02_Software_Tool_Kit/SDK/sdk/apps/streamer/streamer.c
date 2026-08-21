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
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <signal.h>
#include <fcntl.h>
#include <errno.h>
#include <getopt.h>
#include <unistd.h>
#include <sys/stat.h>
#include <stdbool.h>
#include <time.h>
#include <pthread.h>
#include <math.h>
#include <inttypes.h>
#include <dirent.h>

#include <iniparser.h>
#include <msg_broker.h>
#include <msg_video.h>
#include <video_buf.h>
#include <vmf_log.h>
#include "source.h"
#include "encode.h"
#include "mem_util.h"
#include <sys/time.h>

#include "fec.h"
#include "fec_config.h"
#include "streamer_msg_format.h"
#include "asc_msg_format.h"
#include "streamer.h"
#include <sync_ring_buffer.h>
#include <video_encoder_output_srb.h>
#include <ssm_info.h>
#include <config_ae.h>
#include <config_awb.h>
#include <video_snapshot_mechanism.h>
#include "focus_osd.h"
#include "proc3a.h"

#define STREAM_CONFIG_PATH "./stream.ini"
#define FILE_PATH_LENGTH 100
#define GET_YUV 0
#define SUPPORT_NOSIGNAL_SCREEN 0
#define MAX_RESULT_BOX	100

extern char* fec_calibrate_path;
extern FECDefValue gFecDefValue;

#if GET_YUV
	#include <sync_shared_memory.h>
#endif
#define METADATA_PIN      "mdat_srb"
#define METADATA_BUF_SIZE 1024

#define FOURCC_MDAT (VMF_MAKEFOURCC('M','D','A','T'))
typedef enum meta_cmd
{
	META_STOP,
	META_START,
	META_FORCECI_STOP,
	META_FORCECI_START
} META_CMD;

typedef struct
{
	META_CMD eCmd;
    pthread_mutex_t tMetaMutex;
	pthread_cond_t tMetaCond;
} META_HANDLE_T;

typedef struct
{
	pthread_t 				pid;
	unsigned int 			enable;
	char*					path;
	unsigned int 			jpegType;
	unsigned int 			qp;
	pthread_mutex_t 		mutex;
	VMF_BIND_CONTEXT_T* 	bind_handle;
	unsigned int 			bind_self_enable;
	unsigned int 			stream_index;
//	srb_handle_t* 			srb_handle;
	void*                   handle;
} Snapshot;

typedef struct
{
	unsigned int dwMainWidth;
	unsigned int dwCenterWidth;
	unsigned int dwSubWidth;
	unsigned int dwRightSubWidth;
	unsigned int dwTestWidth;
	unsigned int dwSuggestWidth;
} CalEncWidth;

typedef struct
{
	unsigned int dwDrawNnmBoxEnable;
	unsigned int dwStreamIdx;
} DrawNnmBox;


static int bTerminate = 0;

unsigned int gEncodeStreamCount = 0;
VSource 	gSource;
Stream 	gStreams[MAX_STREAM];
static Snapshot gSnapshot;
static void *gPmBuf = NULL;
VMF_SNAP_HANDLE_T* g_ptSnapHandle = NULL;
static void *g_snapshot_Buffer = NULL;
char *gFocusWindowsCfg = NULL;
META_HANDLE_T* g_ptMetaHandle = NULL;
unsigned int gMetaEnable = 0;
static DrawNnmBox gDrawNnmBox;

int init_text_overlay(int stream_index);
int set_text_overlay(int stream_index);

void chk_fill_int(int* target, int value)
{
	if( UNSET_INT != value )
		*target = value;
}

void chk_fill_uint(unsigned int* target, int value)
{
	if( UNSET_INT != value )
		*target = value;
}

void chk_fill_float(float* target, int value)
{
	if( UNSET_INT != value )
		*target = value;
}

void set_isp_privacy_mask(unsigned int bEnable, unsigned int dwPolygonEdge, VMF_POINT_T *ptPoints)
{
	VMF_ISP_OPTION_T tIspOption;
	VMF_ISP_PM_CONFIG_T tIspPmOpt;

	memset(&tIspOption, 0, sizeof(VMF_ISP_OPTION_T));
	memset(&tIspPmOpt, 0, sizeof(VMF_ISP_PM_CONFIG_T));
	tIspOption.option_flag = ISP_OPTION_PRIVACY_MASK_SETTINGS;
	tIspOption.adwData[0] = addr2uint(&tIspPmOpt);
	unsigned int dwPmMapStride = 0;
	unsigned int dwPmMaskSize = 0;
	unsigned int dwInWidth = gStreams[0].lyt_config.tLayout.dwCanvasWidth;
	unsigned int dwInHeight = gStreams[0].lyt_config.tLayout.dwCanvasHeight;

	tIspPmOpt.bEnable = bEnable;
	tIspPmOpt.abyColorYUV[0] = 128;
	tIspPmOpt.abyColorYUV[1] = 28;
	tIspPmOpt.abyColorYUV[2] = 228;
	dwPmMapStride = (dwInWidth + 15) >>4;     //2*2 block use 1bit represetation, and minimum byte unit
	dwPmMapStride = (dwPmMapStride + 15) & (~15); //ISP PM need align to 16
	dwPmMaskSize = dwPmMapStride*(dwInHeight>>1);
	tIspPmOpt.dwMaskStride = dwPmMapStride;

	tIspPmOpt.ptPolygon = ptPoints;
	tIspPmOpt.dwPointNum = dwPolygonEdge;

	if (gPmBuf) {
		MemBroker_FreeMemory(gPmBuf);
		gPmBuf = NULL;
	}
	gPmBuf = MemBroker_GetMemory(sizeof(unsigned char)*dwPmMaskSize, VMF_ALIGN_TYPE_DEFAULT);
	if (gPmBuf == NULL) {
		printf("[%s] MemBroker_GetMemory failed\n", __func__);
		return ;
	}
	tIspPmOpt.pMaskBuffer = (unsigned char*)gPmBuf;

	tIspPmOpt.bEnable = 0;
	if (VMF_VSRC_ConfigISP(gSource.handle, 0, 0, &tIspOption) != 0) {
		printf("[%s] VMF_VSRC_ConfigISP failed\n", __func__);
	}
	tIspPmOpt.bEnable = bEnable;
	memset(gPmBuf, 0, dwPmMaskSize);
	if (VMF_VSRC_ConfigISP(gSource.handle, 0, 0, &tIspOption) != 0) {
		printf("[%s] VMF_VSRC_ConfigISP failed\n", __func__);
	}
}


int set_ifp_privacy_mask(unsigned int enable, unsigned int startx, unsigned int starty, unsigned int w, unsigned int h)
{
	VMF_IFP_OPTION_T tIfpOpt;
	VMF_IFP_PM_OPTION_T tIfpPmOpt;
	VMF_VSRC_QUERY_INFO_T tQueryInfo;

	static unsigned char* gIfpPrivacyBuf = NULL;
	unsigned char* pbyTmpMaskBuffer = NULL;
	
	unsigned int dwInWidth = 0;
	unsigned int dwInHeight = 0;
	unsigned int dwPmMapStride = 0;
	unsigned int dwPmMaskSize = 0;
	memset(&tIfpOpt, 0, sizeof(VMF_IFP_OPTION_T));

	tQueryInfo.dwStreamIdx = 0; // get ifp stream 0 size
	tQueryInfo.eInfoFlag = VMF_VSRC_INFO_IFP_SIZE;
	if (VMF_VSRC_GetInfo(gSource.handle, &tQueryInfo)) {
		printf("[streamer] %s() query ifp stream size failed!\n", __func__);
		return -1;
	} else {
		dwInWidth = tQueryInfo.adwData[0]; 
		dwInHeight = tQueryInfo.adwData[1];
	}
	
	/* set option */
	tIfpOpt.dwIndex = 0;
	tIfpOpt.eOptionFlag = IFP_OPTION_PRIVACY_MASK_CONTROL;
	tIfpOpt.pdwData = (unsigned int *) &tIfpPmOpt;

	if (enable) {
		tIfpPmOpt.adwColor[0] = 128;
		tIfpPmOpt.adwColor[1] = 28;
		tIfpPmOpt.adwColor[2] = 228;        
		dwPmMapStride = (((dwInWidth >>1)+63)>>6)<<3;	//Each line is 8-byte aligned
		dwPmMaskSize = dwPmMapStride*(dwInHeight>>1);
		if (!gIfpPrivacyBuf) {
			gIfpPrivacyBuf = (unsigned char *)calloc(1, dwPmMaskSize);
			if (!gIfpPrivacyBuf) {
				printf("[streamer] %s() malloc failed \n", __func__);
				return -1;
			}
		}

		tIfpPmOpt.bEnable = enable;
		tIfpPmOpt.pbyPmMapBuff = gIfpPrivacyBuf;

		if (startx+w >= dwInWidth)
			w = dwInWidth - startx -1;
		if (starty+h >= dwInHeight)
			h = dwInHeight - starty -1;

		unsigned int pmx = startx>>1;
		unsigned int pmx_e = (startx + w)>>1;
		unsigned int pmx_byte = pmx/8;
		unsigned int pmx_e_byte = pmx_e/8;
		unsigned int pmy = starty>>1;
		unsigned int pmy_e = (starty + h)>>1;
		unsigned int pmy_byte = pmy/8;
		unsigned int pmy_e_byte = pmy_e/8;
		#if 0
		unsigned char line_s = 0x00;
		unsigned char line_e = 0x00;
		#endif
		unsigned char line_m = 0x00;
		if (enable == 1) {
		#if 0
			line_s = 0x80;
			line_e = 0x01;
		#endif
			line_m = 0xFF;
		}


		if ((pmx_e_byte < pmx_byte) || (pmy_e_byte < pmy_byte)) {
			printf("[%s] range failed \n", __func__);
			free(gIfpPrivacyBuf);
			gIfpPrivacyBuf = NULL;
			return -1;
		}
		#if 0
		/*This for rim edge*/
		//upper line
		tmp_pMaskBuffer = (unsigned char*)(gIfpPrivacyBuf + dwPmMapStride*pmy);
		memset(tmp_pMaskBuffer+pmx_byte, line_m, pmx_e_byte-pmx_byte+1);

		//lower line
		tmp_pMaskBuffer = (unsigned char*)(gIfpPrivacyBuf + dwPmMapStride*pmy_e);
		memset(tmp_pMaskBuffer+pmx_byte, line_m, pmx_e_byte-pmx_byte+1);	
		
		//edge
		for (unsigned int i = pmy; i <= pmy_e ;i++) {
			tmp_pMaskBuffer = (unsigned char*)(gIfpPrivacyBuf + dwPmMapStride*i);
			tmp_pMaskBuffer[pmx_byte] = line_s;
			tmp_pMaskBuffer[pmx_e_byte] = line_e;
		}
		#endif

		/*This for fulled mask*/
		for (unsigned int i = pmy; i <= pmy_e ;i++) {
			pbyTmpMaskBuffer = gIfpPrivacyBuf + dwPmMapStride*i;
			memset(pbyTmpMaskBuffer+pmx_byte, line_m, pmx_e_byte-pmx_byte+1);
		}
	} else {
		memset(&tIfpPmOpt, 0, sizeof(VMF_IFP_PM_OPTION_T));
		free(gIfpPrivacyBuf);
		gIfpPrivacyBuf = NULL;
	}

	/* set opttion */
	if (VMF_VSRC_SetIFPOptions(gSource.handle, &tIfpOpt, 1) != 0) {
		printf("[streamer] %s() VMF_VSRC_SetIFPOptions failed\n", __func__);
		free(gIfpPrivacyBuf);
		gIfpPrivacyBuf = NULL;
		return -1;
	}

	return 0;
}

int Custom_BIND_Request(VMF_BIND_CONTEXT_T* ptContext, unsigned int dwWidth, unsigned int dwHeight,
	unsigned int dwStride __attribute__((unused)), float fFps __attribute__((unused)), VMF_SRC_CONNECT_INFO_T* ptConnectInfo)
{

	if (!ptContext) {
		return -1;
	}

	ptConnectInfo->bConnectIfp = 0;
	ptConnectInfo->bDisableSharedOsd = 0;
	ptConnectInfo->bUnregister = 0;
	ptConnectInfo->bUseResizedSrc = 0;
	ptConnectInfo->dwDataType = 0;
	ptConnectInfo->dwSrcWidth = dwWidth;
	ptConnectInfo->dwSrcHeight = dwHeight;
	ptConnectInfo->dwSrcYStride = dwWidth;
	ptConnectInfo->dwSrcUVStride = ptConnectInfo->dwSrcYStride>>1;
	//memcpy(ptConnectInfo->szSrcPin, READER_PIN, strlen(READER_PIN));
	memcpy(ptConnectInfo->szSrcPin, VENC_VSRC_B_PIN, strlen(VENC_VSRC_B_PIN));
	return 0;
}

int check_codec(VMF_VENC_CODEC_TYPE codec, VMF_ENC_SPEC_T* ptEncSpec) {
	switch(codec) {
		case VMF_VENC_CODEC_TYPE_H264: {
			if(ptEncSpec->bEncH264)
				return 0;
			else
				printf("Please set \"isp_using_H264 = 1\" in \"stream.ini\"\n");
			break;
		}
		case VMF_VENC_CODEC_TYPE_H265: {
			if(ptEncSpec->bEncH265)
				return 0;
			else
				printf("Please set \"isp_using_H265 = 1\" in \"stream.ini\"\n");
			break;
		}
		case VMF_VENC_CODEC_TYPE_MJPG: {
			if(ptEncSpec->bEncJPEG)
				return 0;
			else
				printf("Please set \"isp_using_MJPG = 1\" in \"stream.ini\"\n");
			break;
		}
		case VMF_VENC_CODEC_TYPE_NONE: {
			ptEncSpec->bOthers = 1;
			return 0;
		}
	}	
	return -1;
}

static void set_vic_fps_option(unsigned int dwFrameRate)
{
	VMF_VI_OPTION_T atViOpt[VMF_VI_MAX_SEN_NUM];
	unsigned dwSenCnt = gSource.initopt.dwFrontConfigCount;
	
	memset(&atViOpt[0], 0, sizeof atViOpt);

	for (unsigned i = 0; i < dwSenCnt; i++) {
		VMF_VI_OPTION_T *ptViOpt = &atViOpt[i];

		//! The first channel index of the sensor
		//! Linear mode => 1 sensor (1 channel)
		//! Fusion mode => 1 sensor (n channel)
		//! Dual mode   => 2 sensor (1 channel per sensor)
		//! No matter what the mode is,
		//! there always is a channel index equal to the corressponding senor sequence.
		ptViOpt->dwIndex = i;
		ptViOpt->eOptionFlag = VI_OPTION_FRAME_RATE;
		ptViOpt->pData = (void *) &dwFrameRate;
	}

	VMF_VSRC_SetVIOptions(gSource.handle, &atViOpt[0], dwSenCnt);
}

void checkout_hcut_width(CalEncWidth* ptCalEncWidth)
{
	float fRatio = ((float)ptCalEncWidth->dwMainWidth)/((float)ptCalEncWidth->dwTestWidth);
	unsigned int dwResizeSubWidth = (unsigned int)(((float)ptCalEncWidth->dwSubWidth)/fRatio);
	unsigned int dwResizeCenterWidth = (unsigned int)(((float)ptCalEncWidth->dwCenterWidth)/fRatio);
	unsigned int dwResizeRightSubWidth = (unsigned int)(((float)ptCalEncWidth->dwRightSubWidth)/fRatio);
	unsigned int dwResizeAlignEncodeWidth = 
		VMF_16_ALIGN(dwResizeSubWidth) + VMF_16_ALIGN(dwResizeCenterWidth) + VMF_16_ALIGN(dwResizeRightSubWidth);
	ptCalEncWidth->dwSuggestWidth = dwResizeAlignEncodeWidth;	
}

int check_lens_type(int lens)
{
	VMF_VSRC_FEC_INIT_CONFIG_T* fec_config = &(gSource.frontConfig[0].tFecInitConfig);
	if(-1 == lens) {
		return 0;
	}
	if (lens == 6) {
		if (fec_config->dwLensCurveNodeNum == 0) {
			printf("[streamer][FEC lens = %d] Error! fec_nodes.dat is not available.\n",lens);
			return -1;
		}
	}
	return 0;
}

int check_layout_and_size(int fec_mode)
{
	VMF_VENC_CONFIG_T* config = &(gStreams[0].encoder.config);
	unsigned int dwMainWidth = config->dwEncWidth;
	if(-1 == fec_mode) {
		return 0;
	}
	if(0 != fec_mode) {
		enableFocusOSD_Process(0);
	}
	switch (fec_mode) {
		case FEC_LAYOUT_4R:
		case FEC_LAYOUT_2R:
		case FEC_LAYOUT_1O3R: 		
		case FEC_LAYOUT_1P2R: 
		case FEC_LAYOUT_1O1R1P: {			
			for(unsigned int i=1;i<gEncodeStreamCount;i++) {
				config = &(gStreams[i].encoder.config);
				unsigned int dwAlignedWidth = VMF_16_ALIGN(config->dwEncWidth >> 1);

				if(dwAlignedWidth*2 != config->dwEncWidth) {
					printf("[streamer][FEC mode = %d] Encode width should be %u, current setting is %u\n",
					 fec_mode, dwAlignedWidth*2, config->dwEncWidth);
					return -1;
				}
			}
			
			break;
		}
		case FEC_LAYOUT_4R_HCUT: {
			CalEncWidth tCalEncWidth;
			unsigned int dwCenterHeight = config->dwEncHeight >> 1;
			tCalEncWidth.dwSubWidth = VMF_16_ALIGN((dwMainWidth - VMF_16_ALIGN(dwCenterHeight)) >> 1);
			tCalEncWidth.dwCenterWidth  = VMF_16_ALIGN((dwMainWidth - (tCalEncWidth.dwSubWidth << 1)));
			tCalEncWidth.dwRightSubWidth = VMF_16_ALIGN(dwMainWidth - tCalEncWidth.dwSubWidth - tCalEncWidth.dwCenterWidth);
			unsigned int dwAlignEncodeWidth = tCalEncWidth.dwSubWidth + tCalEncWidth.dwCenterWidth + tCalEncWidth.dwRightSubWidth;
			
			if(dwMainWidth != dwAlignEncodeWidth) {
				printf("[stream 0][FEC mode = %d] Encode width may be %u, current setting is %u\n",
				 	fec_mode, dwAlignEncodeWidth, dwMainWidth);
				return -1;
			}
			tCalEncWidth.dwMainWidth = dwMainWidth;			
			for(unsigned int i=1;i<gEncodeStreamCount;i++) {
				config = &(gStreams[i].encoder.config);
				tCalEncWidth.dwSuggestWidth = 0;
				tCalEncWidth.dwTestWidth = config->dwEncWidth;
				while(tCalEncWidth.dwSuggestWidth != tCalEncWidth.dwTestWidth) {
					checkout_hcut_width(&tCalEncWidth);
					if(tCalEncWidth.dwSuggestWidth != tCalEncWidth.dwTestWidth) {
						tCalEncWidth.dwTestWidth = tCalEncWidth.dwSuggestWidth;
						tCalEncWidth.dwSuggestWidth = 0;
					}
				}
				if(tCalEncWidth.dwSuggestWidth != config->dwEncWidth) {
					printf("[stream %d][FEC mode = %d] Encode width may be %u, current setting is %u\n",
	 					i, fec_mode, tCalEncWidth.dwSuggestWidth, config->dwEncWidth);
					return -1;
				}				
			}
			break;
		}
		case FEC_LAYOUT_PT: {
			return fec_check_pt();
		}
		default: 
			return 0;
	}
	return 0;
}

static int init_snapshot(void)
{
	VMF_SNAP_INITOPT_T tSnapInitOpt; 
	VMF_VSRC_ENG_CONFIG_T* ptEngConfig = &gSource.initopt.tEngConfig;
	memset(&tSnapInitOpt, 0, sizeof(VMF_SNAP_INITOPT_T));

	tSnapInitOpt.pszOutPinPrefix = (VMF_ISP_MODE_DISABLE == ptEngConfig->dwIspMode)?"vsrc_ssm_ifp":SSM_DEFAULT_PREFIX;
	tSnapInitOpt.dwStreamIdx = 0;
	tSnapInitOpt.pVsrcHandle = gSource.handle;
	tSnapInitOpt.dwQp = gSnapshot.qp;
	g_ptSnapHandle = VMF_SNAP_Init(&tSnapInitOpt);
	if (!g_ptSnapHandle) {
		printf("[%s] init snapshot handle failed!!\n", __func__);
		return -1;
	}

	return 0;
}

static int init_snapshot_buffer(unsigned int buf_size)
{
	g_snapshot_Buffer = MemBroker_GetMemory(buf_size, VMF_ALIGN_TYPE_DEFAULT);
	if (NULL == g_snapshot_Buffer) {
		printf("[%s] buffer init failed!!\n", __func__);
		return -1;
	}

	return 0;
}

static int release_snapshot_buffer(void)
{
	if (g_snapshot_Buffer) {
		MemBroker_FreeMemory(g_snapshot_Buffer);
		g_snapshot_Buffer = NULL;
	}

	return 0;
}

static void get_Jpeg(int dwEncSize, void *buffer)
{
	time_t trigger_time = time(0);
	struct tm local_tm;
	char datetime_string[32] = {0};
	char filename[128] = {0};

	if (!buffer) {
		printf("[%s] buffer is NULL\n", __func__);
		return;
	}

	localtime_r(&trigger_time, &local_tm);
	strftime(datetime_string, sizeof(datetime_string), "%Y%m%d_%H%M%S", &local_tm);

	if(gSnapshot.path) {
		snprintf(filename, sizeof(filename), "%ssnapshot_%s.%s",
			gSnapshot.path,
			datetime_string,
			"jpg");
		FILE *fp = NULL;
		fp = fopen(filename, "wb");
		if (fp == NULL) {
			printf("open %s failed, errno = %d\n", filename, errno);
		}
		else {
			fwrite(buffer, dwEncSize, 1, fp);
			printf("Get snapshot to %s\n", filename);
			fflush(fp);
			fclose(fp);
		}
	} else {
		printf("Snapshot path Error !!!\n");
	}
}

static int get_snapshot(unsigned int width, unsigned int height, unsigned int bufsize)
{
	int dwEncSize = 0;
	dwEncSize = VMF_SNAP_ProcessOneFrame(g_ptSnapHandle, width, height, bufsize, g_snapshot_Buffer);

	if (dwEncSize != -1)
		get_Jpeg(dwEncSize, g_snapshot_Buffer);
	else
		printf("[%s] get snapshot fail\n", __func__);

	return 0;

}

static void release_snapshot(void)
{
	VMF_SNAP_Release(g_ptSnapHandle);
}

void fill_meta_conf(void* pBuffer)
{
	unsigned int* pdwBuffer = (unsigned int*)pBuffer;
	pdwBuffer[0] = VMF_FOURCC_CONF;	//! FOURCC CONF
	pdwBuffer[1] = 16;				//! Header size
	pdwBuffer[2] = FOURCC_MDAT;		//! FOURCC of data
	pdwBuffer[3] = 90000;           //! Clock rate of RTP
	printf("[%s][SendConf] 0x%08x, 0x%08x\n", __func__, pdwBuffer[0], pdwBuffer[2]);
}

void* metadata_writer(void *pParam)
{
	(void)pParam;
	//! init srb output
	SRB_HANDLE_T* ptSrbHandle = SRB_InitWriter(METADATA_PIN, METADATA_BUF_SIZE, 4);
	SRB_BUFFER_T tSrbBuffer;
	struct timeval now;
	unsigned int dwSeqNum = 0;

	if(!ptSrbHandle) {
		printf("[%s] SRB_InitWriter fail!\n", __func__);
		return NULL;
	}
	memset(&tSrbBuffer, 0, sizeof(SRB_BUFFER_T));

	while(0 != SRB_SendGetWriterBuff(ptSrbHandle, &tSrbBuffer)) {
		printf("[%s] SRB_SendGetWriterBuff failed.\n", __func__);
	}
	fill_meta_conf(tSrbBuffer.buffer);
	if(0 != SRB_SendGetWriterBuff(ptSrbHandle, &tSrbBuffer)) {
		printf("[%s][SendConf] SRB_SendGetWriterBuff failed.\n", __func__);
	}

	while(!bTerminate) {
		pthread_mutex_lock(&g_ptMetaHandle->tMetaMutex);
		if(META_STOP == g_ptMetaHandle->eCmd) {
			printf("[%s][META_STOP] Stop Meta thread.\n", __func__);
			pthread_cond_wait(&g_ptMetaHandle->tMetaCond, &g_ptMetaHandle->tMetaMutex);
		}
		pthread_mutex_unlock(&g_ptMetaHandle->tMetaMutex);
		if(META_FORCECI_STOP == g_ptMetaHandle->eCmd || META_FORCECI_START == g_ptMetaHandle->eCmd) {
			pthread_mutex_lock(&g_ptMetaHandle->tMetaMutex);
			fill_meta_conf(tSrbBuffer.buffer);
			printf("%s %d\n",__func__, __LINE__);
			g_ptMetaHandle->eCmd = (META_FORCECI_STOP == g_ptMetaHandle->eCmd)? META_STOP:META_START;
			pthread_mutex_unlock(&g_ptMetaHandle->tMetaMutex);
			if(0 != SRB_SendGetWriterBuff(ptSrbHandle, &tSrbBuffer)) {
				printf("[%s] SRB_SendGetWriterBuff failed.\n", __func__);
			}
			continue;
		} else if(META_START == g_ptMetaHandle->eCmd) {
			VMF_VENC_STREAM_DATA_HDR* ptHeader = (VMF_VENC_STREAM_DATA_HDR*)tSrbBuffer.buffer;
			memset(ptHeader, 0, sizeof(VMF_VENC_STREAM_DATA_HDR));

			gettimeofday(&now, NULL);
			ptHeader->dwFourCC = FOURCC_MDAT;
			//ptHeader->dwFrameSec = now.tv_sec;
			//ptHeader->dwFrameUSec = now.tv_usec;
			ptHeader->dwSeqNum = dwSeqNum;
			//ptHeader->bIsKeyFrame = 1;
			dwSeqNum++;
			//! Fill data
			char* pcData = (char*)(tSrbBuffer.buffer + VMF_VENC_OUTPUT_SRB_HEADER);
			snprintf(pcData, METADATA_BUF_SIZE-VMF_VENC_OUTPUT_SRB_HEADER,
				"seconds: %ld, useconds: %ld \n", now.tv_sec, now.tv_usec);
			ptHeader->dwDataBytes = strlen(pcData)+1;
			//printf("[Mdat] %s\n", pcData);
			if(0 != SRB_SendGetWriterBuff(ptSrbHandle, &tSrbBuffer)) {
				printf("[%s] SRB_SendGetWriterBuff failed.\n", __func__);
			}
		}

		usleep(50000);
	}

	if(ptSrbHandle)
		SRB_Release(ptSrbHandle);
	return NULL;
}

int encoder_msg(unsigned int streamNum, const char* cmd, uint8_t* data)
{
	int ret = 0;
	VEncoder* encoder = &(gStreams[streamNum].encoder);
	if (!strcasecmp(cmd, MSG_VENC_START)) {
		ret |= venc_start(encoder);
		if(gSnapshot.enable && 0 == streamNum && streamNum != gSnapshot.stream_index) {
			ret |= venc_start(&(gStreams[gSnapshot.stream_index].encoder));
		}
		if(gMetaEnable && g_ptMetaHandle) {
			unsigned int bStop = (META_STOP == g_ptMetaHandle->eCmd)?1:0;
			pthread_mutex_lock(&g_ptMetaHandle->tMetaMutex);
			g_ptMetaHandle->eCmd = META_START;
			if(bStop)
				pthread_cond_signal(&g_ptMetaHandle->tMetaCond);
			pthread_mutex_unlock(&g_ptMetaHandle->tMetaMutex);
		}
	}
	else if (!strcasecmp(cmd, MSG_VENC_STOP)) {
		ret |= venc_stop(encoder);
		if(gSnapshot.enable && 0 == streamNum && streamNum != gSnapshot.stream_index) {
			ret |= venc_stop(&(gStreams[gSnapshot.stream_index].encoder));
		}
		if(gMetaEnable && g_ptMetaHandle) {
			pthread_mutex_lock(&g_ptMetaHandle->tMetaMutex);
			g_ptMetaHandle->eCmd = META_STOP;
			pthread_mutex_unlock(&g_ptMetaHandle->tMetaMutex);
		}
	}
	else if (!strcasecmp(cmd, MSG_VENC_PRODUCE_HDR)) {
		ret |= VMF_VENC_ProduceStreamHdr(encoder->handle);
		if(gMetaEnable && g_ptMetaHandle) {
			unsigned int bStop = (META_STOP == g_ptMetaHandle->eCmd)?1:0;
			pthread_mutex_lock(&g_ptMetaHandle->tMetaMutex);
			g_ptMetaHandle->eCmd = bStop? META_FORCECI_STOP: META_FORCECI_START;
			printf("%s init MDATA\n",__func__);
			if(bStop) {
				printf("%s signal stop\n",__func__);
					pthread_cond_signal(&g_ptMetaHandle->tMetaCond);
			}
			pthread_mutex_unlock(&g_ptMetaHandle->tMetaMutex);
		}
	}
	else if (!strcasecmp(cmd, MSG_VENC_FORCE_INTRA_FRAME)) {
		if(encoder->config.eCodecType != VMF_VENC_CODEC_TYPE_MJPG)
			ret |= VMF_VENC_SetIntra(encoder->handle);

		if(gMetaEnable && g_ptMetaHandle) {
			pthread_mutex_lock(&g_ptMetaHandle->tMetaMutex);
			g_ptMetaHandle->eCmd = META_FORCECI_START;
			pthread_cond_signal(&g_ptMetaHandle->tMetaCond);
			pthread_mutex_unlock(&g_ptMetaHandle->tMetaMutex);
		}
	}
	else if (!strcasecmp(cmd, MSG_VENC_CHANGE_VIDEO)) {
		msg_video_t* video_msg = (msg_video_t*) data;
		if (video_msg) {

			printf("[streamer_msg] %s() changeVideo: type(%u), width(%u), height(%u), fps(%f), gop(%u), qp(%u), bitrate(%u), min_IQP(%u), max_IQP(%u), min_PQP(%u), max_PQP(%u)\n",
				__func__, video_msg->type, video_msg->w, video_msg->h, video_msg->fps, video_msg->gop, video_msg->qp, video_msg->bitrate, video_msg->minIQp, video_msg->maxIQp, video_msg->minPQp, video_msg->maxPQp);

			VMF_VENC_CONFIG_T* config = &encoder->config;
			unsigned int dwOldWidth = config->dwEncWidth;
			unsigned int dwOldHeight = config->dwEncHeight;


            if ( ((UNSET_INT == (int)video_msg->type) && (config->eCodecType == VMF_VENC_CODEC_TYPE_H264 || config->eCodecType == VMF_VENC_CODEC_TYPE_H265)) || 
                 ((UNSET_INT != (int)video_msg->type) && (video_msg->type == VMF_VENC_CODEC_TYPE_H264 || video_msg->type == VMF_VENC_CODEC_TYPE_H265))) {
                if ( (video_msg->qp != UNSET_INT && video_msg->qp > VMF_H26XENC_MAX_QP) ||
                     (video_msg->maxIQp != UNSET_INT && video_msg->maxIQp > VMF_H26XENC_MAX_QP) ||
                     (video_msg->maxPQp != UNSET_INT && video_msg->maxPQp > VMF_H26XENC_MAX_QP) ) {
                    printf("[streamer_msg] %s() QP should be 0 ~ 51\n", __func__);
        			return -1;
                }
		    }

            config->dwReInit = 0;
            if ((video_msg->bitrate == 0 && encoder->bitrate != 0) || 
                (UNSET_INT != video_msg->bitrate && video_msg->bitrate != 0 && encoder->bitrate == 0) ) {
                config->dwReInit = 1;
            }
            
			if( (UNSET_INT != (int)video_msg->type) && (config->eCodecType != video_msg->type) ) {
				config->eCodecType = video_msg->type;
                
                if (video_msg->type == VMF_VENC_CODEC_TYPE_H264) {
                    encoder->profile = VMF_H264ENC_HIGH;
                } else if (video_msg->type == VMF_VENC_CODEC_TYPE_H265) {
                    encoder->profile = VMF_H265ENC_MAIN;
                }
                
				if( -1 == venc_init_codec(config) ) {
					printf("[streamer_msg] Init codec structure fail.\n");
                    return -1;
				}
			}
			config->bEnableCropping = (VMF_VSRC_APP_MODE_360 == gSource.initopt.eAppMode)?1:0;
			config->dwCropStartX = 0;
			config->dwCropStartY = 0;
			config->dwRequestWidth = 0;
			config->dwRequestHeight = 0;
            config->bWaitComplete = 1;
			
			chk_fill_uint(&config->eCodecType, video_msg->type);
			chk_fill_uint(&config->dwEncWidth, video_msg->w);			
			chk_fill_uint(&config->dwEncHeight, video_msg->h);
			if(dwOldWidth != config->dwEncWidth || dwOldHeight != config->dwEncHeight) {
				if(0 != check_layout_and_size(fec_get_mode(gStreams[0].fec_handle))) {
					config->dwEncWidth = dwOldWidth;
					config->dwEncHeight = dwOldHeight;
				}
			}
			chk_fill_float(&encoder->fps, video_msg->fps);
			chk_fill_uint(&encoder->bitrate, video_msg->bitrate);
			chk_fill_uint(&encoder->gop, video_msg->gop);
			chk_fill_uint(&encoder->qp, video_msg->qp);
		    chk_fill_uint(&encoder->minIQp, video_msg->minIQp);
            chk_fill_uint(&encoder->maxIQp, video_msg->maxIQp);
			chk_fill_uint(&encoder->minPQp, video_msg->minPQp);
            chk_fill_uint(&encoder->maxPQp, video_msg->maxPQp);



            
			if (SRB == g_eType)
				VMF_VENC_OUT_SRB_Setup_Config(&encoder->config, encoder->config.eCodecType, encoder->config.pCodecConfig, encoder->srb_handle);
			else if (SCM == g_eType)
				VMF_VENC_OUT_SCM_Setup_Config(&encoder->config, encoder->config.eCodecType, encoder->config.pCodecConfig, encoder->scm_handle);
			ret |= venc_config(encoder);
			ret |= init_text_overlay(streamNum);
			ret |= VMF_VENC_ProduceStreamHdr(encoder->handle);
		}
		else {
			printf("[streamer_msg] %s() video_msg is NULL\n", __func__);
			ret = -1;
		}
	}
	else if (!strcasecmp(cmd, MSG_VENC_CROP_VIDEO)) {
		msg_video_crop_t* video_crop_msg = (msg_video_crop_t*) data;

		if (video_crop_msg) {
			printf("[streamer_msg] %s() cropVideo: streamer[%d], crop_x(%u), crop_y(%u), crop_width(%u), crop_height(%u)\n"
				, __func__,streamNum,
				video_crop_msg->crop_x, video_crop_msg->crop_y,
				video_crop_msg->crop_width, video_crop_msg->crop_height);
				
			encoder->config.dwEncWidth = video_crop_msg->crop_width;
			encoder->config.dwEncHeight = video_crop_msg->crop_height;
			encoder->config.dwCropStartX = video_crop_msg->crop_x;
			encoder->config.dwCropStartY = video_crop_msg->crop_y;
			encoder->config.bEnableCropping = 1;

			ret |= VMF_VENC_Config(encoder->handle, &encoder->config);
		}
	}
	else if (!strcasecmp(cmd, MSG_VENC_SET_ROI)) {
		msg_roi_t* roi_msg = (msg_roi_t*) data;

		if (roi_msg) {
			printf("[streamer_msg] %s() ROI: enable(%u), window idx(%u), start_x(%u), start_y(%u),\n"
				   " end_x(%u), end_y(%u), qp(%d)\n"
				, __func__,
				roi_msg->enable, roi_msg->window_idx, roi_msg->start_x, roi_msg->start_y,
				roi_msg->end_x, roi_msg->end_y, roi_msg->qp);
			VMF_CODEC_FEATURE_CONFIG_T config;
			VMF_VENC_ROI_WINDOW_T roi;

			memset(&config, 0, sizeof(VMF_CODEC_FEATURE_CONFIG_T));
			memset(&roi, 0, sizeof(VMF_VENC_ROI_WINDOW_T));
			config.eFeatureFlag = VMF_CODEC_FEATURE_ROI_WINDOW;
			config.pData = &roi;
			roi.bEnable = roi_msg->enable;
			roi.dwWindowIdx = roi_msg->window_idx;
			roi.dwStartX = roi_msg->start_x;
			roi.dwStartY = roi_msg->start_y;
			roi.dwEndX = roi_msg->end_x;
			roi.dwEndY = roi_msg->end_y;
			roi.sdwQp = roi_msg->qp;

			ret |= VMF_VENC_ConfigFeature(encoder->handle, &config);
		}
	}
	else if (!strcasecmp(cmd, MSG_VENC_SHOW_FPS)) {
		int bShowfps = *(int *) data;
		if(bShowfps) {
			ret |= venc_start(encoder);
			VMF_SetDebugMessageLevel(VMF_DML_PROFILE);
		} else {
			ret |= venc_stop(encoder);
			VMF_SetDebugMessageLevel(DEFAULT_DEBUG_MESSAGE_LEVEL);
		}
	}    
	return ret;
}

static VMF_VSRC_HANDLE_T *get_vsrc(va_list ap)
{
	(void) ap;
	return gSource.handle;
}

void msg_callback(MsgContext* msg_context, void* user_data __attribute__((__unused__)))
{
	int ret = 0, ret3a = 0;

	printf("[streamer_msg] %s() msg_context->pszHost=%s, msg_context->pszCmd=%s \n", __func__, msg_context->pszHost, msg_context->pszCmd);

	if( !strncasecmp(msg_context->pszHost, "encoder", 7) )
	{
		int stream_num = atoi((msg_context->pszHost+7));
		printf("[streamer_msg] msg_context->host= %s, number: %d\n", msg_context->pszHost, stream_num);
		if( stream_num >= MAX_STREAM ) {
			printf("[streamer_msg] %s() Encoder handle %d is not exist! \n", __func__, stream_num);
			ret = 0;
		}
		else if(!(gStreams[stream_num].encoder.handle)) {
			printf("[streamer_msg] %s() VMF_VENC_HANDLE %d is NULL! \n", __func__, stream_num);
			ret = 0;
		}
		else {
			ret |= encoder_msg(stream_num, msg_context->pszCmd, msg_context->pbyData);
		}
	}
	else if( !strncasecmp(msg_context->pszHost, "source", 6) ) {
		if( !strcasecmp(msg_context->pszCmd, MSG_SRC_SET_OSD) ) {
			msg_osd_t* osd_msg = (msg_osd_t*)(msg_context->pbyData);
			if( UNSET_INT != osd_msg->output_index ) {
				printf("[%s] Stream %d = %s\n", __func__, osd_msg->output_index, osd_msg->str);
				char* tmpStr = gStreams[osd_msg->output_index].text_string;
				gStreams[osd_msg->output_index].text_string = strdup(osd_msg->str);
				ret |= set_text_overlay(osd_msg->output_index);
				if(tmpStr)
					free(tmpStr);
			}
		}
		else if (!strcasecmp(msg_context->pszCmd, "set_black")) {
	        int ret = 0;
	        VEncoder* encoder = &(gStreams[0].encoder);
	        unsigned int value = (unsigned int)(*msg_context->pbyData);
	        printf("Black Screen, value = %u\n", value);

			VMF_CODEC_FEATURE_CONFIG_T feature_config;
			memset(&feature_config, 0, sizeof(VMF_CODEC_FEATURE_CONFIG_T));

			feature_config.eFeatureFlag = VMF_CODEC_FEATURE_BLACK_SCREEN;
			feature_config.pData = &value;
			feature_config.bWaitComplete = 0;
			ret |= VMF_VENC_ConfigFeature(encoder->handle, &feature_config);
		}
		else if( !strcasecmp(msg_context->pszCmd, MSG_SRC_SET_SNAPSHOT) ) {
			msg_snapshot_t* snap_msg = (msg_snapshot_t*)(msg_context->pbyData);
			pthread_mutex_lock(&(gSnapshot.mutex));
			if( UNSET_INT != snap_msg->jpeg_qp ) {
				gSnapshot.qp = snap_msg->jpeg_qp;
			}
			if(gSnapshot.path) {
				free(gSnapshot.path);
				gSnapshot.path = strdup(snap_msg->path);
			}
			pthread_mutex_unlock(&(gSnapshot.mutex));
			printf("[streamer_msg] Snapshot QP: %d, path: %s \n", gSnapshot.qp, gSnapshot.path);
		}
		else if( !strcasecmp(msg_context->pszCmd, MSG_SRC_GET_SNAPSHOT) ) {
			unsigned int* rs_info = (unsigned int*)(msg_context->pbyData);
			printf("[streamer_msg] Stream: %d, Snapshot Resize: %d %d, path: %s\n", gSnapshot.stream_index, rs_info[0],  rs_info[1], gSnapshot.path);
			if(rs_info[0] == 0 || rs_info[1] == 0){
				rs_info[0] = gStreams[gSnapshot.stream_index].lyt_config.tLayout.dwCanvasWidth;
				rs_info[1] = gStreams[gSnapshot.stream_index].lyt_config.tLayout.dwCanvasHeight;
				printf("[streamer_msg] Snapshot resolution change to : %d %d\n", rs_info[0],  rs_info[1]);
			}
			init_snapshot();
			if (g_ptSnapHandle) {
				unsigned int bufsize = rs_info[0] * rs_info[1];
				init_snapshot_buffer(bufsize);
				get_snapshot(rs_info[0], rs_info[1], bufsize);
				release_snapshot_buffer();
				release_snapshot();
			} else {
				printf("[streamer_msg] Can't get a Snapshot ! handle fail\n");
			}
		}
		else if( !strcasecmp(msg_context->pszCmd, MSG_SRC_SET_IFP_PM) ) {
			msg_video_pm_t* ifp_pm_msg = (msg_video_pm_t*)(msg_context->pbyData);
			
			if (ifp_pm_msg) {
				set_ifp_privacy_mask(ifp_pm_msg->enable ,ifp_pm_msg->start_x ,ifp_pm_msg->start_y ,ifp_pm_msg->request_width ,ifp_pm_msg->request_height);
				printf("[streamer] Set IFP Privacy Mask (enable, x, y, w, h) (%d, %d, %d, %d, %d)\n",ifp_pm_msg->enable ,ifp_pm_msg->start_x ,ifp_pm_msg->start_y ,ifp_pm_msg->request_width ,ifp_pm_msg->request_height);
			}
			
			
		}
		else if( !strcasecmp(msg_context->pszCmd, MSG_SRC_SET_ISP_PM) ) {
			msg_video_pm_t* isp_pm_msg = (msg_video_pm_t*)(msg_context->pbyData);
			printf("[streamer] Set ISP Privacy Mask (enable, polygon_edge, x0, y0, ..., x[polygon_edge-1], y[polygon_edge-1]) (%d, %d, ", isp_pm_msg->enable, isp_pm_msg->polygon_edge);
			for(unsigned int i=0 ; i<isp_pm_msg->polygon_edge ; i++){
				if(i==0)
					printf("%d, %d", isp_pm_msg->points[i].dwX, isp_pm_msg->points[i].dwY);
				else
					printf(", %d, %d", isp_pm_msg->points[i].dwX, isp_pm_msg->points[i].dwY);
			}
			printf(")\n");
			set_isp_privacy_mask(isp_pm_msg->enable, isp_pm_msg->polygon_edge, isp_pm_msg->points);
		}
		else if (!strcasecmp(msg_context->pszCmd, MSG_SRC_SET_HDR)) {
			unsigned int* action = (unsigned int*)(msg_context->pbyData);
			unsigned dwSenCnt = gSource.initopt.dwFrontConfigCount;
			
			VMF_VI_OPTION_T atViOpt[VMF_VI_MAX_SEN_NUM];

			memset(&atViOpt, 0, sizeof atViOpt);

			for (unsigned i = 0; i < dwSenCnt; i++) {
				VMF_VI_OPTION_T *ptViOpt = &atViOpt[i];

				//! The first channel index of the sensor
				//! Linear mode => 1 sensor (1 channel)
				//! Fusion mode => 1 sensor (n channel)
				//! Dual mode   => 2 sensor (1 channel per sensor)
				//! No matter what the mode is,
				//! there always is a channel index equal to the corressponding senor sequence.
				ptViOpt->dwIndex = i;
				ptViOpt->eOptionFlag = VI_OPTION_WDR;
				ptViOpt->pData = (void *) action;
			}

			ret |= VMF_VSRC_SetVIOptions(gSource.handle, &atViOpt[0], dwSenCnt);
		}
		else if (!strcasecmp(msg_context->pszCmd, MSG_SRC_CALIBRATION)) {
			msg_calibration_t* cal_msg = (msg_calibration_t*)(msg_context->pbyData);
			int ret_local = -1;
			
			VMF_FEC_CALIBRATE_OUTPUT_T tOutput;
			memset(&tOutput, 0, sizeof(VMF_FEC_CALIBRATE_OUTPUT_T));

			ret_local =  VMF_VSRC_Calibrate(gSource.handle, &tOutput, cal_msg->apply);
			ret |= ret_local;
			if(0 == ret_local) {
				printf("Calibration output: \n");
				printf("\t OffsetX[0]: %f,  OffsetY[0]: %f, OffsetRadius[0]: %f \n", 
					tOutput.afOffsetX[0], tOutput.afOffsetY[0], tOutput.afOffsetRadius[0]);
				printf("\t OffsetX[1]: %f,  OffsetY[1]: %f, OffsetRadius[1]: %f \n", 
					tOutput.afOffsetX[1], tOutput.afOffsetY[1], tOutput.afOffsetRadius[1]);
				if(cal_msg->write_file) {
					FILE *fp = fopen("fec_calibrate.ini", "wb");
					if (fp) {
						fprintf(fp, "[lens0]\n");
						fprintf(fp, "center_offset_x = %f\n", tOutput.afOffsetX[0]);
						fprintf(fp, "center_offset_y = %f\n", tOutput.afOffsetY[0]);
						fprintf(fp, "radius_offset = %f\n", tOutput.afOffsetRadius[0]);
						fprintf(fp, "#Single len uses lens0\n \n[lens1]\n");
						fprintf(fp, "center_offset_x = %f\n", tOutput.afOffsetX[1]);
						fprintf(fp, "center_offset_y = %f\n", tOutput.afOffsetY[1]);
						fprintf(fp, "radius_offset = %f\n", tOutput.afOffsetRadius[1]);
						fclose(fp);
					}
					else
						printf("Open fec_calibrate.ini fail.\n");
				}
				if(cal_msg->apply) {
					if(gStreams[0].fec_handle && (VMF_FEC_METHOD_CGE == gStreams[0].lyt_config.eLayoutMethod))
						ret |= fec_set_output_size(gStreams[0].fec_handle);
				}
			}
		}
		else if (!strcasecmp(msg_context->pszCmd, MSG_SET_FOCUS_OSD)) {
			msg_focus_t* focus_msg = (msg_focus_t*)(msg_context->pbyData);

			if (focus_msg) {
				if(-1 == setup_focus_window(focus_msg->index, focus_msg->enable) ){
					printf("[streamer] config focus windows Fail !\n");
				}
			}
		}
		else if (!strcasecmp(msg_context->pszCmd, MSG_EANBLE_FOCUS_OSD)) {
			unsigned int* bEnable = (unsigned int*)(msg_context->pbyData);
			if(0 == fec_get_mode(gStreams[0].fec_handle)){ // only 1O mode to enable focus OSD
				printf("[streamer] set enable = %d to focus osd process.\n", (int)*bEnable);
				if(-1 == enableFocusOSD_Process(*bEnable)){
					printf("[streamer] run focus osd process FAIL!\n");
				}
			} else {
				printf("[streamer] Fec isn't 1O mode.\n");
			}
		} else if (!strcasecmp(msg_context->pszCmd, MSG_SRC_ISPEE)) {			
			VMF_ISP_OPTION_T tIspOption;
			memset(&tIspOption, 0, sizeof(VMF_ISP_OPTION_T));
			tIspOption.option_flag = ISP_OPTION_EDGE_ENHANCEMENT_SETTINGS;
			tIspOption.adwData[0] = addr2uint(msg_context->pbyData);

			ret |= VMF_VSRC_ConfigISP(gSource.handle, 0, 0, &tIspOption);
		} else if (!strcasecmp(msg_context->pszCmd, MSG_SRC_RESUME_CTRL)) {
			VMF_VSRC_OPTION_T tVsrcOpt;
			tVsrcOpt.eOptionFlag = VSRC_OPTION_RESUME_CONTROL;
			tVsrcOpt.pdwData = (unsigned int*)msg_context->pbyData;

			ret |= VMF_VSRC_SetOptions(gSource.handle, &tVsrcOpt, 1);
		} else if (!strcasecmp(msg_context->pszCmd, MSG_SRC_RESUME_DEBUG)) {
			unsigned int dwDebug = *((unsigned int*)msg_context->pbyData);
			VMF_VSRC_OPTION_T tVsrcOpt;
			tVsrcOpt.eOptionFlag = VSRC_OPTION_RESUME_DEBUG;
			tVsrcOpt.pdwData = &dwDebug;

			ret |= VMF_VSRC_SetOptions(gSource.handle, &tVsrcOpt, 1);
		}
	}
	else if( !strncasecmp(msg_context->pszHost, "fec", 3) ) {
		if( !strcasecmp(msg_context->pszCmd, MSG_FEC_SETUP) ) {
			if(msg_context->pbyData) {
				msg_fec_t* new_fec = (msg_fec_t *)msg_context->pbyData;
				ret = 0;
				if(UNSET_INT != new_fec->mode) {
					ret = check_layout_and_size(new_fec->mode);
				}
				if(UNSET_INT != new_fec->lens) {
					ret = check_lens_type(new_fec->lens);
				}
				if(0 == ret) {
					ret |= fec_do_msg(gStreams[0].fec_handle, msg_context->pbyData);
				}
			}
		}
		else if( !strcasecmp(msg_context->pszCmd, MSG_FEC_DEWARP_SIZE) ) {
			msg_dewarp_t* dewarp_msg = (msg_dewarp_t*)(msg_context->pbyData);
			VMF_VENC_CONFIG_T* config = &(gStreams[0].encoder.config);
			//VEncoder* encoder = &(gStreams[0].encoder);
			char tmpName[100] = {0};
			unsigned int dwOldWidth = config->dwEncWidth;
			unsigned int dwOldHeight = config->dwEncHeight;
			int fec_mode = fec_get_mode(gStreams[0].fec_handle);

			config->dwEncWidth = dewarp_msg->width;
			config->dwEncHeight = dewarp_msg->height;

			if(FEC_LAYOUT_PT == fec_mode ){
				FILE *fd = NULL;
				fd = fopen(dewarp_msg->dat_path, "r");
				if(fd) {
					fclose(fd);
				} else {
					printf("[streamer][PT mode] Unable to open dat file: %s.\n", dewarp_msg->dat_path);
					ret = -1;
				}
			}

			ret |= check_layout_and_size(fec_mode);
			if(0 == ret) {
				ret = venc_release(&(gStreams[0].encoder));
				if (ret) {
					printf("[streamer] venc_release stream 0 faild, ret = %d \n", ret);
				}
				if(fec_mode == FEC_LAYOUT_PT){
					ret |= update_fec_pt(dewarp_msg->dat_path);
					if (ret) {
						printf("[streamer] udpate_fec_pt  failed \n");
					}
				}
				VMF_FEC_LYT_CONFIG_T *lyt = &(gStreams[0].lyt_config);
				lyt->tLayout.dwCanvasWidth  = dewarp_msg->width;
				lyt->tLayout.dwCanvasHeight = dewarp_msg->height;
				lyt->tLayout.dwVideoWidth   = dewarp_msg->width;
				lyt->tLayout.dwVideoHeight  = dewarp_msg->height;			
				ret |= fec_set_output_size(gStreams[0].fec_handle);
				snprintf(tmpName, 100, SRB_DEFAULT_PREFIX"_%d", 1);
				if (0!= venc_init(&(gStreams[0].encoder), tmpName)) {
					printf("[streamer] %s() venc_init stream 0 faild \n", __func__);
				}

				if (set_text_overlay(0) != 0) {
					printf("[streamer] init text overlay stream 0 faild \n");
				}
			}
			else {
				config->dwEncWidth = dwOldWidth;
				config->dwEncHeight = dwOldHeight;
				printf("[streamer] Can not dewarp to %d x %d\n", dewarp_msg->width, dewarp_msg->height);
			}
		}
		else if( !strcasecmp(msg_context->pszCmd, MSG_FEC_BLK_SIZE) ) {
			msg_dewarp_t* dewarp_msg = (msg_dewarp_t*)(msg_context->pbyData);
			VMF_ISP_BLK_CONFIG_T blk_opt;
			blk_opt.dwBlkWidth = dewarp_msg->width;
			blk_opt.dwBlkHeight = dewarp_msg->height;
			VMF_ISP_OPTION_T isp_opt;
			isp_opt.option_flag = ISP_OPTION_BLOCK_SETTING;
			isp_opt.adwData[0] = addr2uint(&blk_opt);
			
			if(0 != VMF_VSRC_ConfigISP(gSource.handle, 0, 0, &isp_opt)) {
				printf("[Streamer] Set block setting fail! \n");
			}				
		}
		else if( !strcasecmp(msg_context->pszCmd, MSG_DUAL_FEC_SETUP) ) {
	
			if (VMF_VSRC_APP_MODE_360 == gSource.initopt.eAppMode) {

				unsigned int *pdwOrigBlendingWidth;
				VMF_FEC_DUAL_OUTPUT_TYPE *peOrigOutputType;
				VMF_ISP_GTR_CONFIG_T dual_cfg[2];
				VMF_ISP_OPTION_T isp_opt;
				char tmpName[100] = {0};
				size_t i;

				pdwOrigBlendingWidth = &gSource.V360InitConfig.dwBlendingWidth;
				peOrigOutputType = &gSource.V360InitConfig.eDualOutputType;
				get_dual_config();
				set_gtr_dual_lens_cfg(dual_cfg);
				dual_cfg[0].bEnable = dual_cfg[1].bEnable = *(unsigned int *)msg_context->pbyData;
				isp_opt.option_flag = ISP_OPTION_GEOMETRIC_TRANSFORM_RENDER_SETTINGS;
				isp_opt.adwData[0] = addr2uint(dual_cfg);

				if (dual_cfg[0].dwBlendingWidth != *pdwOrigBlendingWidth 
					&& dual_cfg[0].bEnable
					&& (VMF_FEC_DUAL_VIDEO_360 == *peOrigOutputType || VMF_FEC_DUAL_VIDEO_RS_ORIGINAL == *peOrigOutputType)) {

					for (i = 0; i < gEncodeStreamCount; i++) {
						if (0 != venc_release(&gStreams[i].encoder)) {
								printf("[streamer %s() venc_release stream %zu failed \n", __func__, i);
						}
					}
					VMF_BIND_Release(gSource.bind_handle);
					VMF_VSRC_Stop(gSource.handle);

					*pdwOrigBlendingWidth = dual_cfg[0].dwBlendingWidth;
					*peOrigOutputType = VMF_FEC_DUAL_VIDEO_360;
					gSource.initopt.tMainLayout.dwVideoWidth
					= gSource.initopt.tMainLayout.dwCanvasWidth
					= gStreams[0].encoder.config.dwEncWidth + dual_cfg[0].dwBlendingWidth*2;

					VMF_VSRC_ReInit(gSource.handle, &gSource.initopt);
					if (VMF_VSRC_Start(gSource.handle, NULL) != 0) {
						printf("[streamer] %s() VMF_VSRC_Start %zu failed\n",__func__, i);
					}
					gSource.bind_handle = vsrc_bind(gSource.handle, 0);
					for (i = 0; i < gEncodeStreamCount; i++) {
						VMF_VENC_CONFIG_T *config = &gStreams[i].encoder.config;
						config->pBind = gSource.bind_handle;
						snprintf(tmpName, 100, SRB_DEFAULT_PREFIX"_%zu", i+1);
						if (0 != venc_init(&gStreams[i].encoder, tmpName)) {
							printf("[streamer] %s() venc_init stream %zu faild \n", __func__, i);
						}
					}
				}

				if(0 != VMF_VSRC_ConfigISP(gSource.handle, 0, 0, &isp_opt)) {
					printf("[Streamer] Set gtr setting fail! \n");
				}

			} else {
				printf("[Streamer] this is use on V360 cmd \n");
			}
		}
		else if( !strcasecmp(msg_context->pszCmd, MSG_DUAL_FEC_ZOOM) ) {
			if (VMF_VSRC_APP_MODE_360 == gSource.initopt.eAppMode) {
				VMF_ISP_GTR_CONFIG_T dual_cfg[2];
				VMF_ISP_OPTION_T isp_opt;
				isp_opt.option_flag = ISP_OPTION_GEOMETRIC_TRANSFORM_RENDER_SETTINGS;
				isp_opt.adwData[0] = addr2uint(dual_cfg);

				get_dual_config();
				set_gtr_dual_lens_cfg(dual_cfg);
				dual_cfg[0].bEnable = dual_cfg[1].bEnable = 1;
				dual_cfg[0].fZoom = dual_cfg[1].fZoom = *((float *)msg_context->pbyData);
				if(0 != VMF_VSRC_ConfigISP(gSource.handle, 0, 0, &isp_opt)) {
					printf("[Streamer] Set zoom setting fail! \n");
				}
		
			} else {
				printf("[Streamer] this is use on V360 cmd \n");
			}
		}
	} else if ((ret3a = proc_3a_opt(msg_context, get_vsrc)) >= 0) {
		if (ret3a > 0)
			printf("%s() proc_3a_opt failed\n", __func__);
	} else if(!strcasecmp(msg_context->pszHost, SR_MODULE_NAME) ){
		if( !strcasecmp(msg_context->pszCmd, SUSPEND_CMD) ) {
			VMF_VSRC_Suspend(gSource.handle); //! suspend

			for (int i=0 ;i<MAX_STREAM; i++) {
				if (gStreams[i].encoder.handle == NULL)
					continue;
				VMF_VENC_Suspend(gStreams[i].encoder.handle);
			}
			MsgBroker_SuspendAckMsg();
		}else if( !strcasecmp(msg_context->pszCmd, RESUME_CMD) ) {
			VMF_VSRC_Resume(gSource.handle); //! resume	
			for (int i=0 ;i<MAX_STREAM; i++) {
				if (gStreams[i].encoder.handle == NULL)
					continue;
				VMF_VENC_Resume(gStreams[i].encoder.handle);
			}
		}
	}else if( !strncasecmp(msg_context->pszHost, "vic", 3) ){
		if( !strcasecmp(msg_context->pszCmd, MSG_VIC_SETUP_FPS) ) {
			unsigned int* dwUvcYuvFps = (unsigned int*) msg_context->pbyData;
			set_vic_fps_option(*dwUvcYuvFps);
		}
	}else if( !strncasecmp(msg_context->pszHost, "eis", 3) ) {
		if( !strcasecmp(msg_context->pszCmd, MSG_EIS_ENABLE) ) {
			if(gSource.initopt.tEngConfig.dwIspMode != VMF_ISP_MODE_EIS) {
				printf("[streamer] %s() Error: Cannot enable/disable EIS function if isp_option != EIS mode!\n", __func__);
			} else {
				VMF_VSRC_OPTION_T tVsrcOpt;
				tVsrcOpt.eOptionFlag = VSRC_OPTION_EIS_ENABLE;
				tVsrcOpt.pdwData = (unsigned int*)msg_context->pbyData;

				ret |= VMF_VSRC_SetOptions(gSource.handle, &tVsrcOpt, 1);
			}
		}  else if( !strcasecmp(msg_context->pszCmd, MSG_EIS_BOUNDARY_CHK) ) {
			if(gSource.initopt.tEngConfig.dwIspMode != VMF_ISP_MODE_EIS) {
				printf("[streamer] %s() Error: Cannot set EIS boundary check if isp_option != EIS mode!\n", __func__);
			} else {
				VMF_VSRC_OPTION_T tVsrcOpt;
				tVsrcOpt.eOptionFlag = VSRC_OPTION_EIS_BOUNDARY_CHECK_SETTING;
				tVsrcOpt.pdwData = (unsigned int*)msg_context->pbyData;

				ret |= VMF_VSRC_SetOptions(gSource.handle, &tVsrcOpt, 1);
			}
		} else if ( !strcasecmp(msg_context->pszCmd, MSG_EIS_SHOW_INFO)) {
            if(gSource.initopt.tEngConfig.dwIspMode != VMF_ISP_MODE_EIS) {
                printf("[streamer] %s() Error: Cannot show EIS information if isp_option != EIS mode!\n", __func__);
            } else {
                VMF_VSRC_OPTION_T tVsrcOpt;
				tVsrcOpt.eOptionFlag = VSRC_OPTION_EIS_SHOW_INFO;
				tVsrcOpt.pdwData = (unsigned int*)msg_context->pbyData;

				ret = VMF_VSRC_SetOptions(gSource.handle, &tVsrcOpt, 1);
            }
        } else if( !strcasecmp(msg_context->pszCmd, MSG_EIS_PREDICT_RATIO) ) {
			if(gSource.initopt.tEngConfig.dwIspMode != VMF_ISP_MODE_EIS) {
				printf("[streamer] %s() Error: Cannot set EIS predict ratio if isp_option != EIS mode!\n", __func__);
			} else {
				VMF_VSRC_OPTION_T tVsrcOpt;
				tVsrcOpt.eOptionFlag = VSRC_OPTION_EIS_PREDICT_RATIO;
				tVsrcOpt.pdwData = (unsigned int*)msg_context->pbyData;

				ret |= VMF_VSRC_SetOptions(gSource.handle, &tVsrcOpt, 1);
			}
		}
	}
	if (ret) {
		printf("[streamer_msg] cmd [%s] failed, ret = %d\n", msg_context->pszCmd, ret);
		//bTerminate = 1;
	}
	if (msg_context->bHasResponse) {
		msg_context->dwDataSize = 0;
	}
}

static int check_orginal_stream(void)
{
	unsigned int dwIfpOutWidth = 0;
	unsigned int dwIfpOutHeight = 0;	
	VMF_VSRC_QUERY_INFO_T tQueryInfo;
	memset(&tQueryInfo, 0, sizeof(VMF_VSRC_QUERY_INFO_T));
	tQueryInfo.dwStreamIdx = 0; // get ifp stream 0 size
	tQueryInfo.eInfoFlag = VMF_VSRC_INFO_IFP_SIZE;
	if (VMF_VSRC_GetInfo(gSource.handle, &tQueryInfo)) {
		printf("[streamer] %s() query ifp stream size failed!\n", __func__);
		return -1;
	} else {
		dwIfpOutWidth = tQueryInfo.adwData[0]; 
		dwIfpOutHeight = tQueryInfo.adwData[1];
	}
	
	for (size_t i = 0; i < gEncodeStreamCount; i++)
	{
		VMF_VENC_CONFIG_T* ptVencConfig = &(gStreams[i].encoder.config);
		if (ptVencConfig->bConnectIfp) {
			//! compare size 
			if (dwIfpOutWidth != ptVencConfig->dwEncWidth  
					|| dwIfpOutHeight != ptVencConfig->dwEncHeight) {
				printf("[%s] Warning: stream %zu ifp size is different than encoder size \n ",__func__, i);
				return 1;
			}
		}
	}
	return 0;
}

void SubSampleMask2x2(unsigned char* pSource, int width, int stride, int height, unsigned char* pDest)
{
        int i,j;
        unsigned char* pLineSrc1 = pSource;
        unsigned char* pLineSrc2 = pLineSrc1 + stride;
        unsigned char* pLineDes = pDest;
        int value;
        for (i=0; i<height/2; i++) {
                for(j=0; j<width/2; j++){
                        value = (pLineSrc1[2*j] + pLineSrc1[2*j+1] + pLineSrc2[2*j] + pLineSrc2[2*j+1])/4;
                        pLineDes[j] = (unsigned char) value;
                }
                pLineDes += stride/2;
                pLineSrc1 = pLineSrc2 + stride;
                pLineSrc2 = pLineSrc1 + stride;

        }
}

static void conf_fill_buffer(VMF_OVERLAY_BUF_CONFIG_T* pBufInfo, unsigned int dwPosX, unsigned int dwPosY,
	unsigned int dwWidth, unsigned int dwHeight, const char* filename,VMF_OVERLAY_MODE overlay_mode)
{
	unsigned int cnt = 0;
	if (!pBufInfo || !filename)
		return;

	FILE *fd = fopen(filename,"r");
	if( !fd )
	{
		printf("[%s] file open error!\n", __func__);
		return;
	}

	pBufInfo->dwPosX = dwPosX;
	pBufInfo->dwPosY = dwPosY;
	pBufInfo->dwWidth = dwWidth;
	pBufInfo->dwHeight = dwHeight;

	unsigned int dwYSize = dwWidth * dwHeight;
	unsigned int dwBufferSize = dwYSize * 3 >> 1;

	if(overlay_mode == VMF_OVERLAY_MONO)
	{
		pBufInfo->pbyBuf = (unsigned char *) malloc(dwYSize );
		if (!pBufInfo->pbyBuf)
		{
			printf("[%s] memory alloc error!\n", __func__);
			fclose(fd);
			return;
		}
		cnt = fread(pBufInfo->pbyBuf, 1, dwYSize , fd);
		if(cnt != dwYSize)
			printf("[%s] error at reading file!\n", __func__);
	}
	else
	{
		pBufInfo->pbyBuf = (unsigned char *) malloc(dwBufferSize);
		if (!pBufInfo->pbyBuf)
		{
			printf("[%s] memory alloc error!\n", __func__);
			fclose(fd);
			return;
		}
		//fill buffer with logo file
		cnt = fread(pBufInfo->pbyBuf, 1, dwBufferSize, fd);
		if(cnt != dwBufferSize)
			printf("[%s] error at reading file!\n", __func__);
	}
	fclose(fd);

	if(overlay_mode == VMF_OVERLAY_COLOR)
	{
		unsigned char* pbyBuf_U  = pBufInfo->pbyBuf + dwYSize;
		unsigned char* pbyBuf_V = pbyBuf_U + (dwYSize >>2 ) ;
		unsigned char * mask_buf = (unsigned char *)malloc(dwBufferSize);
		memcpy(mask_buf, pBufInfo->pbyBuf, dwBufferSize);
		unsigned char* pt_mask_buf = mask_buf;
		unsigned char alpha_mask[4] = {0x00, 0x80, 0xc0, 0xe0};
		unsigned int alpha_level = 3; 		//alpha level 0~3 according to alpha_mask

		//mask
		for(unsigned int i =0 ; i < dwHeight; i++)
		{
			for(unsigned int j=0; j < dwWidth;j++)
			{
				if((pt_mask_buf[j] & 0x80) == 0)
				{
					pt_mask_buf[j] = 0x00;
				}
				else
				{
					pt_mask_buf[j] = 0xFF;
				}
			}
			pt_mask_buf+= dwWidth;
		}

		//modify buffer content in Y planar according to alpha level
		for( unsigned int i =0 ; i < dwYSize ; i++)
			pBufInfo->pbyBuf[i] = (mask_buf[i] & alpha_mask[alpha_level])|(pBufInfo->pbyBuf[i] >> alpha_level);

		SubSampleMask2x2(mask_buf , dwWidth, dwWidth, dwHeight, mask_buf);

		//modify buffer content in U planar according to alpha level
		for(unsigned int i=0; i< dwYSize >>2 ; i++)
			pbyBuf_U[i] = (mask_buf[i] & alpha_mask[alpha_level])|(pbyBuf_U[i] >> alpha_level);      // pm mask U image

		//modify buffer content in V planar according to alpha level
		for(unsigned int i=0; i< dwYSize >>2; i++)
			pbyBuf_V[i] = (mask_buf[i] & alpha_mask[alpha_level])|(pbyBuf_V[i] >> alpha_level);      // pm mask V image

		free(mask_buf);
	}

}

int loadConfig(char* configPath)
{
	dictionary* ini = NULL;
	const char* tmp = NULL;
	char search_str[30] = {0};
	unsigned int i = 0;
	struct stat info;
	unsigned int dwSub0Width = 0, dwSub0Height = 0;

	if(NULL == configPath) {
		//! check file
		if (0 != stat(STREAM_CONFIG_PATH, &info))
			return -1;

		if (!(info.st_mode & S_IFREG))
			return -1;
		ini = iniparser_load(STREAM_CONFIG_PATH);
	}
	else {
		if (0 != stat(configPath, &info))
			return -1;

		if (!(info.st_mode & S_IFREG))
			return -1;
		ini = iniparser_load(configPath);		
	}

	if (ini == NULL) {
		printf("[Config] can't parse file: %s\n", (configPath==NULL)?STREAM_CONFIG_PATH:configPath);
		return -1;
	}

	gSource.sensorCfgCount = iniparser_getint(ini, "streamer:sensor_count", 0);

	if(gSource.sensorCfgCount == 0)
	{
		printf("[Config] sensor count can not be 0 !!!\n");
		iniparser_freedict(ini);
		return -1;
	}
	/*
		Normal: 1 video input, 1 sensor config,  
		Fusion: 1 video input, 2~3 sensor config,
		Dual 360: 2 video input, 2 sensor config, 
	*/
	unsigned int app_mode = gSource.initopt.eAppMode = iniparser_getint(ini, "streamer:source_app_mode", 0); 

	gSource.initopt.ptFrontConfig = gSource.frontConfig;
    gSource.initopt.ptCustomConfig = &gSource.V360InitConfig;
	gSource.initopt.dwFrontConfigCount = (VMF_VSRC_APP_MODE_360 == app_mode) ? 2 : 1;

	if(((gSource.sensorCfgCount == 1) && (app_mode ==  VMF_VSRC_APP_MODE_FUSION || app_mode ==  VMF_VSRC_APP_MODE_360)) ||
		((gSource.sensorCfgCount > 1) && (app_mode ==  VMF_VSRC_APP_MODE_NORMAL || app_mode ==  VMF_VSRC_APP_MODE_14BIT || app_mode ==  VMF_VSRC_APP_MODE_DMA422TO420)))
	{
		printf("[Config] Illeagal app mode(%d) and sensor count(%d) !!!\n", app_mode, gSource.sensorCfgCount);
		iniparser_freedict(ini);
		return -1;
	}

	tmp = iniparser_getstring(ini, "streamer:resource_dir", NULL);
	if(tmp)
		gSource.resourceDir = strdup(tmp);
	tmp = iniparser_getstring(ini, "streamer:autoscene_config", NULL);
	if(tmp && (app_mode != VMF_VSRC_APP_MODE_DMA422TO420))	// Disable autoscene when app_mode == VMF_VSRC_APP_MODE_DMA422TO420
		gSource.initopt.pszAutoSceneConfig = strdup(tmp);

	VMF_VSRC_ENG_CONFIG_T* ptEngConfig = &gSource.initopt.tEngConfig;

	ptEngConfig->dwEnlargeIfp = iniparser_getint(ini, "streamer:enlarge_ifp_out", 0);
    ptEngConfig->bYUV422Plane2Interlace = iniparser_getint(ini, "streamer:YUV422Plane2Interlace", 0);
    
	switch (iniparser_getint(ini, "streamer:isp_option", 0)) {
		case VMF_ISP_MODE_DISABLE:
			ptEngConfig->dwIspMode = VMF_ISP_MODE_DISABLE;
			break;
		case VMF_ISP_MODE_FEC:
			ptEngConfig->dwIspMode = VMF_ISP_MODE_FEC;
			break;
		case VMF_ISP_MODE_RT:
			ptEngConfig->dwIspMode = VMF_ISP_MODE_RT;
			break;
		case VMF_ISP_MODE_DI:
			ptEngConfig->dwIspMode = VMF_ISP_MODE_DI;
			break;
		case VMF_ISP_MODE_EIS:
			ptEngConfig->dwIspMode = VMF_ISP_MODE_EIS;
			break;
			
		default:
			printf("[Config] Illeagal isp mode, it should be 0 ~ 5.\n");
			iniparser_freedict(ini);
			return -1;
	}

	//! calibrate
	if ((0 == stat(fec_calibrate_path, &info)) && (info.st_mode & S_IFREG))
	{
		dictionary* cal_ini = NULL;
		VMF_VSRC_FEC_INIT_CONFIG_T* fec_init = &(gSource.initopt.ptFrontConfig[0].tFecInitConfig);
		cal_ini = iniparser_load(fec_calibrate_path);

		fec_init->fFecCenterOffsetX = iniparser_getdouble(cal_ini, "lens0:center_offset_x", 0);
		fec_init->fFecCenterOffsetY = iniparser_getdouble(cal_ini, "lens0:center_offset_y", 0);
		fec_init->fFecRadiusOffset = iniparser_getdouble(cal_ini, "lens0:radius_offset", 0);
		if(VMF_VSRC_APP_MODE_360 == app_mode) {
			fec_init = &(gSource.initopt.ptFrontConfig[1].tFecInitConfig);	
			fec_init->fFecCenterOffsetX = iniparser_getdouble(cal_ini, "lens1:center_offset_x", 0);
			fec_init->fFecCenterOffsetY = iniparser_getdouble(cal_ini, "lens1:center_offset_y", 0);
			fec_init->fFecRadiusOffset = iniparser_getdouble(cal_ini, "lens1:radius_offset", 0);
		}
		iniparser_freedict(cal_ini);
	}

	int gen = iniparser_getint(ini, "streamer:layout_gen", 0);
	VMF_FEC_METHOD fec_gen = (0 == gen)?VMF_FEC_METHOD_GTR:VMF_FEC_METHOD_CGE;	

	gSource.init_fec_mode = iniparser_getint(ini, "streamer:initial_fec_mode", 0);
	if(gSource.init_fec_mode >= FEC_LAYOUT_MAX_NUM)
		gSource.init_fec_mode = FEC_LAYOUT_ORI;
	gSource.init_fec_app_type = iniparser_getint(ini, "streamer:initial_fec_app_type", 0);
	if(gSource.init_fec_app_type > VMF_FEC_APP_WALL)
		gSource.init_fec_app_type = VMF_FEC_APP_CEIL;
	if(gSource.init_fec_mode == FEC_LAYOUT_PT) {
		printf("[streamer] PT mode only can be used with CGE.\n");
		fec_gen = VMF_FEC_METHOD_CGE;
	}

	tmp = iniparser_getstring(ini, "streamer:focus_windows_cfg", NULL);
	if(tmp)
		gFocusWindowsCfg = strdup(tmp);

	for(i=0;i<gSource.sensorCfgCount;i++)
	{
		snprintf(search_str, 30, "streamer:sensor_cfg%u", i);
		tmp = iniparser_getstring(ini, search_str, NULL);
		if(tmp)
			gSource.sensorCfg[i] = strdup(tmp);	
		if(app_mode != VMF_VSRC_APP_MODE_FUSION) {
			gSource.frontConfig[i].dwSensorConfigCount = 1;	
			gSource.frontConfig[i].apszSensorConfig[0] = gSource.sensorCfg[i];
			gSource.frontConfig[i].tFecInitConfig.eFecMethod = fec_gen;
		}
	}
	if(app_mode == VMF_VSRC_APP_MODE_FUSION) {
		gSource.frontConfig[0].dwSensorConfigCount = gSource.sensorCfgCount;
		for(i=0;i<gSource.sensorCfgCount;i++)
			gSource.frontConfig[0].apszSensorConfig[i] = gSource.sensorCfg[i];
		gSource.frontConfig[0].tFecInitConfig.eFecMethod = fec_gen;
	}

	printf("initial fec mode: %d, initial app type: %d\n", gSource.init_fec_mode, gSource.init_fec_app_type);

	gSource.V360InitConfig.dwBlendingMode = iniparser_getint(ini, "streamer:blending_mode", 1);
	gSource.V360InitConfig.bMultiSsm = iniparser_getint(ini, "streamer:using_multissm", 0);
	gSource.V360InitConfig.dwSkipBlendingWidth = iniparser_getint(ini, "streamer:blending_skip_width", 0);
	gSource.V360InitConfig.bDualCamSync = iniparser_getint(ini, "streamer:dualcam_asc_sync", 1);

	//snapshot
	gSnapshot.enable = iniparser_getint(ini, "streamer:snapshot_en", 0);
	gSnapshot.stream_index = iniparser_getint(ini, "streamer:snapshot_stream_index", 2);
	tmp = iniparser_getstring(ini, "streamer:snapshot_path", NULL);
	if(tmp)
		gSnapshot.path = strdup(tmp);
	gSnapshot.bind_self_enable = iniparser_getint(ini, "streamer:snapshot_bind_en", 0);

	gEncodeStreamCount = iniparser_getint(ini, "streamer:stream_count", 0);
	gEncodeStreamCount = ( gEncodeStreamCount > MAX_STREAM )?MAX_STREAM:gEncodeStreamCount;

	gSource.initopt.tEngConfig.dwReducingSSMUsage = iniparser_getint(ini, "streamer:reducing_ssm_usage", 0);
	gSource.initopt.tEngConfig.dwIfpeBufCount = iniparser_getint(ini, "streamer:ifp_buffer_count", 0);
	gSource.initopt.tEngConfig.dwIspeBufCount = iniparser_getint(ini, "streamer:isp_buffer_count", 0);    
    gSource.initopt.tEngConfig.dwIfpOutDataType = iniparser_getint(ini, "streamer:ifp_output_data_type", 0);
	gSource.initopt.tEngConfig.dwIspOutDataType = iniparser_getint(ini, "streamer:isp_output_data_type", 0);
	//gSource.initopt.bOsdInIFP = iniparser_getint(ini, "streamer:osd_in_ifp", 0);
	gSource.initopt.dwLinearFps = iniparser_getint(ini, "fusion:linear_fps", 0);
	gSource.initopt.dwSkipFrames = iniparser_getint(ini, "fusion:skip_frames", 0);

	tmp = iniparser_getstring(ini, "streamer:second_resource", NULL);
	if(tmp)
		gSource.V360InitConfig.pszSecondResourceDir = strdup(tmp);
	tmp = iniparser_getstring(ini, "streamer:second_asc_config", NULL);
	if(tmp)
		gSource.V360InitConfig.pszSecondAutoSceneConfig = strdup(tmp);
	gSource.initopt.dwResumeAeStable = iniparser_getint(ini, "streamer:resume_ae_stable", 0);
	gSource.initopt.dwResumeSkipFrames = iniparser_getint(ini, "streamer:resume_skip_frame", 0);
	gMetaEnable = iniparser_getint(ini, "streamer:Onvif_M_Support", 0);
	gDrawNnmBox.dwDrawNnmBoxEnable= iniparser_getint(ini, "streamer:draw_nnmbox_enable", 0);
	gDrawNnmBox.dwStreamIdx = iniparser_getint(ini, "streamer:draw_stream_index", 0);
    gSource.initopt.dwRsRateCtrl = iniparser_getint(ini, "streamer:RsRateCtrl", 0);
    gSource.hw_cache_ctrl = iniparser_getint(ini, "streamer:HWCacheCtrl", 0);

	for(i=0;i<gEncodeStreamCount;i++)
	{
		memset(&(gStreams[i].encoder), 0, sizeof(VEncoder));
		VMF_VENC_CONFIG_T* config = &(gStreams[i].encoder.config);
		VEncoder* encoder = &(gStreams[i].encoder);

		snprintf(search_str, 30, "stream%u:codec", i);
		config->eCodecType = (VMF_VENC_CODEC_TYPE)(iniparser_getint(ini, search_str, 0));

        snprintf(search_str, 30, "stream%u:profile", i);
        if (config->eCodecType == VMF_VENC_CODEC_TYPE_H264) {
            encoder->profile = iniparser_getint(ini, search_str, VMF_H264ENC_HIGH);
        } else if (config->eCodecType == VMF_VENC_CODEC_TYPE_H265) {
            encoder->profile = iniparser_getint(ini, search_str, VMF_H265ENC_MAIN);
        }

        

		snprintf(search_str, 30, "stream%u:width", i);
		config->dwEncWidth = iniparser_getint(ini, search_str, 0);
		snprintf(search_str, 30, "stream%u:height", i);
		config->dwEncHeight  = iniparser_getint(ini, search_str, 0);
		snprintf(search_str, 30, "stream%u:fps", i);
		encoder->fps = (float)iniparser_getdouble(ini, search_str, 0);
		snprintf(search_str, 30, "stream%u:connect_orginal_pic", i);
		config->bConnectIfp = iniparser_getint(ini, search_str, 0);
		snprintf(search_str, 30, "stream%u:bitrate", i);
		encoder->bitrate = iniparser_getint(ini, search_str, 200000);
		snprintf(search_str, 30, "stream%u:qp", i);
		encoder->qp = iniparser_getint(ini, search_str, 25);
		if(config->eCodecType == VMF_VENC_CODEC_TYPE_MJPG){
			// Set default snapshot qp from last MJPEG QP
			gSnapshot.qp = encoder->qp;
		}
        snprintf(search_str, 30, "stream%u:minIQp", i);
        encoder->minIQp = iniparser_getint(ini, search_str, 10);
        snprintf(search_str, 30, "stream%u:maxIQp", i);
        encoder->maxIQp = iniparser_getint(ini, search_str, 50);
        snprintf(search_str, 30, "stream%u:minPQp", i);
        encoder->minPQp = iniparser_getint(ini, search_str, 10);
        snprintf(search_str, 30, "stream%u:maxPQp", i);
        encoder->maxPQp = iniparser_getint(ini, search_str, 50);

		snprintf(search_str, 30, "stream%u:gop", i);
		encoder->gop = iniparser_getint(ini, search_str, 30);
		snprintf(search_str, 30, "stream%u:encode_buffer_size", i);
		encoder->encode_buffer_size = iniparser_getint(ini, search_str, 6291456);
		snprintf(search_str, 30, "stream%u:encode_buffer_amount", i);
		encoder->encode_buffer_amount = iniparser_getint(ini, search_str, 4);
		snprintf(search_str, 30, "stream%u:encode_check_size", i);
		encoder->encode_check_size = iniparser_getint(ini, search_str, 0);
		snprintf(search_str, 30, "stream%u:encode_block_writer", i);
		encoder->encode_block_writer = iniparser_getint(ini, search_str, 1);
		snprintf(search_str, 30, "stream%u:encode_limit_frame", i);
		encoder->encode_limit_frame = iniparser_getint(ini, search_str, 1);
		snprintf(search_str, 30, "stream%u:bgcolor_NoSignal_Y", i);
		config->dwNoSignalBackGroundColorY = iniparser_getint(ini, search_str, 0);
		snprintf(search_str, 30, "stream%u:bgcolor_NoSignal_U", i);
		config->dwNoSignalBackGroundColorU = iniparser_getint(ini, search_str, 128);
		snprintf(search_str, 30, "stream%u:bgcolor_NoSignal_V", i);
		config->dwNoSignalBackGroundColorV = iniparser_getint(ini, search_str, 128);
        snprintf(search_str, 30, "stream%u:encode_Iframe_type", i);
		encoder->dwDecodingRefreshType = iniparser_getint(ini, search_str, 1);
		snprintf(search_str, 30, "stream%u:encode_block_mode", i);
		encoder->block_mode = iniparser_getint(ini, search_str, 0);
        snprintf(search_str, 30, "stream%u:encode_process_mode", i);
        encoder->eProcessMode = iniparser_getint(ini, search_str, 0);
        snprintf(search_str, 30, "stream%u:SmartCodecCfg", i);
        tmp = iniparser_getstring(ini, search_str, NULL);
		if(tmp)
			encoder->pSmartCodecCfg = strdup(tmp);
        
		//OSD
		snprintf(search_str, 30, "stream%u:disable_shared_osd", i);
		config->bDisableSharedOsd = iniparser_getint(ini, search_str, 0);	
		snprintf(search_str, 30, "stream%u:osd_enable", i);
		gStreams[i].osd_enable = iniparser_getint(ini, search_str, 0);
		snprintf(search_str, 30, "stream%u:osd_font_size", i);
		gStreams[i].font.nFontSize = iniparser_getint(ini, search_str, 20);
		snprintf(search_str, 30, "stream%u:bufosd_enable", i);
		gStreams[i].bufosd_enable = iniparser_getint(ini, search_str, 0);
		snprintf(search_str, 30, "stream%u:bufosd_x", i);
		gStreams[i].bufosd_x = iniparser_getint(ini, search_str, 0);
		snprintf(search_str, 30, "stream%u:bufosd_y", i);
		gStreams[i].bufosd_y = iniparser_getint(ini, search_str, 0);
		snprintf(search_str, 30, "stream%u:bufosd_width", i);
		gStreams[i].bufosd_width = iniparser_getint(ini, search_str, 0);
		snprintf(search_str, 30, "stream%u:bufosd_height", i);
		gStreams[i].bufosd_height= iniparser_getint(ini, search_str, 0);
		snprintf(search_str, 30, "stream%u:bufosd_filename", i);
		tmp = iniparser_getstring(ini, search_str, NULL);
		if(tmp)
			gStreams[i].bufosd_filename= strdup(tmp);
		snprintf(search_str, 30, "stream%u:osd_str", i);
		tmp = iniparser_getstring(ini, search_str, NULL);
		if(tmp)
			gStreams[i].text_string = strdup(tmp);
		gStreams[i].lyt_config.eLayoutMethod = fec_gen;
		snprintf(search_str, 30, "stream%u:osd_width", i);
		gStreams[i].osd_width = iniparser_getint(ini, search_str, 0);
		snprintf(search_str, 30, "stream%u:osd_height", i);
		gStreams[i].osd_height = iniparser_getint(ini, search_str, 0);
		snprintf(search_str, 30, "stream%u:osd_mode", i);
		gStreams[i].osd_mode = iniparser_getint(ini, search_str, 0);
		snprintf(search_str, 30, "stream%u:keep_frame_ratio", i);
		config->bKeepRatio = iniparser_getint(ini, search_str, 0);
		snprintf(search_str, 30, "stream%u:tuning_enable", i);
		gStreams[i].tuning_enable = iniparser_getint(ini, search_str, 0);
		printf("[%s] Stream %d :\n \tcodec: %d, width: %d, height: %d,fps: %f, connectifp: %d, bitrate: %d,\n"
			"\tqp: %d, gop: %d, osd: %s, osd_mode: %d, KeepRatio: %d\n",
			__func__, i, (int)config->eCodecType, config->dwEncWidth, config->dwEncHeight, 
			encoder->fps, config->bConnectIfp, encoder->bitrate, encoder->qp, encoder->gop, 
			gStreams[i].text_string, gStreams[i].osd_mode, config->bKeepRatio);
        
		//Layout
		VMF_FEC_LYT_CONFIG_T *lyt = &(gStreams[i].lyt_config);
		lyt->dwOutputId = (0 != i && gSnapshot.bind_self_enable)?1:0;
		lyt->tLayout.dwCanvasWidth  = config->dwEncWidth;
		lyt->tLayout.dwCanvasHeight = config->dwEncHeight;
		lyt->tLayout.dwVideoPosX    = 0;
		lyt->tLayout.dwVideoPosY    = 0;
		lyt->tLayout.dwVideoWidth   = config->dwEncWidth;
		lyt->tLayout.dwVideoHeight  = config->dwEncHeight;
		lyt->dwClearBackColor 		= 0;	
		lyt->eGridSize              = VMF_FEC_GRID_8X8;	
		lyt->bCoeffOnly				= 0;
		lyt->bDuplexMode            = iniparser_getint(ini, "streamer:duplex_en", 0);
		lyt->bEisMode			= ((ptEngConfig->dwIspMode == VMF_ISP_MODE_EIS)?1:0);
	}

	dwSub0Width = iniparser_getint(ini, "stream0:Sub0Width", 0);
	dwSub0Height = iniparser_getint(ini, "stream0:Sub0Height", 0);
	if(dwSub0Width != 0 && dwSub0Height != 0) {
		gSource.frontConfig[0].tIfpOutConfig.dwSub0Width = dwSub0Width;
		gSource.frontConfig[0].tIfpOutConfig.dwSub0Height = dwSub0Height;
	}

	if (gDrawNnmBox.dwDrawNnmBoxEnable) {
		memset(&(gStreams[gEncodeStreamCount].encoder), 0, sizeof(VEncoder));
		VMF_VENC_CONFIG_T* config = &(gStreams[gEncodeStreamCount].encoder.config);
		VEncoder* encoder = &(gStreams[gEncodeStreamCount].encoder);
		memcpy(encoder, &(gStreams[gDrawNnmBox.dwStreamIdx].encoder), sizeof(VEncoder));
		memcpy(config, &(gStreams[gDrawNnmBox.dwStreamIdx].encoder.config), sizeof(VMF_VENC_CONFIG_T));
	}

	iniparser_freedict(ini);
	return 0;
}

static void print_usage(const char *name)
{
	if (name) {
		printf("Usage:\t %s \n"
				"\t-D daemon\n"
				"\t-t 0(SRB mode)/1(SCM mode)\n"
				"-h this help\n" , name);
	}
}

static void sig_kill(int signo)
{
	printf("[streamer] receive SIGNAL: %d\n", signo);
	bTerminate = 1;
	if(g_ptMetaHandle != NULL)
		pthread_cond_signal(&g_ptMetaHandle->tMetaCond);
	enableFocusOSD_Process(0);
}

static void* snapshotSaving(void* data __attribute__((unused)))
{
	SRB_BUFFER_T srb_buf;
	SCM_BUFFER_T scm_buf = SCM_BUFFER_T_DEFAULT;
	memset(&srb_buf, 0, sizeof(SRB_BUFFER_T));
	unsigned char* content = NULL;
	time_t trigger_time;
	struct tm local_tm;
	char datetime_string[32] = {0};
	char filename[128] = {0};
	FILE* fp = NULL;
	int ret = -1;
	VMF_VENC_STREAM_DATA_HDR *hdr = NULL;

	snprintf(filename, sizeof(filename), "venc_srb_%d", gSnapshot.stream_index+1);
//	gSnapshot.srb_handle = SRB_InitReader(filename);
	if (SRB == g_eType)
		gSnapshot.handle = SRB_InitReader(filename);
	else if (SCM == g_eType)
		gSnapshot.handle = SCM_InitReader(filename);
//	if(!gSnapshot.srb_handle) {
	if (!gSnapshot.handle) {
		printf("[snapshot] Initialize %s reader fail!(%s)\n", SRB == g_eType ? "SRB" : "SCM", filename);
	}

	while (!bTerminate) {
//		ret = SRB_ReturnReceiveReaderBuff(gSnapshot.srb_handle, &srb_buf);
		if (SRB == g_eType)
			ret = SRB_ReturnReceiveReaderBuff(gSnapshot.handle, &srb_buf);
		else if (SCM == g_eType)
			ret = SCM_ReturnReceiveReaderBuff(gSnapshot.handle, &scm_buf);

		if (ret)
			continue;
		//printf("[Snapshot Reader] get data--->%p\n", srb_buf.buffer);
//		VMF_VENC_STREAM_DATA_HDR *hdr = (VMF_VENC_STREAM_DATA_HDR*)srb_buf.buffer;
//		content = srb_buf.buffer + VMF_VENC_OUTPUT_SRB_HEADER;
		if (SRB == g_eType) {
			if (!srb_buf.buffer)
				continue;
			hdr = (VMF_VENC_STREAM_DATA_HDR *) srb_buf.buffer;
			content = srb_buf.buffer + VMF_VENC_OUTPUT_SRB_HEADER;
		} else if (SCM == g_eType) {
			if (!scm_buf.pbyVirtAddr)
				continue;
			hdr = (VMF_VENC_STREAM_DATA_HDR *) scm_buf.pbyVirtAddr;
			content = scm_buf.pbyVirtAddr + VMF_VENC_OUTPUT_SCM_HEADER;
		}
		//printf("[Snapshot Reader] Get %d bytes data\n ", hdr->dwDataBytes);
		if(hdr->dwDataBytes > 0 && content)
		{
			trigger_time = hdr->dwFrameSec;
			localtime_r(&trigger_time, &local_tm);
			strftime(datetime_string, sizeof(datetime_string), "%Y%m%d_%H%M%S", &local_tm);

			pthread_mutex_lock(&(gSnapshot.mutex));
			if(gSnapshot.path) {
				snprintf(filename, sizeof(filename), "%ssnapshot_%s_%u.%s",
					gSnapshot.path,
					datetime_string,
					hdr->dwFrameUSec / 1000,
					"jpg");
					//VMF_JE_HEADER_JFIF == gSnapshot.jpegType ? "jfif" : "jpg");

				//printf("[snapshot] Save as '%s' (Size: %.2f KBytes)\n", filename, (double)(hdr->dwDataBytes / 1024) );
				fp = fopen(filename, "wb");
			}
			else
				printf("[snapshot] Snapshot path is NULL\n");
			pthread_mutex_unlock(&(gSnapshot.mutex));
			if(fp) {
				fwrite(content, hdr->dwDataBytes, 1, fp);
				fflush(fp);
				fclose(fp);
			}
		}
	}

//	SRB_ReturnReaderBuff(gSnapshot.srb_handle, &srb_buf);
//	SRB_Release(gSnapshot.srb_handle);

	if (SRB == g_eType) {
		SRB_ReturnReaderBuff(gSnapshot.handle, &srb_buf);
		SRB_Release(gSnapshot.handle);
	} else if (SCM == g_eType) {
		SCM_ReturnReaderBuff(gSnapshot.handle, &scm_buf);
		SCM_Release(gSnapshot.handle);
	}

	return NULL;
}

static int check_snapshot_stream(void)
{
	VMF_VENC_CONFIG_T* snap_config = &gStreams[gSnapshot.stream_index].encoder.config;
	VMF_VENC_CONFIG_T* config = &gStreams[0].encoder.config;

	if (snap_config->dwEncWidth == config->dwEncWidth && snap_config->dwEncHeight == config->dwEncHeight)
		return 1;
	else 
		return 0;
}

void vsrc_init_callback(unsigned int width, unsigned int height)
{
	printf("[streamer] VSRC output width: %d, ouput height %d\n", width, height);

	gSource.vic_width = width;
	gSource.vic_height = height;
}

#if SUPPORT_NOSIGNAL_SCREEN
static void vsrc_vistate_callback(unsigned int noSignal)
{
        int ret = 0;
        VEncoder* encoder = &(gStreams[0].encoder);
        printf("Enter vsrc_vistate_callback\n");

	VMF_CODEC_FEATURE_CONFIG_T feature_config;
	memset(&feature_config, 0, sizeof(VMF_CODEC_FEATURE_CONFIG_T));

	feature_config.eFeatureFlag = VMF_CODEC_FEATURE_BLACK_SCREEN;
	feature_config.pData = &noSignal;
	feature_config.bWaitComplete = 0;
	ret |= VMF_VENC_ConfigFeature(encoder->handle, &feature_config);
}
#endif

void vsrc_vi_rawdata_callback(VMF_VSRC_VI_BUFFER_RAWDATA_INFO_T* pViBufferStruct __attribute__((unused)))
{
	// pViBufferStruct->dwWidth: VI width.
	// pViBufferStruct->dwHeight: VI height.
	// pViBufferStruct->dwStride: VI stride.
	// pViBufferStruct->pViBuffer: VI buffer pointer.
	// Note:
	// 1. Please remove __attribute__((unused)) after pViBufferStruct parameter when modifying this function.
	// 2. Do not spend much time in this function. It leads to poor VI performance.

	return;
}

void vsrc_ae_callback(unsigned int bAeStable, unsigned int dwDiscardFrames)
{	
	printf("[streamer] AE stable: %d, Discard frames: %d\n", bAeStable, dwDiscardFrames);

	//! Do not excute a lot of commands, or VI will drop frame.
}

static int set_hw_cache_ctrl(void)
{
	VMF_VSRC_OPTION_T tVsrcOpt;
	VMF_VSRC_HW_CACHE_CONTROL_T tCache;
	memset(&tVsrcOpt, 0, sizeof(tVsrcOpt));
	memset(&tCache, 0, sizeof(tCache));

	tCache.bIfpPrimaryFlush = 1;
	tCache.bIfpSub0Flush = 1;
	tCache.bIfpSub1Flush = 1;
	tCache.bIfpSubIrFlush = 1;
	tCache.bIfpMdFlush = 1;
	tCache.bIfpStatMapFlush = 1;
	tCache.bIspPrimaryFlush = 1;
	tCache.bIspResizeFlush = 1;
	
	tVsrcOpt.eOptionFlag = VSRC_OPTION_CACHE_CONTROL;
	tVsrcOpt.pdwData = (unsigned int *)&tCache;
	return VMF_VSRC_SetOptions(gSource.handle, &tVsrcOpt, 1);
}

int set_text_overlay(int stream_index)
{
	VMF_OVERLAY_TEXT_CONFIG_T* text = &(gStreams[stream_index].osd_text);
	text->dwPosX = 0;
	text->dwPosY = 0;
	text->dwAlign = VMF_TEXT_ALIGN_TOP | VMF_TEXT_ALIGN_RIGHT;
	text->pszText = gStreams[stream_index].text_string;

	VMF_OVERLAY_CONFIG_T* overlay_config = &(gStreams[stream_index].overlay);
	memset(overlay_config, 0, sizeof(VMF_OVERLAY_CONFIG_T));
	//overlay_config->eMode = VMF_OVERLAY_MONO;
	overlay_config->eMode = gStreams[stream_index].osd_mode;
	overlay_config->pszDatetimeFormat =  "%Y/%m/%d %H:%M:%S";
	overlay_config->dwDatetimePosX = 0;
	overlay_config->dwDatetimePosY = 0;
	overlay_config->dwDateTimeAlign = VMF_TEXT_ALIGN_TOP | VMF_TEXT_ALIGN_LEFT;
	overlay_config->dwTextCount = 1;
	overlay_config->ptTextArray = text;
	printf("[%s] stream_index %d(%s), mode = %d\n", __func__, stream_index, text->pszText, (int) gStreams[stream_index].osd_mode );

    overlay_config->tExtraInfo.bTuningEnable = gStreams[stream_index].tuning_enable;

#if TEST_BUFFER_OVERLAY
	if(gStreams[stream_index].bufosd_enable) {
		VMF_OVERLAY_BUF_CONFIG_T* bufConf = &(gStreams[stream_index].bufConf);
		unsigned int dwLogoX = gStreams[stream_index].bufosd_x;
		unsigned int dwLogoY = gStreams[stream_index].bufosd_y;
		unsigned int dwLogoWidth = gStreams[stream_index].bufosd_width;
		unsigned int dwLogoHeight = gStreams[stream_index].bufosd_height;
		char* szLogo_filename = gStreams[stream_index].bufosd_filename;

		if(0 < gStreams[stream_index].osd_width && 0 < gStreams[stream_index].osd_height) {
			memset(bufConf, 0, sizeof(VMF_OVERLAY_BUF_CONFIG_T));

			unsigned int dwStartX = dwLogoX & (~63);

			conf_fill_buffer(bufConf, dwStartX, dwLogoY, dwLogoWidth, dwLogoHeight, szLogo_filename,VMF_OVERLAY_COLOR);
			bufConf->dwAlphaLevel = 3;

			overlay_config->dwBufferCount = 1;
			overlay_config->ptBufArray = bufConf;		
		}
	}
#endif

	return VMF_VENC_ConfigOverlay(gStreams[stream_index].encoder.handle, overlay_config);
}

int init_text_overlay(int stream_index)
{
	int ret = 0;
	if(gStreams[stream_index].osd_enable) {
		FONT_INFO_T* font_info = &(gStreams[stream_index].font);
		font_info->pszFontPath = "DejaVuSans-Bold.ttf";
		font_info->fOutlineWidth = 2; // set 0, if outline is not needed
		font_info->tColorInfo.dwFontColor = 255 | (128<<8) | (128<<16);// Byte 0:y, 1:u, 2:v
		font_info->tColorInfo.dwBorderColor = 0 | (128<<8) | (128<<16); // Byte 0:y, 1:u, 2:v
		font_info->tColorInfo.dwBackColor = 0; // Byte 0:y, 1:u, 2:v, 3:alpha, set 0 as transparent background
		printf("[%s] Set font on stream_index %d \n", __func__, stream_index );
		ret |= VMF_VENC_SetFont(gStreams[stream_index].encoder.handle, font_info);

		ret |= set_text_overlay(stream_index);
	}
	return ret;
}

#if GET_YUV
int vsrc_getYUVs(unsigned int iStreamIdx, char* szFormat, int buf_count)
{
	char          szPin[256]   = {0};
	ssm_handle_t  *ptSsmHandle = NULL;
	ssm_buffer_t  ssm_buf;
	char          path[128]    = {0};
	int           i            = 0;

	if (!buf_count || !szFormat || iStreamIdx >= MAX_STREAM) {
		return -1;
	}
	sprintf(szPin, "%s_%d", SSM_DEFAULT_PREFIX, iStreamIdx);
	printf("[streamer] %s() start get [%d] buffers from vsrc pin:%s!\n", __func__, buf_count, szPin);
	ptSsmHandle = SSM_Reader_Init(szPin);
	if (!ptSsmHandle) {
		printf("[streamer] %s() failed, SSM_Reader_Init failed!\n", __func__);
	}

	memset(&ssm_buf, 0, sizeof(ssm_buffer_t));
	//unsigned int yuv_size = gStreams[0].lyt_config.tLayout.dwCanvasWidth*gStreams[0].lyt_config.tLayout.dwCanvasHeight*3/2;
	for (i = 0; i < buf_count; ++i) {

		FILE         *fp      = NULL;

		SSM_Reader_ReturnReceiveBuff(ptSsmHandle, &ssm_buf);
		VMF_VSRC_SSM_OUTPUT_INFO_T vsrc_ssm_info;
		VMF_VSRC_SSM_GetInfo(ssm_buf.buffer, &vsrc_ssm_info);
		int ssm_ys = vsrc_ssm_info.dwYSize;
		int dw_ys = vsrc_ssm_info.dwYStride*gStreams[0].lyt_config.tLayout.dwCanvasHeight;
		int dw_uv = dw_ys>>2;
		unsigned char* y_start = ssm_buf.buffer + vsrc_ssm_info.dwOffset[0];
		unsigned char* u_start = ssm_buf.buffer + vsrc_ssm_info.dwOffset[1];
		unsigned char* v_start = ssm_buf.buffer + vsrc_ssm_info.dwOffset[2];
		sprintf(path, szFormat, vsrc_ssm_info.dwYStride, gStreams[0].lyt_config.tLayout.dwCanvasHeight, i);
		printf("[GET_YUV] ssm_ys = %d, dwOffset[0] = %d, dwOffset[1] = %d, dwOffset[2] = %d \n", ssm_ys, vsrc_ssm_info.dwOffset[0],vsrc_ssm_info.dwOffset[1], vsrc_ssm_info.dwOffset[2]);
		fp = fopen(path, "wb");
		if (fp) {
			fwrite(y_start, 1, dw_ys, fp);
			fwrite(u_start, 1, dw_uv, fp);
			fwrite(v_start, 1, dw_uv, fp);
			//fwrite(ssm_buf.buffer + VMF_MAX_SSM_HEADER_SIZE, 1, yuv_size, fp);
			printf("[vsrc_verify] %s() %s buffer:[%d] %p!\n", __func__, path, i + 1, ssm_buf.buffer);
			fclose(fp);
		}
		usleep(80000);
	}
	SSM_Reader_ReturnBuff(ptSsmHandle, &ssm_buf);
	SSM_Release(ptSsmHandle);
	return 0;
}
#endif

static int chk_eis_fec_mode(int fec_mode)
{
	//! support mode
	printf("[%s]  fecmode %d \n", __func__, fec_mode);
	if (fec_mode == FEC_LAYOUT_ORI  || 	//! original
			fec_mode == FEC_LAYOUT_P360 || 	//! p360
			fec_mode == FEC_LAYOUT_P360_SEPE ||
			fec_mode == FEC_LAYOUT_P360_HALF ||
			fec_mode == FEC_LAYOUT_P180_O || //! p180 
			fec_mode == FEC_LAYOUT_P180_W || //! p180w
			fec_mode == FEC_LAYOUT_4R  || //! PTZ mode
			fec_mode == FEC_LAYOUT_4R_HCUT ||
			fec_mode == FEC_LAYOUT_1R ||
			fec_mode == FEC_LAYOUT_2R ||
			fec_mode == FEC_LAYOUT_2P180_O) { 
		return 0;
	}

	printf("[%s]EIS mode does NOT support mode %u\n", __func__,  fec_mode);
	return 1;
}

static int chk_iio_node(void)
{
	int sdwRet = -1;
	DIR *dIioNode = NULL;
	struct dirent *entry;
	char aszBufNode[128] = {0};
	FILE *pfBufEnable = NULL;
	const char *pszDevice = "iio:device";
	const char *pszBufEnable = "/buffer/enable";
	int len = strlen(pszDevice);
	unsigned int dwGyroDevNum = 0;
	VMF_VSRC_GYRO_CONFIG_T* ptGyroCfg = &gFecDefValue.tEis.tGyroConfig;
	dIioNode = opendir(IMU_CONFIG_BASE_PATH);
	if(!dIioNode) {
		printf("[streamer] Cannot read in EIS mode.\n");
		goto ERR;
	}
	
	while ((entry = readdir(dIioNode)) != NULL) {
		if (!strncmp(entry->d_name, pszDevice, len)) {
			char *pos = strstr(entry->d_name, pszDevice);
			if (!pos) {
				goto ERR;
			}
			pos += len;
			dwGyroDevNum = atoi(pos);
			break;
		}
	}

	if (ptGyroCfg->ulDeviceNum != dwGyroDevNum) {
		printf("[streamer] gyro_daemon device number %ld setting error.\n", 
			ptGyroCfg->ulDeviceNum);
		goto ERR;
	}

	printf("[%s] gyro_daemon device number %ld\n", __func__, ptGyroCfg->ulDeviceNum);
	snprintf(aszBufNode, 128, "%s%s%d%s", IMU_CONFIG_BASE_PATH, pszDevice, 
		dwGyroDevNum, pszBufEnable);
	pfBufEnable = fopen(aszBufNode, "r");
	if(!pfBufEnable) {
		printf("[%s] Cannot read %s in EIS mode.\n", __func__, aszBufNode);
		goto ERR;
	}

	sdwRet = 0;
ERR:
	if (dIioNode)
		closedir(dIioNode);
	if (pfBufEnable)
		fclose(pfBufEnable);
	return sdwRet;
}

int main(int argc, char* argv[])
{
	int opt;
	int ret = 0;
	bool is_Daemon = false;
	bool bViCallback = false;
	unsigned int i=0;
	char tmpName[100] = {0};
	char* configPath = NULL;
	VMF_VSRC_FEC_INIT_CONFIG_T* ptFecInitCfg = NULL;
	VMF_FEC_DUAL_LENS_CONFIG_T* dual_config = NULL;
	pthread_t tMetaPid = 0;
	memset(&gSource, 0, sizeof(VSource));
	memset(gStreams, 0, sizeof(Stream)*MAX_STREAM );
	memset(&gSnapshot, 0, sizeof(Snapshot));
	pthread_mutex_init(&(gSnapshot.mutex), NULL);

	while (-1 != (opt = getopt(argc, argv, "a:c:t:Dhv")))
	{
		switch(opt)
		{
		case 'c':
			configPath = strdup(optarg);
			break;
		case 'D':
			is_Daemon = true;
			break;
		case 'v':
			bViCallback = true;
			break;
		case 't':
			g_eType = (MEM_TYPE) atoi(optarg);
			break;
		case 'h':
		default:
			print_usage(argv[0]);
			exit(1);
		}
	}

	if(is_Daemon)
		daemon(1, 1);
	
	VMF_SetDebugMessageLevel(VMF_DML_ERROR); //| VMF_DML_TRACE | VMF_DML_DEBUG | VMF_DML_PROFILE
	
	//! register signal
	signal(SIGTERM, sig_kill);
	signal(SIGINT, sig_kill);

	atexit(&clean_3a_opt);

	if(0 != loadConfig(configPath)) 
		exit(1);
	if(configPath)
		free(configPath);
	
	if(0 != loadFocusConfig(gFocusWindowsCfg)){
		printf("[streamer] Error! Can't load focus windows config!!\n");
	}
	if(gFocusWindowsCfg)
		free(gFocusWindowsCfg);

	if(VMF_VSRC_APP_MODE_14BIT != gSource.initopt.eAppMode) {
		unsigned int bEisEnable = (VMF_ISP_MODE_EIS == gSource.initopt.tEngConfig.dwIspMode)?1:0;
		if (bEisEnable && chk_eis_fec_mode(gSource.init_fec_mode)) {
			printf("[streamer] EIS mode does NOT support mode %u\n", gSource.init_fec_mode);
			goto STREAMER_RELEASE;
		}
		
		fec_init_def_cell((void*)gSource.frontConfig, (unsigned int)gSource.initopt.eAppMode, (unsigned int)gSource.init_fec_app_type, bEisEnable);	
		if (bEisEnable && chk_iio_node()) {
			printf("[streamer] Cannot read in EIS mode.\n");
			goto STREAMER_RELEASE;
		}
	}

	gSource.initopt.pszOutPinPrefix = SSM_DEFAULT_PREFIX;
	gSource.initopt.fnInitCallback = vsrc_init_callback;
#if SUPPORT_NOSIGNAL_SCREEN
	gSource.initopt.fnViSignalCallback = vsrc_vistate_callback;
#endif
	gSource.initopt.fnViRawDataCallback = bViCallback ? vsrc_vi_rawdata_callback : NULL;
	gSource.initopt.pszResourceDir = gSource.resourceDir;

	if (VMF_VSRC_APP_MODE_360 == gSource.initopt.eAppMode) {
		dual_config = (VMF_FEC_DUAL_LENS_CONFIG_T*)malloc(sizeof(VMF_FEC_DUAL_LENS_CONFIG_T) * 2);
		memset(dual_config, 0, sizeof(VMF_FEC_DUAL_LENS_CONFIG_T)*2);
		for(i = 0; i < 2; i++) {
			ptFecInitCfg = &gSource.frontConfig[i].tFecInitConfig;
			ptFecInitCfg->ptFecConfig = dual_config + i;
			ptFecInitCfg->eGridSize   = VMF_FEC_GRID_8X8;
			if (get_default_dual360(ptFecInitCfg, i, &gSource.V360InitConfig.eDualOutputType)) {
				printf("[streamer] Load default dual360 setting failed!\n");
				goto STREAMER_RELEASE;
			}
		}
		VMF_VENC_CONFIG_T* config = &gStreams[0].encoder.config;
		
		gSource.V360InitConfig.dwBlendingWidth = gFecDefValue.blending_width;
		gSource.V360InitConfig.dwDynamicWidth = gFecDefValue.dynamic_width;
		gSource.V360InitConfig.dwSearchWidth = gFecDefValue.search_width;
        gSource.V360InitConfig.dwSearchHeight = gFecDefValue.search_height;
		gSource.V360InitConfig.sdwSearchStartX = gFecDefValue.search_start_x;
        gSource.V360InitConfig.sdwSearchStartY = gFecDefValue.search_start_y;
		gSource.V360InitConfig.sdwSearchRange = gFecDefValue.search_range;
		gSource.V360InitConfig.sdwCmpWidth = gFecDefValue.compare_width;
		gSource.V360InitConfig.fFlatThershold = gFecDefValue.flat_threshold;
		
		fec_dual_sensor_compensation(&gSource.V360InitConfig.bSensorCompensation);
		if(VMF_FEC_DUAL_VIDEO_P180_UP_DOWN == gSource.V360InitConfig.eDualOutputType
			|| VMF_FEC_DUAL_VIDEO_1O_UP_DOWN == gSource.V360InitConfig.eDualOutputType) {
			gSource.initopt.tMainLayout.dwVideoWidth = config->dwEncWidth;
			gSource.initopt.tMainLayout.dwCanvasWidth = VMF_64_ALIGN(config->dwEncWidth);
		} else {
			gSource.initopt.tMainLayout.dwVideoWidth = gSource.initopt.tMainLayout.dwCanvasWidth = config->dwEncWidth + dual_config[0].dwBlendingWidth*2;
		}
		gSource.initopt.tMainLayout.dwVideoHeight = gSource.initopt.tMainLayout.dwCanvasHeight = config->dwEncHeight;
		gSource.initopt.tMainLayout.dwVideoPosX = gSource.initopt.tMainLayout.dwVideoPosY = 0;
		config->bEnableCropping = 1;

		if (check_snapshot_stream()) {
			VMF_VENC_CONFIG_T* snap_config = &gStreams[gSnapshot.stream_index].encoder.config;
			snap_config->bEnableCropping = 1;
		}
	}
	else if(gSource.initopt.tEngConfig.dwIspMode == VMF_ISP_MODE_FEC || gSource.initopt.tEngConfig.dwIspMode == VMF_ISP_MODE_EIS) {
		if(0 != check_layout_and_size(gSource.init_fec_mode)) {
			goto STREAMER_RELEASE;
		}		
	}

	gSource.frontConfig[0].tFecInitConfig.dwClearBackColor = 1 | (88<<8) | (250<<16) | (120<<24);
	//! Fill EIS configuration
	if(gSource.initopt.tEngConfig.dwIspMode == VMF_ISP_MODE_EIS) {
		gSource.frontConfig[0].tFecInitConfig.ptEisInit = calloc(1, sizeof(VMF_EIS_INIT_T));
		if(!gSource.frontConfig[0].tFecInitConfig.ptEisInit) {
			printf("[%s] calloc VMF_EIS_INIT_T fail.\n", __func__);
			goto STREAMER_RELEASE;
		}
		set_eis(gSource.frontConfig[0].tFecInitConfig.ptEisInit);
	}
    
	printf("[%s] app mode: %d\n", __func__,  gSource.initopt.eAppMode);
	gSource.handle =  VMF_VSRC_Init(&gSource.initopt);
	if (gSource.handle) {
		if (VMF_VSRC_Start(gSource.handle, NULL) != 0) {
			printf("[streamer] VMF_VSRC_Start failed!\n");
		}
		if(gSource.initopt.dwResumeAeStable) {
			VMF_VSRC_OPTION_T tVsrcOpt;
			VMF_VSRC_AE_CALLBACK_T tAeCallback;
			tAeCallback.fnAeStableCallback = vsrc_ae_callback;
			tVsrcOpt.eOptionFlag = VSRC_OPTION_AE_CALLBACK;
			tVsrcOpt.pdwData = (unsigned int*)&tAeCallback;
			VMF_VSRC_SetOptions(gSource.handle, &tVsrcOpt, 1);
		}		
	}
	else {
		printf("[streamer] VMF_VSRC_Init failed!\n");
		goto STREAMER_RELEASE;
	}

	if (VMF_VSRC_APP_MODE_360 != gSource.initopt.eAppMode 
		&& (gSource.initopt.tEngConfig.dwIspMode == VMF_ISP_MODE_FEC || gSource.initopt.tEngConfig.dwIspMode == VMF_ISP_MODE_EIS)) {
		fec_init_option initopt; //only one dewarp
		memset( &initopt, 0, sizeof(fec_init_option));

		VMF_VENC_CONFIG_T* config = &(gStreams[0].encoder.config);
		initopt.vsrc_handle = gSource.handle;
		initopt.lyt_config =  &(gStreams[0].lyt_config);
		initopt.input_width = gSource.vic_width;
		initopt.input_height = gSource.vic_height;
		initopt.output_width = config->dwEncWidth;
		initopt.output_height = config->dwEncHeight;
		initopt.init_fec_mode = gSource.init_fec_mode;
		initopt.init_fec_app_type = gSource.init_fec_app_type;
		initopt.bEisEnable = (VMF_ISP_MODE_EIS == gSource.initopt.tEngConfig.dwIspMode)?1:0;
		printf("[streamer] VIC width: %d, height: %d, output width: %d, height: %d \n", 
			gSource.vic_width, gSource.vic_height, initopt.output_width, initopt.output_height);
		if(gSource.initopt.tEngConfig.dwIspMode == VMF_ISP_MODE_EIS &&
			(initopt.init_fec_mode == FEC_LAYOUT_4R || initopt.init_fec_mode == FEC_LAYOUT_2R) && get_eis_image_type() == 0) {
			printf("[streamer] Image type (Full-Frame) is NOT allowed with subview number greater than 1\n");
			goto STREAMER_RELEASE;
		}
		
		if(fec_init(&(gStreams[0].fec_handle), &initopt)) {
			printf("[streamer] fec_init() fail.\n");
			goto STREAMER_RELEASE;
		}

		if(gSnapshot.bind_self_enable && (gSnapshot.stream_index < gEncodeStreamCount)) {
			config = &(gStreams[gSnapshot.stream_index].encoder.config);
			initopt.vsrc_handle = gSource.handle;
			initopt.lyt_config =  &(gStreams[gSnapshot.stream_index].lyt_config);
			initopt.input_width = gSource.vic_width;
			initopt.input_height = gSource.vic_height;
			initopt.output_width = config->dwEncWidth;
			initopt.output_height = config->dwEncHeight;
			initopt.init_fec_mode = FEC_LAYOUT_ORI;
			initopt.init_fec_app_type = VMF_FEC_APP_CEIL;
			printf("[streamer] Snapshot output width: %d, height: %d \n", initopt.output_width, initopt.output_height);
			if(fec_init(&gStreams[gSnapshot.stream_index].fec_handle, &initopt))
				goto STREAMER_RELEASE;
		}
	}

	//! warning message 
	if (VMF_VSRC_APP_MODE_360 != gSource.initopt.eAppMode && check_orginal_stream()) {
		printf("[%s] Warning: ifp size is different than encoder size when connect_orginal_pic is on\n",__func__);
	}
	
	gSource.bind_handle = vsrc_bind(gSource.handle, 0);  //only one dewarp
	if(gSnapshot.bind_self_enable && (gSnapshot.stream_index < gEncodeStreamCount))
		gSnapshot.bind_handle = vsrc_bind(gSource.handle, 1);
	for(i = 0; i < gEncodeStreamCount; i++) {
		VMF_VENC_CONFIG_T* config = &(gStreams[i].encoder.config);
		if(VMF_VENC_CODEC_TYPE_NONE == config->eCodecType) {
			VMF_SRC_CONNECT_INFO_T tSrcConnectInfo;
			int sdwRet = -1;

			memset(&tSrcConnectInfo, 0, sizeof(VMF_SRC_CONNECT_INFO_T));
			tSrcConnectInfo.bConnectIfp = config->bConnectIfp;
			tSrcConnectInfo.bKeepRatio = config->bKeepRatio;
			sdwRet =VMF_BIND_Request(gSource.bind_handle, config->dwEncWidth, config->dwEncHeight,
				VMF_32_ALIGN(config->dwEncWidth), gStreams[i].encoder.fps, &tSrcConnectInfo);
			if(sdwRet) {
				printf("[streamer] VMF_BIND_Request failed for stream%d! \r\n", i);
			} else {
				printf("[streamer] VMF_BIND_Request success.\r\n");
				printf("[streamer] SSM pin name: %s\r\n", tSrcConnectInfo.szSrcPin);
			}
		} else {
			config->fnSrcConnectFunc = (VMF_SRC_CONNECT_FUNC) VMF_BIND_Request;
			if(0 != i && gSnapshot.bind_self_enable)
				config->pBind = gSnapshot.bind_handle;
			else
				config->pBind = gSource.bind_handle;
			snprintf(tmpName, 100, SRB_DEFAULT_PREFIX"_%d", i+1);

			if (0 != venc_init(&(gStreams[i].encoder), tmpName)) {
				printf("[streamer] %s() venc_init stream %d faild \n", __func__, i);
				goto STREAMER_RELEASE;
			}

			//init textoverlay
			if (init_text_overlay(i) != 0) {
				printf("[streamer] init text overlay stream %d faild \n", i);
				goto STREAMER_RELEASE;
			}
		}		
	}

	if(gDrawNnmBox.dwDrawNnmBoxEnable) {
		VMF_VENC_CONFIG_T* config = &gStreams[gEncodeStreamCount].encoder.config;
		config->fnSrcConnectFunc = (VMF_SRC_CONNECT_FUNC) Custom_BIND_Request;
		config->pBind = gSource.bind_handle;
		snprintf(tmpName, 100, SRB_DEFAULT_PREFIX"_%d", gEncodeStreamCount+1);
		if (0 != venc_init(&(gStreams[gEncodeStreamCount].encoder), tmpName)) {
			printf("[streamer] %s() venc_init stream %d faild \n", __func__, i);
			goto STREAMER_RELEASE;
		}
		gEncodeStreamCount++;
	}

	if (gSource.hw_cache_ctrl) {
		if (set_hw_cache_ctrl()) {
			printf("[streamer] %s() set hw cache control faild \n", __func__);
		}
	}

	if( gSnapshot.enable && (gSnapshot.stream_index < gEncodeStreamCount) ) {
		//! snapshot saving thread
		if (0 != pthread_create(&gSnapshot.pid, NULL, snapshotSaving, NULL)) {
			printf("[snapshot saving] create thread faild \n");
			goto STREAMER_RELEASE;
		}
	}
	if(gMetaEnable && g_ptMetaHandle == NULL) {
		g_ptMetaHandle = (META_HANDLE_T*)calloc(1, sizeof(META_HANDLE_T));
		pthread_mutex_init(&g_ptMetaHandle->tMetaMutex, NULL);
		pthread_cond_init(&g_ptMetaHandle->tMetaCond, NULL);
		if (0 != pthread_create(&tMetaPid, NULL, metadata_writer, NULL)) {
			printf("[%s] Create metadata_writer thread failed!\n", __func__);
			free(g_ptMetaHandle);
			g_ptMetaHandle = NULL;
		} else {
			pthread_setname_np(tMetaPid, "metadata_writer");
			printf("[%s] Create metadata_writer thread success\n", __func__);
		}
	}

#if GET_YUV	
	char isp_output_format[128] = {0};
	strcpy(isp_output_format, "vsrc_stream_0_%dx%d_420_%03d.yuv");
	vsrc_getYUVs(0, isp_output_format, 5);
#endif	
	MsgBroker_RegisterMsg(VENC_CMD_FIFO);
	MsgBroker_Run(VENC_CMD_FIFO, msg_callback, NULL, &bTerminate);
	MsgBroker_UnRegisterMsg();

STREAMER_RELEASE:
	if ( gPmBuf != NULL ) {
		MemBroker_FreeMemory(gPmBuf);
		gPmBuf = NULL;
	}

	if(gSnapshot.enable && (gSnapshot.stream_index < gEncodeStreamCount)) {
//		SRB_WakeupReader(gSnapshot.srb_handle);
		if (SRB == g_eType)
			SRB_WakeupReader(gSnapshot.handle);
		else if (SCM == g_eType)
			SCM_WakeupReader(gSnapshot.handle);
		if(pthread_join(gSnapshot.pid, NULL))
			printf("[streamer] snapshot thread join failed!\n");
	}

	for(i = 0; i < gEncodeStreamCount; i++)	{
		printf("[streamer] release stream %d \n", i);
		ret = venc_release(&(gStreams[i].encoder));
		if (ret) {
			printf("[streamer] venc_release stream %d faild, ret = %d \n", i, ret);
		}

        if (gStreams[i].bufosd_filename)
            free(gStreams[i].bufosd_filename);

		if(gStreams[i].text_string)
	        free(gStreams[i].text_string);
#if TEST_BUFFER_OVERLAY
		if(gStreams[i].bufConf.pbyBuf)
			free(gStreams[i].bufConf.pbyBuf);
#endif		
	}
	if(NULL != gStreams[0].fec_handle) {
		fec_release(gStreams[0].fec_handle);
		gStreams[0].fec_handle = NULL;
	}	

	/*if(gSnapshot.bind_self_enable && 3 == gEncodeStreamCount) {
		if(NULL != gStreams[2].fec_handle) {
			fec_release(gStreams[2].fec_handle);
			gStreams[2].fec_handle = NULL;
		}	
	}*/
	if(gSnapshot.bind_self_enable && gSnapshot.bind_handle) {
		VMF_BIND_Release(gSnapshot.bind_handle);
		gSnapshot.bind_handle = NULL;
	}

	if(gSource.bind_handle) {
		VMF_BIND_Release(gSource.bind_handle);
		gSource.bind_handle = NULL;
	}

	if (dual_config) {
		free(dual_config);
	}

	for (i = 0; i < gSource.sensorCfgCount; i++) {
		if (gSource.sensorCfg[i])
			free((void*)gSource.sensorCfg[i]);
	}

	if (gSource.initopt.pszAutoSceneConfig) 
        free((void*)gSource.initopt.pszAutoSceneConfig);

	if(gSource.resourceDir)
		free((void*)gSource.resourceDir);
	if(gSource.V360InitConfig.pszSecondResourceDir)
		free((void*)gSource.V360InitConfig.pszSecondResourceDir);
	if(gSource.V360InitConfig.pszSecondAutoSceneConfig)
		free((void*)gSource.V360InitConfig.pszSecondAutoSceneConfig);

	if(gSnapshot.path)
		free(gSnapshot.path);

	pthread_mutex_destroy(&(gSnapshot.mutex));

	if (VMF_VSRC_Stop(gSource.handle) != 0) {
		printf("[streamer] VMF_VSRC_Stop failed!\n");
	}

	VMF_VSRC_Release(gSource.handle);

	if(gMetaEnable && g_ptMetaHandle) {
		pthread_join(tMetaPid, NULL);
		pthread_mutex_destroy(&g_ptMetaHandle->tMetaMutex);
		pthread_cond_destroy(&g_ptMetaHandle->tMetaCond);
		free(g_ptMetaHandle);
	}
	fec_release_def_cell();
	release_focus_osd_memory();
	printf("[%s] quit successfully! \n", argv[0]);

	return 0;
}
