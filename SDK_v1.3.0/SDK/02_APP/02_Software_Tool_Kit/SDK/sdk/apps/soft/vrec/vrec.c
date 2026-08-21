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
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <syslog.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <dirent.h>
#include <sys/mount.h>
#include <fcntl.h>
#include <sys/time.h>
#include <sys/vfs.h>
#include <time.h>
#include <errno.h>
#include <limits.h>
#include <poll.h>
#include <mntent.h>
#include <pthread.h>
#include <iniparser.h>
#include "ShrdBufferSrc.h"

#include <mem_broker.h>

#include <msg_broker.h>
#include <video_encoder.h>

#define USE_DMA_COPY

#define DEFAULT_CONFIG_FILE		"vrec_conf.ini"
#define RECORD_FILE_PREFIX "Record"
/*Record length is 60 sec*/
#define RECORD_LEN 60
//%Y(4)%m(2)%d(2)%H(2)%M(2)%S(2) 4+2+2+2+2+2+1=15
#define RECORD_TIMESTAMP_LEN 15
#define RECORD_FILENAME_LEN 256
#define RECORD_FILEPATH_LEN 1024
//#define RECORD_FILE_LEN (1024*1024*1024)
#define CHECK_MAX_FILESIZE 0xE0000000 //3.75GB
#define VREC_SIGNATURE ".VREC_SIGNATURE"

#define MAX_UBUFFPAYLOAD_SIZE (1*1024*1024)
#define MAX_UBUFFHDR_SIZE (1*1024)

#define MAX_ARRAY_SIZE 1000
#define MAKEFOURCC(ch0, ch1, ch2, ch3)  ((unsigned int)(unsigned char)(ch0) | ((unsigned int)(unsigned char)(ch1) << 8) | ((unsigned int)(unsigned char)(ch2) << 16) | ((unsigned int)(unsigned char)(ch3) << 24 ))

#define FOURCC_JPEG (MAKEFOURCC('J','P','E','G'))
#define FOURCC_H264 (MAKEFOURCC('H','2','6','4'))
#define FOURCC_H265 (MAKEFOURCC('H','2','6','5'))
#define FOURCC_CONF (MAKEFOURCC('C','O','N','F'))
#define FOURCC_G711 (MAKEFOURCC('G','7','1','1'))
#define FOURCC_G726 (MAKEFOURCC('G','7','2','6'))
#define FOURCC_GAMR (MAKEFOURCC('G','A','M','R'))
#define FOURCC_AAC4 (MAKEFOURCC('A','A','C','4'))
#define FOURCC_MP4V (MAKEFOURCC('M','P','V','4'))

#ifdef USE_DMA_COPY
#include <vector_dma.h>
VMF_DMA_HANDLE_T* 		g_dma_handle = NULL;
VMF_DMA_DESCRIPTOR_T* 	g_dma_desc = NULL;
#endif

//#define PRE_RECORDING
#ifdef PRE_RECORDING
#define PREREC_BUFF_NO 5	//5 buffers each one will store a full GOP starting with I-frame (consider 1 I-frame per second)
#define MEM_PREREC_MAX_SIZE (1024*1024*2)		//Buff size
#endif

unsigned int bForceSave = 0;
unsigned int  g_bPreRec = 0;
unsigned int  g_prerec_saved = 0;

int bTerminate = 0;
unsigned int g_dwSaveTimestamp = 0;
char *g_pszTimestampPath = NULL;
FILE *g_pFile;

typedef enum
{
	TYPE_AVI = 0,
	TYPE_MP4v1,
	TYPE_MP4v2
} EContainerType;

typedef enum vrec_command_type
{
	rscRecoderShutDown,
	rscRecoderSuspend,
	rscNoCommand

} EVideoRecordCmd;

typedef enum vrec_bistream_mechanism
{
	MSHRDBUFFER=0,
	MSOCKET=1,
	UNKOWN_MECHANISM=255

}EBistreamMechanism;

#define REC_PATH_LEN 128

typedef struct bitstream_src
{
	char *szSrcPath;
	char *szCmdFifo;
	void* hBistreamSrc;
	unsigned int bEnable;
}TBitstreamSrc;

typedef struct
{
	unsigned int dwDataType; //the same as codec type
	unsigned int dwSec;
	unsigned int dwUSec;
	unsigned int iPayloadLen;
	unsigned int dwTrackID;
	unsigned int bIsIDR;
	unsigned int avi_dwFlags;
	unsigned char* avi_data_chunk;
	unsigned int avi_data_chunk_size;
#ifdef PRE_RECORDING
	short dwMemChunkID;
#endif
} DataBuf;

unsigned char* VideoConfData = NULL;
unsigned char* AudioConfData = NULL;


typedef struct vrec_info
{
	char *szRecordPath;
	char *szPersistencePath;
	char *szUID;
	char *szConfigPath;
	unsigned int dwFps;
	unsigned int PersistenceReserve;
	// char *szStorage;
	unsigned int bEnableCyclicStorage;
	TBitstreamSrc tVideoBitstreamSrc;
	TBitstreamSrc tAudioBitstreamSrc;    
	//! options semaphore to protect option datas
	unsigned int dwRecLen;
	//DWORD		dwRecSize;
	unsigned int dwSizeLimit;//the unit is MBytes

	DataBuf UBufArray[MAX_ARRAY_SIZE*2];
	DataBuf* ReceivedArray;
	DataBuf* WrittingArray;

	int FrameCount;
	int ReceivedUsedSize;
	int WrittingUsedSize;
	pthread_mutex_t VrecMutex;
	pthread_mutex_t CheckerMutex;
	pthread_cond_t VrecCond;
	pthread_cond_t CheckerCond;
	pthread_mutex_t VideoMutex;
	pthread_mutex_t AudioMutex;
	pthread_cond_t VideoCond;
	pthread_cond_t AudioCond;
	EContainerType dwContainerType;
	void* ContainerHandle;
	unsigned int bPause[4]; //! pause status for 4 threads, 0: Video, 1: Audio, 2: Writer, 3: Checker
	unsigned int bAviCreateHeader;
	unsigned int dwMaxFileSize; //! Maximum size of one file, file close when size exceeded this number.
	unsigned int dwFrameRateMode; //! MP4 frame rate mode, 0: Variable Frame Mode. 1: Constant Frame Mode.
#ifdef AVIv2
	unsigned int dwFrameToUpdates;
#endif //
#ifdef PRE_RECORDING
	short wPreRecCall;
	short wOverwrite;
	short wPreRecCurrentChunk;
	short wPacketIDR[PREREC_BUFF_NO];
#endif
}TVRecInfo;

FILE *OpenRecordFile(const char *szRecordFilePath);

static EVideoRecordCmd g_iCommand=rscNoCommand;
static pthread_cond_t ReConfCond = PTHREAD_COND_INITIALIZER;
static pthread_mutex_t ReConfMutex = PTHREAD_MUTEX_INITIALIZER;

TVRecInfo* vrecinfo_ptr = NULL;
void vrec_sighandler(int signo)
{
	if (signo == SIGSEGV)
	{
		printf("?????????????????????????????????\n");
		exit(1);
	}

	if (signo == SIGINT || signo == SIGTERM)
	{	
		printf("Got the SIGINT(%d)\n",SIGINT);
		pthread_mutex_unlock(&vrecinfo_ptr->VrecMutex);
		pthread_mutex_lock(&vrecinfo_ptr->VrecMutex);
		bTerminate = 1;
		pthread_mutex_unlock(&vrecinfo_ptr->VrecMutex);
		g_iCommand = rscRecoderShutDown;
		if (vrecinfo_ptr->tVideoBitstreamSrc.hBistreamSrc)
			ShrdBufSrc_WakeUpToTerminate(vrecinfo_ptr->tVideoBitstreamSrc.hBistreamSrc);
		if (vrecinfo_ptr->tAudioBitstreamSrc.hBistreamSrc)
			ShrdBufSrc_WakeUpToTerminate(vrecinfo_ptr->tAudioBitstreamSrc.hBistreamSrc);
	}
	pthread_mutex_lock(&ReConfMutex);
	pthread_cond_broadcast(&ReConfCond);
	pthread_mutex_unlock(&ReConfMutex);
}

void vrec_signal(int signum, void (*handler)(int))
{
	struct sigaction sigaInst;

	sigaInst.sa_flags = 0;
	sigfillset(&sigaInst.sa_mask);
	sigaInst.sa_handler = handler;

	sigaction(signum, &sigaInst, NULL);
}

void print_usage(void)
{
	fprintf(stderr,	"Usage:\n"
			"    vrec [-D] [-c config_file][-h] [-p pidfile]\n"
			"Options:\n"
			"    -D                 Run as Daemon\n"
			"    -c config_file     Configuration file of Video Recoder\n"
			"    -p pid_file        Write PID to this file\n"
			"    -t 0/1             0(SRB mode)/1(SCM mode)\n"
			"    -h                 This help\n");
}

static char* g_szPidFile = NULL;
static unsigned int bIsDaemon = 0;
static unsigned int bWriterRunning = 1;
static unsigned int bInWrittingStage = 0;
static unsigned int dwTotal_data_size = 0;
//idx: 0-99 for buffer1, 100-199 for buffer2 
#define MEM_CHUNK_ARRAY_SIZE 100
#define MEM_CHUNK_SEG1_IDX 0
#define MEM_CHUNK_SEG2_IDX 50
#define MEM_CHUNK_MAX_SIZE (1024*1024*2) //2097152
unsigned char* MEMORY_CHUNKS_ARRAY[MEM_CHUNK_ARRAY_SIZE] = { NULL };
unsigned char* MEMORY_FREE_CHUNKS_ARRAY[MEM_CHUNK_ARRAY_SIZE] = { NULL };
int CUR_MEM_FREE_CHUNK_USED_SIZE = 0;
int CUR_MEM_CHUNK_IDX = 0;
int CUR_MEM_CHUNK_USED_SIZE = 0;
int CUR_WRITTING_SEG_IDX = 0;

#ifdef PRE_RECORDING
unsigned char*  MEMORY_PREREC_ARRAY[PREREC_BUFF_NO] = { NULL };
unsigned int MEM_PREREC_IDX = 0;
int MEM_PREREC_USED_SIZE = 0;
#endif

long long Frame_time_start = 0;

/* ============================================================================================= */
int genPIDfile(char *szPidFile)
{
	FILE *pid_fp = fopen(szPidFile, "w");

	if (pid_fp == NULL)
	{
		fprintf(stderr, "Can't open %s\n", szPidFile);
		return -1;
	}
	else
	{
		fprintf(pid_fp, "%d\n", getpid());
		fchmod(fileno(pid_fp), S_IRUSR|S_IWUSR|S_IRGRP|S_IROTH);
		fclose(pid_fp);
	}
	return 0;
}

/* ============================================================================================= */
void delPIDfile(char *szPidFile)
{
	FILE *pid_fp = fopen(szPidFile, "r");
	int   iStoredPid;
	int ret;
	if (pid_fp == NULL)
	{
		fprintf(stderr, "Can't open %s\n", szPidFile);
	}
	else
	{
		ret = fscanf (pid_fp, "%d\n", &iStoredPid);
		if(ret) printf("%s %d : fscanf fail \n", __FILE__, __LINE__);
		fclose(pid_fp);
		if(iStoredPid == getpid())
		{
			ret = remove(szPidFile);
			if(ret) printf("%s %d : remove fail \n", __FILE__, __LINE__);
		}
	}
}

int LoadConfig(TVRecInfo *ptVRecInfo)
{
	if (!ptVRecInfo)
	{
		printf("%s %d : ptVRecInfo is NULL! \n", __FILE__, __LINE__);
		return 0;
	}

	dictionary* ini = iniparser_load(ptVRecInfo->szConfigPath);
	const char* str = iniparser_getstring(ini, "General:path", NULL);
	if (str)
		ptVRecInfo->szRecordPath = strdup(str);

	ptVRecInfo->dwSizeLimit = iniparser_getint(ini, "General:reserved", 1024);

	str = iniparser_getstring(ini, "General:persistence_path", NULL);
	if (str)
	{
		char buf[256];
		ptVRecInfo->szPersistencePath= strdup(str);
		sprintf(buf, "mkdir -p %s/videoclips", ptVRecInfo->szPersistencePath);
		system(buf);
	}

	ptVRecInfo->PersistenceReserve = iniparser_getint(ini, "General:persistence_reserved", 1024);


	str = iniparser_getstring(ini, "General:uid", NULL);
	if (str)
		ptVRecInfo->szUID = strdup(str);

	ptVRecInfo->dwFps = iniparser_getint(ini, "General:fps", 30);
	ptVRecInfo->dwRecLen = iniparser_getint(ini, "General:duration", 180);
	ptVRecInfo->bEnableCyclicStorage = iniparser_getint(ini, "General:cyclic_storage", 1);
	ptVRecInfo->bAviCreateHeader = iniparser_getint(ini, "General:avi_with_header", 0);
#ifdef AVIv2
	ptVRecInfo->dwFrameToUpdates = iniparser_getint(ini, "General:frames_to_update", 0);
#endif
	ptVRecInfo->dwMaxFileSize = iniparser_getint(ini, "General:maximum_file_size", 0);
	if (ptVRecInfo->dwMaxFileSize != 0) {
		ptVRecInfo->dwMaxFileSize = 1024*1024*ptVRecInfo->dwMaxFileSize;
		if (ptVRecInfo->dwMaxFileSize > CHECK_MAX_FILESIZE)
			ptVRecInfo->dwMaxFileSize = CHECK_MAX_FILESIZE;
	}
	ptVRecInfo->tVideoBitstreamSrc.bEnable = iniparser_getint(ini, "General:receive_video", 1);
	str = iniparser_getstring(ini, "General:video_path", NULL);
	if (str)
		ptVRecInfo->tVideoBitstreamSrc.szSrcPath = strdup(str);
	str = iniparser_getstring(ini, "General:video_command_fifo", NULL);

	if (str)
		ptVRecInfo->tVideoBitstreamSrc.szCmdFifo = strdup(str);

	ptVRecInfo->tAudioBitstreamSrc.bEnable = iniparser_getint(ini, "General:receive_audio", 0);
	str = iniparser_getstring(ini, "General:audio_path", NULL);
	if (str)
		ptVRecInfo->tAudioBitstreamSrc.szSrcPath = strdup(str);

	str = iniparser_getstring(ini, "General:audio_command_fifo", NULL);
	if (str)
		ptVRecInfo->tAudioBitstreamSrc.szCmdFifo = strdup(str);

	ptVRecInfo->dwContainerType = (EContainerType)iniparser_getint(ini, "General:container_type", 0);
	ptVRecInfo->dwFrameRateMode = (EContainerType)iniparser_getint(ini, "General:frame_rate_mode", 0);

    g_dwSaveTimestamp= iniparser_getint(ini, "General:save_timestamp", 0);
    str = iniparser_getstring(ini, "General:timestamp_path", NULL);
    if (str) {
        g_pszTimestampPath = strdup(str);
    }
    
	iniparser_freedict(ini);

	return 1;
}


int vrec_initial(TVRecInfo** pptVRecInfo, const char *szConfigFile)
{
	TShrdBufSrcInitOpts tShrdBufSrcInitOpts;

	TVRecInfo *ptVRecInfo = (TVRecInfo *)calloc(1, sizeof(TVRecInfo));

	if(ptVRecInfo==NULL)
	{
		return 0;
	}
	*pptVRecInfo = ptVRecInfo;

	ptVRecInfo->szConfigPath=strdup(szConfigFile);

	if (!LoadConfig(ptVRecInfo))
		return 0;

	if (ptVRecInfo->tVideoBitstreamSrc.bEnable)  
	{
		memset(&tShrdBufSrcInitOpts,0x0,sizeof(TShrdBufSrcInitOpts));
		tShrdBufSrcInitOpts.szSharedBuffer=ptVRecInfo->tVideoBitstreamSrc.szSrcPath;
		tShrdBufSrcInitOpts.szCmdFiFoPath=ptVRecInfo->tVideoBitstreamSrc.szCmdFifo;
		if(!ShrdBufferSrc_Initial(&ptVRecInfo->tVideoBitstreamSrc.hBistreamSrc, &tShrdBufSrcInitOpts))
		{	 
			printf("[vrec](%d)ShrdBufferSrc_Initial() failed!!\n",__LINE__);
			return 0;
		}  
	}
	if (ptVRecInfo->tAudioBitstreamSrc.bEnable)  
	{
		memset(&tShrdBufSrcInitOpts,0x0,sizeof(TShrdBufSrcInitOpts));
		tShrdBufSrcInitOpts.szSharedBuffer=ptVRecInfo->tAudioBitstreamSrc.szSrcPath;
		tShrdBufSrcInitOpts.szCmdFiFoPath=ptVRecInfo->tAudioBitstreamSrc.szCmdFifo;
		if(!ShrdBufferSrc_Initial(&ptVRecInfo->tAudioBitstreamSrc.hBistreamSrc, &tShrdBufSrcInitOpts))
		{
			return 0;
		}
	}

	pthread_mutex_init(&ptVRecInfo->VrecMutex, NULL);
	pthread_mutex_init(&ptVRecInfo->CheckerMutex, NULL);
	pthread_cond_init(&ptVRecInfo->VrecCond, NULL);
	pthread_cond_init(&ptVRecInfo->CheckerCond, NULL);
	pthread_mutex_init(&ptVRecInfo->VideoMutex, NULL);
	pthread_mutex_init(&ptVRecInfo->AudioMutex, NULL);
	pthread_cond_init(&ptVRecInfo->VideoCond, NULL);
	pthread_cond_init(&ptVRecInfo->AudioCond, NULL);
	ptVRecInfo->ReceivedUsedSize = 0;
	ptVRecInfo->WrittingUsedSize = 0;
	ptVRecInfo->FrameCount = 0;
	ptVRecInfo->ReceivedArray = ptVRecInfo->UBufArray;
	ptVRecInfo->WrittingArray = ptVRecInfo->UBufArray + MAX_ARRAY_SIZE;
	ptVRecInfo->ContainerHandle = NULL;
	return 1;
}

int vrec_release(TVRecInfo* ptVRecInfo)
{
	int idx;
	if(ptVRecInfo != NULL)
	{
		if(ptVRecInfo->szRecordPath != NULL)
		{
			free(ptVRecInfo->szRecordPath );
			ptVRecInfo->szRecordPath=NULL;
		}

		if(ptVRecInfo->szPersistencePath != NULL)
		{
			free(ptVRecInfo->szPersistencePath);
			ptVRecInfo->szPersistencePath=NULL;
		}

		if(ptVRecInfo->szUID!= NULL)
		{
			free(ptVRecInfo->szUID);
			ptVRecInfo->szUID=NULL;
		}

		if (ptVRecInfo->szConfigPath != NULL)
		{
			free(ptVRecInfo->szConfigPath);
			ptVRecInfo->szConfigPath=NULL;
		}

		if ( ptVRecInfo->tAudioBitstreamSrc.szSrcPath != NULL)
		{

			free( ptVRecInfo->tAudioBitstreamSrc.szSrcPath);
			ptVRecInfo->tAudioBitstreamSrc.szSrcPath=NULL;
		}

		if (ptVRecInfo->tAudioBitstreamSrc.szCmdFifo != NULL)
		{
			free(ptVRecInfo->tAudioBitstreamSrc.szCmdFifo);
			ptVRecInfo->tAudioBitstreamSrc.szCmdFifo=NULL;

		}
		if ( ptVRecInfo->tVideoBitstreamSrc.szSrcPath != NULL)
		{

			free( ptVRecInfo->tVideoBitstreamSrc.szSrcPath);
			ptVRecInfo->tVideoBitstreamSrc.szSrcPath=NULL;
		}

		if (ptVRecInfo->tVideoBitstreamSrc.szCmdFifo != NULL)
		{
			free(ptVRecInfo->tVideoBitstreamSrc.szCmdFifo);
			ptVRecInfo->tVideoBitstreamSrc.szCmdFifo=NULL;

		}
		if (ptVRecInfo->tVideoBitstreamSrc.bEnable)  
		{
			if(!ShrdBufferSrc_Release(&ptVRecInfo->tVideoBitstreamSrc.hBistreamSrc))
			{
				printf("[vrec](%d)ShrdBufferSrc_Release() failed!!\n",__LINE__);
				return -1;
			}  
		}
		if (ptVRecInfo->tAudioBitstreamSrc.bEnable)  
		{
			if(!ShrdBufferSrc_Release(&ptVRecInfo->tAudioBitstreamSrc.hBistreamSrc))
			{
				return -1;
			}
		}  

		for (idx = 0; idx < MEM_CHUNK_ARRAY_SIZE; ++idx)
		{
			if (MEMORY_CHUNKS_ARRAY[idx])
			{
				MemBroker_FreeMemory(MEMORY_CHUNKS_ARRAY[idx]);
			}
		}

		for (idx = 0; idx < CUR_MEM_FREE_CHUNK_USED_SIZE; ++idx)
		{
			if (MEMORY_FREE_CHUNKS_ARRAY[idx])
			{
				MemBroker_FreeMemory(MEMORY_FREE_CHUNKS_ARRAY[idx]);
			}
		}

		pthread_mutex_destroy(&ptVRecInfo->VrecMutex);
		pthread_mutex_destroy(&ptVRecInfo->CheckerMutex);
		pthread_cond_destroy(&ptVRecInfo->VrecCond);
		pthread_cond_destroy(&ptVRecInfo->CheckerCond);
		pthread_mutex_destroy(&ptVRecInfo->VideoMutex);
		pthread_mutex_destroy(&ptVRecInfo->AudioMutex);
		pthread_cond_destroy(&ptVRecInfo->VideoCond);
		pthread_cond_destroy(&ptVRecInfo->AudioCond);

		free(ptVRecInfo);
		ptVRecInfo=NULL;
	}

	return 0;
}

static void vrec_get_codec_str(unsigned int id,char *szCodec,int length)
{

	memset(szCodec,0x0,length);
	switch (id)
	{
		case FOURCC_MP4V:
			strncpy(szCodec,"MP4V",length - 1);
			break;
		case FOURCC_JPEG:
			strncpy(szCodec,"MJPEG",length - 1);
			break;
		case FOURCC_H264:
			strncpy(szCodec,"H264",length - 1);
			break;
		case FOURCC_H265:
			strncpy(szCodec,"H265",length - 1);
			break;
		case FOURCC_G711:
			strncpy(szCodec,"G711",length - 1);
			break;
		case FOURCC_G726:
			strncpy(szCodec,"G726",length - 1);
			break;
		case FOURCC_AAC4:
			strncpy(szCodec,"AAC4",length - 1);
			break;
		case FOURCC_GAMR:
			strncpy(szCodec,"GAMR",length - 1);
			break;
		default:
			strncpy(szCodec,"NONE",length - 1);
	}
	// printf("Codec is %s\n",szCodec);
	return ;
}

static int vrec_gen_filepath(time_t curtime,const char *szRecordPath, char *szRecordFilePath,unsigned int dwAudioDatatype,unsigned int dwVideoDatatype, const char* UID, const char *szRecordType)
{

	char szRecordFileName[ RECORD_FILENAME_LEN];
	char szAudioCodec[16];
	char szVideoCodec[16];

	// static DWORD dwIdex=0;
	if(szRecordFilePath==NULL)
	{
		printf("[vrec](%d)Given the record file path is NULL!\n",__LINE__);
		return -1;
	}
	memset(szRecordFileName,'\0', RECORD_FILENAME_LEN);
	memset(szRecordFilePath,'\0',RECORD_FILEPATH_LEN);
	memset(szAudioCodec,'\0',16);
	memset(szVideoCodec,'\0',16);

	vrec_get_codec_str(dwAudioDatatype,szAudioCodec,16);
	vrec_get_codec_str(dwVideoDatatype,szVideoCodec,16);
	//strftime (szRecordFileName,  RECORD_FILENAME_LEN, "%Y%m%d%H%M%S.avi", localtime(&curtime));
	time(&curtime);
	strftime (szRecordFileName,  RECORD_FILENAME_LEN, "%Y%m%d%H%M%S", localtime(&curtime));
	//snprintf(szRecordFilePath,RECORD_FILEPATH_LEN,"%s/%u_%s",szRecordPath,dwIdex,szRecordFileName);
	//Record_%Y%m%d%H%M%S_[audio_codec]_[video_codec].[record_container]
	if (UID)
		snprintf(szRecordFilePath,RECORD_FILEPATH_LEN,"%s/%s_%s_%s_%s_%s.%s",szRecordPath,RECORD_FILE_PREFIX,szRecordFileName,UID, szAudioCodec,szVideoCodec,szRecordType);
	else
		snprintf(szRecordFilePath,RECORD_FILEPATH_LEN,"%s/%s_%s_%s_%s.%s",szRecordPath,RECORD_FILE_PREFIX,szRecordFileName,szAudioCodec,szVideoCodec,szRecordType);      
	//printf("[vrec](%d)szRecordFilePath=%s szRecordFileName=%s szRecordPath=%s\n",__LINE__,szRecordFilePath,szRecordFileName,szRecordPath);
	//dwIdex++;

	return 0;

}

static int vrec_storage_is_full(const char *szRecordPath,unsigned int dwReversedSize)
{

	unsigned long avalible_size=0;
	struct statfs s;
	if (statfs(szRecordPath, &s) != 0) {
		printf("[vrec](%d)Call statfs for checking the capability of  %s is failed errno %d\n",__LINE__,szRecordPath,errno);
		perror("Error");
		return 1;
	}

	avalible_size = (s.f_bavail >> 10) * (s.f_bsize >> 10);
	if (avalible_size <= dwReversedSize)
	{
		printf("[vrec](%d)Because %9lu Mbytes (avalible size) smaller than %u Mbytes, %s is full\n",__LINE__,avalible_size,dwReversedSize,szRecordPath);
		return 1;
	}

	return 0;

}
//The valid filename looks like:  Reocrd_%Y%m%d%H%M%S_[AudioCodec]_[VideoCodec].avi.
static unsigned int is_valid_record_filename(const char *szName)
{
	unsigned int bRet=0;
	unsigned int bIsValidPrefix=0;
	unsigned int bIsValidTimeStamp=0;
	int iCheckTriggerTimeCount=0;
	char szFileName[RECORD_FILENAME_LEN];
	char szTriggerTime[RECORD_TIMESTAMP_LEN];
	char szYear[5] = {'\0'}, szMon[3] = {'\0'}, szMday[3] = {'\0'}, szHour[3] = {'\0'}, szMin[3] = {'\0'}, szSec[3] = {'\0'};
	char szRecordPrefix[16] = {'\0'};
	char *szTmp;

	szRecordPrefix[0]= '\0';
	szFileName[0]= '\0';
	szTriggerTime[0]= '\0';

	snprintf(szFileName, RECORD_FILENAME_LEN, "%s",szName);
	//printf("%d\n",__LINE__);
	szTmp=strtok(szFileName,"_.");
	if(szTmp!=NULL)
	{
		strncpy(szRecordPrefix, szTmp,16);
		szRecordPrefix[15]= '\0';
		//printf("%dszRecordPrefix=%s\n",__LINE__,szRecordPrefix);

		if(strlen(RECORD_FILE_PREFIX)==strlen(szRecordPrefix))
		{
			if(strncmp(szRecordPrefix,RECORD_FILE_PREFIX,strlen(RECORD_FILE_PREFIX))==0)
			{
				bIsValidPrefix=1;
			}
		}
	}

	//printf("%d\n",__LINE__);
	szTmp=strtok(NULL,"_.");
	if(szTmp!=NULL)
	{
		strncpy(szTriggerTime,szTmp,RECORD_TIMESTAMP_LEN);
		szTriggerTime[RECORD_TIMESTAMP_LEN - 1] = '\0';
		//printf("%d szTriggerTime=%s\n",__LINE__,szTriggerTime);

		//%Y(4)%m(2,01~12)%d(2,01~31)%H(2,00~23)%M(2,00~59)%S(2,00~61)
		if(strlen(szTriggerTime)==(RECORD_TIMESTAMP_LEN-1))
		{	
			unsigned int dwPos = 0;

			iCheckTriggerTimeCount=0;

			#define CPY(dst, src, pos, len) \
			do { \
				snprintf(&dst[0], (sizeof dst), "%.*s", len, &src[pos]); \
				pos += len; \
			} while (0)

			CPY(szYear, szTriggerTime, dwPos, 4);
			CPY(szMon,  szTriggerTime, dwPos, 2);
			CPY(szMday, szTriggerTime, dwPos, 2);
			CPY(szHour, szTriggerTime, dwPos, 2);
			CPY(szMin,  szTriggerTime, dwPos, 2);
			CPY(szSec,  szTriggerTime, dwPos, 2);

			if(strncmp(szYear,"0000",4)!=0)
			{
				if(atoi(szYear)!=0)
				{
					iCheckTriggerTimeCount++;//1
				}  

			}
			if(strncmp(szMon,"00",2)!=0)
			{
				if(atoi(szMon)!=0)
				{
					if(atoi(szMon)>=1 && atoi(szMon) <= 12)
					{
						iCheckTriggerTimeCount++;//2
					}	    
				}  

			}
			if(strncmp(szMday,"00",2)!=0)
			{
				if(atoi(szMday)!=0)
				{ 
					if(atoi(szMday)>=1 && atoi(szMday) <= 31)
					{
						iCheckTriggerTimeCount++;//3
					}	 
				}  

			}
			if(atoi(szHour)>=0 && atoi(szHour) <= 23)
			{
				iCheckTriggerTimeCount++;//4
			}	
			if(atoi(szMin)>=0 && atoi(szMin) <= 59)
			{
				iCheckTriggerTimeCount++;//5
			}
			if(atoi(szSec)>=0 && atoi(szSec) <= 61)
			{
				iCheckTriggerTimeCount++;//6
			}
			if(iCheckTriggerTimeCount==6)
			{
				bIsValidTimeStamp=1;
			}

		}  
	}


	if(bIsValidPrefix && bIsValidTimeStamp)
	{
		bRet=1;
	}

	return bRet;

}
static void vrec_check_oldest_recordfile(const char *szRecordPath, unsigned int dwReversedSize)
{
	char filepath[512] = { 0 };
	struct dirent **namelist = NULL;
	//n includes "." and ".."
	int n = scandir(szRecordPath, &namelist, 0, alphasort);
	printf("[vrec](%d)There are %d files in %s\n",__LINE__, n - 2, szRecordPath);

	if (n > 0)
	{
		//The oldest file could be *.3gp or *.avi
		int file_idx;
		for (file_idx = 0; file_idx < n; ++file_idx)
		{
			if (is_valid_record_filename(namelist[file_idx]->d_name)==0)
				continue;

			snprintf(filepath, 512, "%255s/%255s", szRecordPath, namelist[file_idx]->d_name);

			unlink(filepath);

			if (!vrec_storage_is_full(szRecordPath, dwReversedSize))
				break;
		}

		while (n--) {
			free(namelist[n]);
		}
		free(namelist);
	}
}

static int vrec_create_recordfile(void* hContainer,
		time_t curtime_for_record,
		const char *szRecordPath,
		const char *UID,
		char *szRecordFilePath,
		unsigned char* ptPreVideoConfBufInfo,
		unsigned char* ptPreAudioConfBufInfo,
		EContainerType dwContainerType,
		TVRecInfo* ptVRecInfo,
		unsigned int dwFps,
		unsigned int dwRecLen
		)
{
	unsigned int dwVideoDataType = (ptPreVideoConfBufInfo)? *((unsigned int*)ptPreVideoConfBufInfo):0;
	unsigned int dwAudioDataType = (ptPreAudioConfBufInfo)? *((unsigned int*)ptPreAudioConfBufInfo):0;

	if(vrec_gen_filepath(curtime_for_record,szRecordPath,szRecordFilePath,dwAudioDataType,dwVideoDataType, UID, (dwContainerType==TYPE_MP4v1 || dwContainerType==TYPE_MP4v2)?"mp4":"avi") !=0)
	{
		printf("[vrec](%d)Call vrec_gen_filepath() is failed!\n",__LINE__);
		return -1;
	}

	if(dwContainerType == TYPE_MP4v1||dwContainerType == TYPE_MP4v2)
	{
		MP4CreateOptions tCreateOpt;
		memset(&tCreateOpt,0x0,sizeof(MP4CreateOptions));
		tCreateOpt.szMP4File = szRecordFilePath;
		tCreateOpt.dwVideoTrackNum = (ptPreVideoConfBufInfo)? 1:0;
		tCreateOpt.dwAudioTrackNum = (ptPreAudioConfBufInfo)? 1:0;
		tCreateOpt.ptVideoTrackBufInfo[0] = ptPreVideoConfBufInfo;
		tCreateOpt.ptAudioTrackBufInfo[0] = ptPreAudioConfBufInfo;

		if(dwContainerType == TYPE_MP4v2) {
			tCreateOpt.dwFPS = dwFps;
			tCreateOpt.dwDurationSec = dwRecLen;
		}

		printf("[vrec](%d) tCreateOpt.szMP4File=%s\n",__LINE__, tCreateOpt.szMP4File);
		printf("[vrec](%d)tInitData.dwVideoTrackNum=%u\n",__LINE__, tCreateOpt.dwVideoTrackNum);
		printf("[vrec](%d)tInitData.dwAudioTrackNum=%u\n",__LINE__, tCreateOpt.dwAudioTrackNum);
		printf("[vrec](%d)tInitData.ptVideoTrackUBufInfo=%p\n",__LINE__, ptPreVideoConfBufInfo);
		printf("[vrec](%d)tInitData.ptAudioTrackUBufInfo=%p\n",__LINE__, ptPreAudioConfBufInfo);

		if(MP4C_CreateFile(hContainer, &tCreateOpt, (unsigned int)dwContainerType, ptVRecInfo->dwFrameRateMode) == 0)
		{
			return 1;
		}
	}
	else
	{
		AVICCreateOptions  tCreateOpt;
		memset(&tCreateOpt,0x0,sizeof(AVICCreateOptions));
		tCreateOpt.szAVIFile = szRecordFilePath;
		tCreateOpt.dwVideoTrackNum = (ptPreVideoConfBufInfo)? 1:0;
		tCreateOpt.dwAudioTrackNum = (ptPreAudioConfBufInfo)? 1:0;
		tCreateOpt.ptVideoTrackBufInfo[0] = ptPreVideoConfBufInfo;
		tCreateOpt.ptAudioTrackBufInfo[0] = ptPreAudioConfBufInfo;
		tCreateOpt.dwAviCreateHeader = ptVRecInfo->bAviCreateHeader;
		#ifdef AVIv2
		tCreateOpt.dwRecLen = ptVRecInfo->dwRecLen;
		tCreateOpt.dwFrameToUpdate = ptVRecInfo->dwFrameToUpdates;
		#endif 
		printf("[vrec](%d) tCreateOpt.szAVIFile=%s\n",__LINE__, tCreateOpt.szAVIFile);
		printf("[vrec](%d)tInitData.dwVideoTrackNum=%u\n",__LINE__, tCreateOpt.dwVideoTrackNum);
		printf("[vrec](%d)tInitData.dwAudioTrackNum=%u\n",__LINE__, tCreateOpt.dwAudioTrackNum);
		printf("[vrec](%d)tInitData.ptVideoTrackUBufInfo=%p\n",__LINE__, ptPreVideoConfBufInfo);
		printf("[vrec](%d)tInitData.ptAudioTrackUBufInfo=%p\n",__LINE__, ptPreAudioConfBufInfo);

		if (AVIC_CreateFile(hContainer, &tCreateOpt) == 0)
			return 1;
	}
	return 0;
}

static int vrec_close_file(TVRecInfo* ptVRecInfo, int duration_ms)
{
	int sRet = 0;

	if(ptVRecInfo->dwContainerType == TYPE_MP4v1|| ptVRecInfo->dwContainerType == TYPE_MP4v2)
	{
		if(MP4C_CloseFile(ptVRecInfo->ContainerHandle, (unsigned int)ptVRecInfo->dwContainerType, ptVRecInfo->dwFrameRateMode) != 0)
		//if(MP4C_CloseFileWithDuration(ptVRecInfo->ContainerHandle, ptVRecInfo->dwContainerType, (unsigned int)duration_ms) != 0)
		{
			printf("[vrec](%d)MP4C_CloseFile() is failed!\n",__LINE__);
			sRet = -1;
		}
	}
	else
	{
		if (duration_ms < 0)
			duration_ms = 0;
		if (AVIC_CloseFile(ptVRecInfo->ContainerHandle, duration_ms) != 0)
		{
			printf("[vrec](%d)AVIC_CloseFile() is failed!\n",__LINE__);
			sRet = -1;
		}
	}

	return sRet;
}

#ifdef PRE_RECORDING

int prerec_memory_init()
{
	int ret = 0;
	for(int j = 0 ; j <  PREREC_BUFF_NO ; j++)
	{
		MEMORY_PREREC_ARRAY[j] = (unsigned char*)MemBroker_GetMemory(MEM_PREREC_MAX_SIZE,0);
		if(NULL == MEMORY_PREREC_ARRAY[j])
		{
			printf("MEMORY_PREREC_ARRAY[%d] allocate memory error!\n",j);
			ret = 1;
			break;
		}
	}
	return ret;
}

void prerec_memory_release()
{
	for (int idx = 0; idx < PREREC_BUFF_NO; ++idx)
		{
			if (MEMORY_PREREC_ARRAY[idx])
			{
				MemBroker_FreeMemory(MEMORY_PREREC_ARRAY[idx]);
			}
		}
}

void* allocate_prerec_memory(int size, unsigned int isIDR,  short *MemChunkID)
{
	void* ptr;

	if (isIDR)		//the memory requested cant be allocated in current chunk
	{
		++MEM_PREREC_IDX;
		MEM_PREREC_USED_SIZE= 0;
	}
	if(MEM_PREREC_IDX >= PREREC_BUFF_NO)
	{
		MEM_PREREC_IDX = 0;
	}
	ptr = MEMORY_PREREC_ARRAY[MEM_PREREC_IDX] + MEM_PREREC_USED_SIZE;		//pointer gets the memory address
	*MemChunkID =(short) MEM_PREREC_IDX;

	//make sure 8-byte alignment
	MEM_PREREC_USED_SIZE = (MEM_PREREC_USED_SIZE + size + 7) & (~0x7);

	return ptr;
}

static void reset_prerec_mem(void)
{
	printf("		reset_prerec_mem \n");
	MEM_PREREC_IDX = 0;
	MEM_PREREC_USED_SIZE= 0;
}

static int vprerec_validate_idx(short value2, short value1, short max)
{
	int ret = 0;

	if (value1 > value2)
		value2	+=	max;

	ret = value2 - value1;
	return ret;
}

#endif

static pthread_mutex_t allocate_mutex = PTHREAD_MUTEX_INITIALIZER;

void* allocate_memory(int size)
{
	void* ptr;
	pthread_mutex_lock(&allocate_mutex);

	if ((CUR_MEM_CHUNK_USED_SIZE + size) >= MEM_CHUNK_MAX_SIZE)
	{
		++CUR_MEM_CHUNK_IDX;
	}

	if (MEMORY_CHUNKS_ARRAY[CUR_MEM_CHUNK_IDX] == NULL)
	{
		if (CUR_MEM_FREE_CHUNK_USED_SIZE > 0)
		{
			MEMORY_CHUNKS_ARRAY[CUR_MEM_CHUNK_IDX] = MEMORY_FREE_CHUNKS_ARRAY[--CUR_MEM_FREE_CHUNK_USED_SIZE];
			MEMORY_FREE_CHUNKS_ARRAY[CUR_MEM_FREE_CHUNK_USED_SIZE] = NULL;
		}
		else
		{
			MEMORY_CHUNKS_ARRAY[CUR_MEM_CHUNK_IDX] = (unsigned char*)MemBroker_GetMemory(MEM_CHUNK_MAX_SIZE, 0);
			if(NULL == MEMORY_CHUNKS_ARRAY[CUR_MEM_CHUNK_IDX])
			{
				printf("MEMORY_CHUNKS_ARRAY[CUR_MEM_CHUNK_IDX] allocate memory error! %d\n",CUR_MEM_CHUNK_IDX);
				CUR_MEM_CHUNK_IDX -= 1;
				pthread_mutex_unlock(&allocate_mutex);
				return NULL;
			}
		}
	}
	if ((CUR_MEM_CHUNK_USED_SIZE + size) >= MEM_CHUNK_MAX_SIZE)
		CUR_MEM_CHUNK_USED_SIZE = 0;

	ptr = MEMORY_CHUNKS_ARRAY[CUR_MEM_CHUNK_IDX] + CUR_MEM_CHUNK_USED_SIZE;
	//make sure 8-byte alignment
	CUR_MEM_CHUNK_USED_SIZE = (CUR_MEM_CHUNK_USED_SIZE + size + 7) & (~0x7);

	pthread_mutex_unlock(&allocate_mutex);
	return ptr;
}

void free_memory_chunks(void)
{
	pthread_mutex_lock(&allocate_mutex);
	int chunk_array_id = CUR_WRITTING_SEG_IDX;
	do
	{
		MEMORY_FREE_CHUNKS_ARRAY[CUR_MEM_FREE_CHUNK_USED_SIZE++] = MEMORY_CHUNKS_ARRAY[chunk_array_id];
		MEMORY_CHUNKS_ARRAY[chunk_array_id] = NULL;
	} while (MEMORY_CHUNKS_ARRAY[++chunk_array_id]);
	pthread_mutex_unlock(&allocate_mutex);
}

#ifdef PRE_RECORDING

static void vrec_prerec_buff(TVRecInfo *ptVRecInfo, DataBufInfo* buf_info, unsigned int IsVideo)
{
	static unsigned int buff_offset = 0;
	static pthread_mutex_t prerec_add_sample_mutex = PTHREAD_MUTEX_INITIALIZER;
	DataBuf* data_buf;

	pthread_mutex_lock(&prerec_add_sample_mutex);
	data_buf = (ptVRecInfo->ReceivedArray + buff_offset);
	if (IsVideo) 	{

		if ( (*((unsigned int*)buf_info->pbyHdr) == FOURCC_JPEG) ||
			((*((unsigned int*)buf_info->pbyHdr) == FOURCC_H264) && ((buf_info->pbyPayload[4] & 0x1f) == 7 || (buf_info->pbyPayload[4] & 0x1f) == 0x0a)) ||
			((*((unsigned int*)buf_info->pbyHdr) == FOURCC_H265) && (buf_info->pbyPayload[4] == 0x2a || buf_info->pbyPayload[4] == 0x40)) ) 	{

			data_buf->bIsIDR = 1;

		} else {
			data_buf->bIsIDR = 0;
		}
		data_buf->dwTrackID = 0;
	} else {

		data_buf->dwTrackID = 1;
		data_buf->bIsIDR = 0;
	}

	if(g_bPreRec) {
		//write Pre rec buffer to container !!!
		DataBuf *tmp;

		pthread_mutex_lock(&ptVRecInfo->VrecMutex);
		bInWrittingStage = 1;

		tmp = ptVRecInfo->ReceivedArray;
		ptVRecInfo->ReceivedArray = ptVRecInfo->WrittingArray;
		ptVRecInfo->WrittingArray= tmp;

		ptVRecInfo->WrittingUsedSize = ptVRecInfo->ReceivedUsedSize;
		ptVRecInfo->ReceivedUsedSize = 0;
		ptVRecInfo->wPreRecCall = 1;		//to avoid free memory on preRec

		pthread_cond_signal(&ptVRecInfo->VrecCond);
		pthread_mutex_unlock(&ptVRecInfo->VrecMutex);
		buff_offset = 0;
		g_prerec_saved = 1;
		pthread_mutex_unlock(&prerec_add_sample_mutex);
		return;
	}

	memcpy(data_buf, buf_info->pbyHdr, 16);

	data_buf->avi_data_chunk_size = data_buf->iPayloadLen + 8;
	data_buf->avi_data_chunk = (unsigned char*) allocate_prerec_memory(data_buf->avi_data_chunk_size,data_buf->bIsIDR,&(data_buf->dwMemChunkID));
	if(NULL == data_buf->avi_data_chunk) {
		pthread_mutex_unlock(&prerec_add_sample_mutex);
		return;
	}

//------------
	if(data_buf->bIsIDR){
		if(data_buf->dwMemChunkID+1 >= PREREC_BUFF_NO){
			ptVRecInfo->ReceivedUsedSize -= vprerec_validate_idx( ptVRecInfo->wPacketIDR[0], ptVRecInfo->wPacketIDR[data_buf->dwMemChunkID], (ptVRecInfo->dwFps * PREREC_BUFF_NO +50));
		}
		else{
			ptVRecInfo->ReceivedUsedSize -= vprerec_validate_idx(ptVRecInfo->wPacketIDR[data_buf->dwMemChunkID+1], ptVRecInfo->wPacketIDR[data_buf->dwMemChunkID], (ptVRecInfo->dwFps * PREREC_BUFF_NO +50));
		}

		ptVRecInfo->wPacketIDR[data_buf->dwMemChunkID]= (short) buff_offset;
		ptVRecInfo->wPreRecCurrentChunk = data_buf->dwMemChunkID;
	}
//------------

#ifdef USE_DMA_COPY
	VMF_DMA_ADDR_T addr;
	memset(&addr, 0, sizeof(VMF_DMA_ADDR_T));

	addr.pbySrcYPhysAddr = (unsigned char *) MemBroker_GetPhysAddr(buf_info->pbyPayload);
	addr.pbyDstYPhysAddr = (unsigned char *) MemBroker_GetPhysAddr(data_buf->avi_data_chunk + 8);
	addr.dwTransSize = data_buf->iPayloadLen;

	// RM23424:
	// We should NOT use MemBroker_CacheCopyBack() for input buffer since the input buffer is from ssm or srb produced by HW.
	// MemBroker_CacheCopyBack(buf_info->pbyPayload, addr.dwTransSize);
	if (!IsVideo)//! Audio payload is modified by source app, should sync into memory.
		MemBroker_CacheCopyBack(buf_info->pbyPayload, addr.dwTransSize);

	// When using DMA, we should use MemBroker_CacheFlush() for output buffer if we need access it with CPU.
	// We put MemBroker_CacheFlush() in case the cache data is synchronized into memory by kernel unpredictably after reading. 
	MemBroker_CacheFlush(data_buf->avi_data_chunk + 8, addr.dwTransSize);

	if(!g_dma_desc) {
        VMF_DMA_1D_INIT_T opt;

        memset(&opt, 0, sizeof(VMF_DMA_1D_INIT_T));		
		opt.dwFormatFlag = 0;
		g_dma_desc = VMF_DMA_Descriptor_Create(DMA_1D, &opt);
		VMF_DMA_Setup(g_dma_handle, &g_dma_desc, 1);
	}
	VMF_DMA_Descriptor_Update_Addr(g_dma_desc, &addr);
	VMF_DMA_Process(g_dma_handle);
#else
	memcpy(data_buf->avi_data_chunk + 8, buf_info->pbyPayload, data_buf->iPayloadLen);
#endif
	unsigned int* value = (unsigned int*) data_buf->avi_data_chunk;
	if (IsVideo)
	{
		value[0] = MAKEFOURCC('0', 48, 'd', 'c');
		data_buf->avi_dwFlags = (!data_buf->bIsIDR)? AVIC_NONE:AVIC_KEYFRAME;
	}
	else
	{
		value[0] = MAKEFOURCC('0', 49, 'w', 'b');
		data_buf->avi_dwFlags = AVIC_KEYFRAME;
	}

	value[1] = data_buf->iPayloadLen;
	ptVRecInfo->ReceivedUsedSize++;

	if(++buff_offset >=(ptVRecInfo->dwFps * PREREC_BUFF_NO +50) )
	{
		buff_offset = 0;
		ptVRecInfo->wOverwrite = 1;
	}
	pthread_mutex_unlock(&prerec_add_sample_mutex);

}
#endif

static void vrec_reset_sample(TVRecInfo *ptVRecInfo)
{
	//it means venc_writer() is busy, and we need to drop data.
	printf("!!! reset samples!!!\n");
	ptVRecInfo->ReceivedUsedSize = 0;
	ptVRecInfo->FrameCount = 0;
	dwTotal_data_size = 0;
	Frame_time_start = 0;
	//reset current chunk-segment
	CUR_MEM_CHUNK_IDX = (CUR_MEM_CHUNK_IDX < MEM_CHUNK_SEG2_IDX)? MEM_CHUNK_SEG1_IDX:MEM_CHUNK_SEG2_IDX;
	CUR_MEM_CHUNK_USED_SIZE = 0;
}

static void vrec_add_sample(TVRecInfo *ptVRecInfo, DataBufInfo* buf_info, unsigned int IsVideo)
{
	//static DWORD LastIFrameSec = 0;
	static pthread_mutex_t add_sample_mutex = PTHREAD_MUTEX_INITIALIZER;
	//TSrcUBufInfo* ptDstUBufInfo;
	DataBuf* data_buf;
	unsigned long long Frame_time_next = 0;
	//trigger writer to record data every three I-Frame Intervals.
	//Note: the arrary size should have enough space;
	pthread_mutex_lock(&add_sample_mutex);
	data_buf = (ptVRecInfo->ReceivedArray + ptVRecInfo->ReceivedUsedSize);
	if (IsVideo)
	{
		if ( (*((unsigned int*)buf_info->pbyHdr) == FOURCC_JPEG) ||
			((*((unsigned int*)buf_info->pbyHdr) == FOURCC_H264) && ((buf_info->pbyPayload[4] & 0x1f) == 7 || (buf_info->pbyPayload[4] & 0x1f) == 0x0a)) ||
			((*((unsigned int*)buf_info->pbyHdr) == FOURCC_H265) && (buf_info->pbyPayload[4] == 0x2a || buf_info->pbyPayload[4] == 0x40)) ) {
			//To avoid non-continuous data
			/*if (LastIFrameSec && (((TUBuffer *)ptSrcUBufInfo->pbyUBuffHdr)->dwSec - LastIFrameSec) > 1)
			{
			IFrameCount = 0;
			ptVRecInfo->ReceivedUsedSize = 0;
			}
			LastIFrameSec = ((TUBuffer *)ptSrcUBufInfo->pbyUBuffHdr)->dwSec;*/

			//if video codec is JPEG, each frame is a key frame.
			//Thus we need to check total frame numbers (ReceivedUsedSize) there.
			VMF_VENC_STREAM_DATA_HDR* data_hdr = (VMF_VENC_STREAM_DATA_HDR*) buf_info->pbyHdr;
			unsigned int dwNextSize = dwTotal_data_size + data_hdr->dwDataBytes + 8;
			Frame_time_next = (data_hdr->dwFrameSec*1000ULL) + (data_hdr->dwFrameUSec/1000ULL);
			if (Frame_time_start == 0) Frame_time_start = Frame_time_next;
			//printf("write size %d vs %d (%d)\n",dwNextSize , MEM_CHUNK_MAX_SIZE,bInWrittingStage);
			//printf("write frame time %lld %lld %d\n",Frame_time_next, Frame_time_start , ptVRecInfo->dwRecLen*1000);
			//printf("write frame cnt %d %d \n",ptVRecInfo->FrameCount, (int)(ptVRecInfo->dwFps * ptVRecInfo->dwRecLen));
			if (((dwNextSize >= MEM_CHUNK_MAX_SIZE)
				|| (ptVRecInfo->ReceivedUsedSize >= (MAX_ARRAY_SIZE - 100))
				// RM9039, use timestamp is more accurated to determin when to write frames.
				|| ((Frame_time_next - Frame_time_start) >= (ptVRecInfo->dwRecLen*1000ULL ))
				//|| (ptVRecInfo->FrameCount > (int)(ptVRecInfo->dwFps * ptVRecInfo->dwRecLen))
				)&& !bInWrittingStage) {
				DataBuf* tmp;
				pthread_mutex_lock(&ptVRecInfo->VrecMutex);
				bInWrittingStage = 1;

				if(ptVRecInfo->FrameCount >= (int)(ptVRecInfo->dwFps * ptVRecInfo->dwRecLen))
					ptVRecInfo->FrameCount = 0;

				if ((Frame_time_next - Frame_time_start)> (ptVRecInfo->dwRecLen *1000ULL))
					Frame_time_start = Frame_time_next;

				tmp = ptVRecInfo->ReceivedArray;
				ptVRecInfo->ReceivedArray = ptVRecInfo->WrittingArray;
				ptVRecInfo->WrittingArray = tmp;
				ptVRecInfo->WrittingUsedSize = ptVRecInfo->ReceivedUsedSize;
				ptVRecInfo->ReceivedUsedSize = 0;
				dwTotal_data_size = 0;
				pthread_mutex_lock(&allocate_mutex);
				//switch chunk-segment.
				CUR_WRITTING_SEG_IDX = CUR_MEM_CHUNK_IDX;
				CUR_MEM_CHUNK_IDX = (CUR_MEM_CHUNK_IDX < MEM_CHUNK_SEG2_IDX)? MEM_CHUNK_SEG2_IDX:MEM_CHUNK_SEG1_IDX;
				CUR_MEM_CHUNK_USED_SIZE = 0;
				pthread_mutex_unlock(&allocate_mutex);
#ifdef PRE_RECORDING
				ptVRecInfo->wPreRecCall = 0;
				ptVRecInfo->wOverwrite = 0;
#endif
				data_buf = ptVRecInfo->ReceivedArray;
				pthread_cond_signal(&ptVRecInfo->VrecCond);
				pthread_mutex_unlock(&ptVRecInfo->VrecMutex);
			}
			data_buf->bIsIDR = 1;
		} else
			data_buf->bIsIDR = 0;
		data_buf->dwTrackID = 0;
	} else {
		data_buf->dwTrackID = 1;
		data_buf->bIsIDR = 0;
	}

	memcpy(data_buf, buf_info->pbyHdr, 16);

	// !!! Important !!!
	// It neeeds to reserve 8 bytes for data chunk header of AVI
	data_buf->avi_data_chunk_size = data_buf->iPayloadLen + 8;
	data_buf->avi_data_chunk = (unsigned char*) allocate_memory(data_buf->avi_data_chunk_size);
	if(NULL == data_buf->avi_data_chunk) {
		pthread_mutex_unlock(&add_sample_mutex);
		return;
	}
	dwTotal_data_size += data_buf->iPayloadLen;
#ifdef USE_DMA_COPY		

	VMF_DMA_ADDR_T addr;
	memset(&addr, 0, sizeof(VMF_DMA_ADDR_T));
	addr.pbySrcYPhysAddr = (unsigned char *) MemBroker_GetPhysAddr(buf_info->pbyPayload);
	addr.pbyDstYPhysAddr = (unsigned char *) MemBroker_GetPhysAddr(data_buf->avi_data_chunk + 8);
	addr.dwTransSize = data_buf->iPayloadLen;

	// RM23424:
	// We should NOT use MemBroker_CacheCopyBack() for input buffer since the input buffer is from ssm or srb produced by HW.
	if (!IsVideo) //! Audio payload is modified by source app, should sync into memory.
		MemBroker_CacheCopyBack(buf_info->pbyPayload, addr.dwTransSize);

	// When using DMA, we should use MemBroker_CacheFlush() for output buffer if we need access it with CPU.
	// We put MemBroker_CacheFlush() in case the cache data is synchronized into memory by kernel unpredictably after reading. 
	MemBroker_CacheFlush(data_buf->avi_data_chunk + 8, addr.dwTransSize);

	if(!g_dma_desc) {
        VMF_DMA_1D_INIT_T opt;

        memset(&opt, 0, sizeof(VMF_DMA_1D_INIT_T));
		opt.dwFormatFlag = 0;
		g_dma_desc = VMF_DMA_Descriptor_Create(DMA_1D, &opt);
		VMF_DMA_Setup(g_dma_handle, &g_dma_desc, 1);				
	}
	VMF_DMA_Descriptor_Update_Addr(g_dma_desc, &addr);
	VMF_DMA_Process(g_dma_handle);		
#else
	memcpy(data_buf->avi_data_chunk + 8, buf_info->pbyPayload, data_buf->iPayloadLen);
#endif
	//Set chunk header: fourcc , data_chunk_size
	//Note: the secnod-byte's value of fourcc shoule be 48 + 'track id'
	unsigned int* value = (unsigned int*) data_buf->avi_data_chunk;

	if (IsVideo)
	{
		value[0] = MAKEFOURCC('0', 48, 'd', 'c');
		data_buf->avi_dwFlags = (!data_buf->bIsIDR)? AVIC_NONE:AVIC_KEYFRAME;
		++ptVRecInfo->FrameCount;
		//printf("[%s] add video %d I frame %d\n",__func__,ptVRecInfo->ReceivedUsedSize,data_buf->bIsIDR);
	}
	else
	{
		value[0] = MAKEFOURCC('0', 49, 'w', 'b');
		data_buf->avi_dwFlags = AVIC_KEYFRAME;
		//printf("[%s] add audio %d I frame %d\n",__func__,ptVRecInfo->ReceivedUsedSize,data_buf->bIsIDR);
	}

	value[1] = data_buf->iPayloadLen;

	if (++ptVRecInfo->ReceivedUsedSize >= MAX_ARRAY_SIZE)
	{
		//it means venc_writer() is busy, and we need to drop data.
		printf("!!! I/O is busy, drop data !!!\n");
		ptVRecInfo->ReceivedUsedSize = 0;
		ptVRecInfo->FrameCount = 0;
		dwTotal_data_size = 0;

		//reset current chunk-segment
		CUR_MEM_CHUNK_IDX = (CUR_MEM_CHUNK_IDX < MEM_CHUNK_SEG2_IDX)? MEM_CHUNK_SEG1_IDX:MEM_CHUNK_SEG2_IDX;
		CUR_MEM_CHUNK_USED_SIZE = 0;
	}

	pthread_mutex_unlock(&add_sample_mutex);
}

void* vrec_checker(void* hVRec)
{
	TVRecInfo *ptVRecInfo =(TVRecInfo *)hVRec;
	int check_count = 0;
	pthread_mutex_lock(&ptVRecInfo->CheckerMutex);
	for(;;)
	{
		ptVRecInfo->bPause[3] = 1;
		pthread_cond_wait(&ptVRecInfo->CheckerCond, &ptVRecInfo->CheckerMutex);
		ptVRecInfo->bPause[3] = 0;
		if (!bWriterRunning)
			break;

		vrec_check_oldest_recordfile(ptVRecInfo->szRecordPath, ptVRecInfo->dwSizeLimit);
		if (ptVRecInfo->szPersistencePath && (++check_count > 20) && ptVRecInfo->PersistenceReserve)
		{
			char buf[256];
			sprintf(buf, "find %s -type f -mtime +%u | xargs rm -f", ptVRecInfo->szPersistencePath, ptVRecInfo->PersistenceReserve);
			system(buf);
			check_count = 0;
		}
	}
	pthread_mutex_unlock(&ptVRecInfo->CheckerMutex);

	return NULL;
}

void* vrec_video_receiver(void* hVRec)
{
	TVRecInfo *ptVRecInfo =(TVRecInfo *)hVRec;
	DataBufInfo buf_info;
	int rnt;

	ShrdBufferSrc_EventHandler(ptVRecInfo->tVideoBitstreamSrc.hBistreamSrc,letNeedConf);
	ShrdBufferSrc_EventHandler(ptVRecInfo->tVideoBitstreamSrc.hBistreamSrc,letNeedIntra);
	ShrdBufferSrc_EventHandler(ptVRecInfo->tVideoBitstreamSrc.hBistreamSrc,letBitstrmStart);

	for (;;) {
		if (g_iCommand == rscRecoderShutDown)
			break;
		else if(g_iCommand == rscRecoderSuspend) {
			pthread_mutex_lock(&ptVRecInfo->VideoMutex);
			ShrdBufferSrc_ReleaseBuffer(ptVRecInfo->tVideoBitstreamSrc.hBistreamSrc);
			ptVRecInfo->bPause[0] = 1;
			ShrdBufferSrc_ClearWriteBuffer(ptVRecInfo->tVideoBitstreamSrc.hBistreamSrc);
			pthread_cond_wait(&ptVRecInfo->VideoCond, &ptVRecInfo->VideoMutex);
			ptVRecInfo->bPause[0] = 0;
			pthread_mutex_unlock(&ptVRecInfo->VideoMutex);
		}

		rnt = ShrdBufferSrc_GetBuffer(ptVRecInfo->tVideoBitstreamSrc.hBistreamSrc, &buf_info);
		if (rnt == 1) { //video data 
			if (VideoConfData != NULL) {
#ifdef PRE_RECORDING
				if( !g_prerec_saved && !bForceSave ) {
					vrec_prerec_buff(ptVRecInfo, &buf_info, 1);
					// DONOT use strange "else" inside the "#ifdef", here we can use "continue".
					continue;
				}
#endif
				vrec_add_sample(ptVRecInfo, &buf_info, 1);
			}
			else {
				ShrdBufferSrc_EventHandler(ptVRecInfo->tVideoBitstreamSrc.hBistreamSrc,letNeedConf);
				ShrdBufferSrc_EventHandler(ptVRecInfo->tVideoBitstreamSrc.hBistreamSrc,letNeedIntra);
			}
		} else if (rnt == 2) { //conf data
			unsigned int* values = (unsigned int*) buf_info.pbyHdr;
			
			if(VideoConfData)
				free(VideoConfData);
			VideoConfData = (unsigned char*)malloc(values[1]);
			memcpy(VideoConfData, buf_info.pbyPayload, values[1]);;
		}
	}

	ShrdBufferSrc_EventHandler(ptVRecInfo->tVideoBitstreamSrc.hBistreamSrc,letBitstrmStop);
	ShrdBufferSrc_ReleaseBuffer(ptVRecInfo->tVideoBitstreamSrc.hBistreamSrc);

	return NULL;
}

void* vrec_audio_receiver(void* hVRec)
{
	TVRecInfo *ptVRecInfo =(TVRecInfo *)hVRec;
	DataBufInfo buf_info;
	int rnt;

	
	ShrdBufferSrc_EventHandler(ptVRecInfo->tAudioBitstreamSrc.hBistreamSrc,letNeedConf);
	ShrdBufferSrc_EventHandler(ptVRecInfo->tAudioBitstreamSrc.hBistreamSrc,letBitstrmStart);

	for (;;)
	{
		if (g_iCommand == rscRecoderShutDown)
			break;
		else if(g_iCommand == rscRecoderSuspend) {
			pthread_mutex_lock(&ptVRecInfo->AudioMutex);
			ShrdBufferSrc_ReleaseBuffer(ptVRecInfo->tAudioBitstreamSrc.hBistreamSrc);
			ptVRecInfo->bPause[1] = 1;
			pthread_cond_wait(&ptVRecInfo->AudioCond, &ptVRecInfo->AudioMutex);
			ShrdBufferSrc_ClearWriteBuffer(ptVRecInfo->tAudioBitstreamSrc.hBistreamSrc);
			ptVRecInfo->bPause[1] = 0;
			pthread_mutex_unlock(&ptVRecInfo->AudioMutex);
		}

		pthread_mutex_lock(&ptVRecInfo->AudioMutex);
		rnt = ShrdBufferSrc_GetBuffer(ptVRecInfo->tAudioBitstreamSrc.hBistreamSrc, &buf_info);
		pthread_mutex_unlock(&ptVRecInfo->AudioMutex);
		if (rnt == 1) //audio data
		{
			if (AudioConfData != NULL) {
#ifdef PRE_RECORDING
				if( !g_prerec_saved && !bForceSave ) {
					vrec_prerec_buff(ptVRecInfo, &buf_info, 0);// doing PreRec buffering
					// DONOT use strange "else" inside the "#ifdef", here we can use "continue".
					continue;
				}
#endif
				vrec_add_sample(ptVRecInfo, &buf_info, 0);
			} 
			else {
				ShrdBufferSrc_EventHandler(ptVRecInfo->tAudioBitstreamSrc.hBistreamSrc,letNeedConf);
			}
		}
		else if (rnt == 2) //conf data
		{
			unsigned int* values = (unsigned int*) buf_info.pbyHdr;

			if (AudioConfData)
				free(AudioConfData);

			AudioConfData = (unsigned char*)malloc(values[1]);
			memcpy(AudioConfData, buf_info.pbyPayload, values[1]);
		}
	}

	ShrdBufferSrc_EventHandler(ptVRecInfo->tAudioBitstreamSrc.hBistreamSrc,letBitstrmStop);
	ShrdBufferSrc_ReleaseBuffer(ptVRecInfo->tAudioBitstreamSrc.hBistreamSrc);
	
	return NULL;
}

void* vrec_writer(void* hVRec)
{
	int idx;
	TVRecInfo *ptVRecInfo =(TVRecInfo *)hVRec;

	char *szRecordPath = NULL;
	unsigned int bEnableCyclicStorage = 0;

	unsigned int dwRecLen = 0;
	unsigned int dwRecSize=0;
	unsigned int dwRecFrameCnt = 0;
	unsigned int dwReversedSize = ptVRecInfo->dwSizeLimit;

	DataBuf* data_buf = NULL;

	unsigned int bOpenFile = 0;

	unsigned int curtime_for_record = 0;
	unsigned int nexttime_for_record = 0;

	unsigned int clip_start_sec = 0;
	unsigned int clip_end_sec = 0;
    long long sqwTimestamp = 0;

#ifdef PRE_RECORDING
	int buff_length = ptVRecInfo->dwFps *PREREC_BUFF_NO+50;
#endif

	//Note: don't use unsinged int because of caculation.
	int clip_start_usec = 0;
	int clip_end_usec = 0;

	char szRecordFilePath[RECORD_FILEPATH_LEN] = { 0 };
	char szLastRecordFilePath[RECORD_FILEPATH_LEN] = { 0 };

	if(ptVRecInfo->dwContainerType == TYPE_MP4v1|| ptVRecInfo->dwContainerType == TYPE_MP4v2)
	{
		ptVRecInfo->ContainerHandle = (void *)MP4C_Init();
		if (!ptVRecInfo->ContainerHandle)
		{
			printf("[vrec]MP4C_Init() failed!\n");
			return NULL;
		}
	}
	else
	{
		ptVRecInfo->ContainerHandle = (void*)AVIC_Init();
		if (!ptVRecInfo->ContainerHandle)
		{
			printf("[vrec]AVIC_Initial() failed!\n");
			return NULL;
		}
	}

	bEnableCyclicStorage = ptVRecInfo->bEnableCyclicStorage;
	szRecordPath = strdup(ptVRecInfo->szRecordPath);
	dwRecLen = ptVRecInfo->dwRecLen;

	pthread_mutex_lock(&ptVRecInfo->VrecMutex);
	for (;;)
	{
		/////////////////////////////////////////////////////////////
		bInWrittingStage = 0;
		if (!bWriterRunning)
			break;

		ptVRecInfo->bPause[2] = 1;
		pthread_cond_wait(&ptVRecInfo->VrecCond, &ptVRecInfo->VrecMutex);
		ptVRecInfo->bPause[2] = 0;
		if (!bWriterRunning)
			break;

		if (vrec_storage_is_full(szRecordPath, dwReversedSize))
		{
			if (bEnableCyclicStorage) {
                // pthread_mutex_lock() is already locked outside the for loop. 
				pthread_cond_signal(&ptVRecInfo->CheckerCond);
			}
			else
			{
				if (bOpenFile)
				{
					int duration_ms = ((clip_end_sec - clip_start_sec) * 1000) + ((clip_end_usec - clip_start_usec) / 1000);
					vrec_close_file(ptVRecInfo, duration_ms);
					bOpenFile = 0;
				}
				continue;
			}
		}

		if(ptVRecInfo->dwContainerType == TYPE_MP4v1|| ptVRecInfo->dwContainerType == TYPE_MP4v2)
		{
			MP4C_FlushCache(ptVRecInfo->ContainerHandle);
		}
		else
		{
			AVIC_FlushCache(ptVRecInfo->ContainerHandle);
		}
		//printf("******* WrittingUsedSize %d\n",ptVRecInfo->WrittingUsedSize);
#ifdef PRE_RECORDING
		int rst_idx=0;
		short startBuffer = 0;

		if(ptVRecInfo->wPreRecCall && ptVRecInfo->wOverwrite){
			if(ptVRecInfo->wPreRecCurrentChunk + 1 >= PREREC_BUFF_NO)
				startBuffer = ptVRecInfo->wPacketIDR[0];
			else
				startBuffer = ptVRecInfo->wPacketIDR[ptVRecInfo->wPreRecCurrentChunk + 1];
		}
#endif  /* #ifdef PRE_RECORDING */

		for (idx = 0; idx < ptVRecInfo->WrittingUsedSize; ++idx)
		{
#ifdef PRE_RECORDING
			if(startBuffer > 0){
				if((startBuffer + idx) >= buff_length){
					data_buf = (ptVRecInfo->WrittingArray + rst_idx);
					/*printf(" num=%d ,sec=%u usec=%u Id=%d %s \n",rst_idx,
						data_buf->dwSec,
						data_buf->dwUSec,
						data_buf->dwMemChunkID,
						data_buf->dwTrackID? "audio":"video");*/
					rst_idx++;
				}
				else{			//PreRec before reaching the last buffer
					data_buf = (ptVRecInfo->WrittingArray + (startBuffer + idx));
					/*printf(" num=%d ,sec=%u usec=%u Id=%d %s\n",startBuffer + idx,
						data_buf->dwSec,
						data_buf->dwUSec,
						data_buf->dwMemChunkID,
						data_buf->dwTrackID? "audio":"video");*/
				}
			}
			else
#endif   /* #ifdef PRE_RECORDING */
			{
				data_buf = (ptVRecInfo->WrittingArray + idx);		//Original way
			}
			if (!bOpenFile)
			{
				if (!data_buf->bIsIDR ||
						(!ptVRecInfo->tVideoBitstreamSrc.bEnable && !ptVRecInfo->tAudioBitstreamSrc.bEnable)) {
						//printf("%d (%d 0=v 1 = a)no i frame %d %d %d\n",idx,data_buf->dwTrackID,data_buf->bIsIDR,ptVRecInfo->tVideoBitstreamSrc.bEnable ,ptVRecInfo->tAudioBitstreamSrc.bEnable);
						continue;
				}
				clip_start_sec = data_buf->dwSec;
				clip_start_usec = data_buf->dwUSec;
				curtime_for_record = (clip_start_sec * 1000) + (clip_start_usec / 1000);

				if (!vrec_create_recordfile(ptVRecInfo->ContainerHandle,
							curtime_for_record,
							szRecordPath,
							ptVRecInfo->szUID,
							szRecordFilePath,
							VideoConfData,
							AudioConfData,
							ptVRecInfo->dwContainerType,
							ptVRecInfo,
							ptVRecInfo->dwFps,
							ptVRecInfo->dwRecLen
							))
				{
					ptVRecInfo->tVideoBitstreamSrc.bEnable = 0;
					ptVRecInfo->tAudioBitstreamSrc.bEnable = 0;
					syslog(LOG_INFO,"[vrec]create file error: %s. So disable recording...\n", szRecordFilePath);
					bWriterRunning = 0;
					bTerminate = 1;
					g_iCommand = rscRecoderShutDown;
					break;
				}

				bOpenFile = 1;
			}

			if(ptVRecInfo->dwContainerType == TYPE_MP4v1 || ptVRecInfo->dwContainerType == TYPE_MP4v2)
			{
                if (g_dwSaveTimestamp) {
                    sqwTimestamp = ((long long)data_buf->dwSec * 1000000000L) + ((long long)data_buf->dwUSec * 1000L);
                    fprintf(g_pFile,"%lld\n", sqwTimestamp);
                }

				if(MP4C_AddSample(ptVRecInfo->ContainerHandle, (unsigned int)ptVRecInfo->dwContainerType, data_buf->dwTrackID, data_buf->avi_data_chunk+8, data_buf->avi_data_chunk_size-8, data_buf->dwSec, data_buf->dwUSec, data_buf->avi_dwFlags&AVIC_KEYFRAME, ptVRecInfo->dwFrameRateMode))
				{
					vrec_close_file(ptVRecInfo, 0);
					strcpy(szLastRecordFilePath, szRecordFilePath);
					szRecordFilePath[0] = 0;
					bOpenFile = 0;
					ptVRecInfo->tVideoBitstreamSrc.bEnable = 0;
					ptVRecInfo->tAudioBitstreamSrc.bEnable = 0;
					printf("[vrec]write file error: %s. So Disable recording...\n", szRecordFilePath);
					syslog(LOG_INFO,"[vrec]write file error: %s. So Disable reocrding...\n", szRecordFilePath);
					bWriterRunning = 0;
					bTerminate = 1;
					g_iCommand = rscRecoderShutDown;
					break;
				}
				if (ptVRecInfo->dwMaxFileSize != 0)
					dwRecSize += data_buf->avi_data_chunk_size - 8;
			}
			else
			{
				//!!Important!! 
				//AVI container needs to add "padding data" if the data size is not aligned to 2 bytes.
				//Currently, the "buffer managment" make sure that allocating buffer to 8-byte alignment.
				//Then it is okay there.
				avic_sample_info_t sample;

				sample.data = data_buf->avi_data_chunk;
				sample.dwFlags = data_buf->avi_dwFlags;
				if (AVIC_AddSample(ptVRecInfo->ContainerHandle, data_buf->dwTrackID, &sample))
				{
					int duration_ms = ((data_buf->dwSec - clip_start_sec) * 1000) + ((data_buf->dwUSec - clip_start_usec) / 1000);
					vrec_close_file(ptVRecInfo, duration_ms);
					strcpy(szLastRecordFilePath, szRecordFilePath);
					szRecordFilePath[0] = 0;
					bOpenFile = 0;
					ptVRecInfo->tVideoBitstreamSrc.bEnable = 0;
					ptVRecInfo->tAudioBitstreamSrc.bEnable = 0;
					printf("[vrec]write file error: %s. So Disable reocrding...\n", szRecordFilePath);
					syslog(LOG_INFO,"[vrec]write file error: %s. So Disable reocrding...\n", szRecordFilePath);
					bWriterRunning = 0;
					bTerminate = 1;
					g_iCommand = rscRecoderShutDown;
					break;
				}
				if (ptVRecInfo->dwMaxFileSize != 0)
					dwRecSize += data_buf->avi_data_chunk_size;
			}
			if (data_buf->dwTrackID == 0)
				dwRecFrameCnt++;
			if (dwRecSize > ptVRecInfo->dwMaxFileSize)
				break;
		}
#ifdef PRE_RECORDING
		if(!ptVRecInfo->wPreRecCall )
#endif   /* #ifdef PRE_RECORDING */
		{
			free_memory_chunks();	//free memory chunk!!
		}

		clip_end_sec = data_buf->dwSec;
		clip_end_usec = data_buf->dwUSec;
		nexttime_for_record = (clip_end_sec * 1000) + (clip_end_usec / 1000);
//		printf("[writer] vrec_end sec=%u usec=%d \n",clip_end_sec,clip_end_usec);
		//printf("[write] file open %d, %s\n",bOpenFile,szRecordFilePath);
		//////////////////////////////////////////////////////////////////////////////
		//printf("[writer] time %d %d\n",nexttime_for_record - curtime_for_record , dwRecLen);
		//printf("[writer] size %u %u \n",dwRecSize , ptVRecInfo->dwMaxFileSize);
		if (bOpenFile
			&& ((dwRecFrameCnt < (ptVRecInfo->dwFps*dwRecLen))
			&& ((nexttime_for_record - curtime_for_record) < (dwRecLen*1000)))
			&& (dwRecSize <= ptVRecInfo->dwMaxFileSize)
			&& !bForceSave) {
			if(ptVRecInfo->dwContainerType == TYPE_MP4v1|| ptVRecInfo->dwContainerType == TYPE_MP4v2)
			{
				MP4C_CommitData(ptVRecInfo->ContainerHandle, (unsigned int)ptVRecInfo->dwContainerType);
			}
			else
			{
				AVIC_CommitData(ptVRecInfo->ContainerHandle);
			}
//			printf("[writer] Commited %d %d\n",nexttime_for_record - curtime_for_record , dwRecLen);
#ifdef AVIv2
			if(ptVRecInfo->dwContainerType == TYPE_AVI)
			{
				int duration_ms = ((clip_end_sec - clip_start_sec) * 1000) + ((clip_end_usec - clip_start_usec) / 1000);
				int ret = 0;
				ret = AVIC_UpdateFile(ptVRecInfo->ContainerHandle, duration_ms);
				if (ret == 1) { //AVI INDEX FULL, save file.
					goto SAVE_FILE;
				} else if (ret == -1) {
					printf("[vrec]update file error: %s. So Disable reocrding...\n", szRecordFilePath);
					syslog(LOG_INFO,"[vrec]update file error: %s. So Disable reocrding...\n", szRecordFilePath);
					bWriterRunning = 0;
					bTerminate = 1;
					g_iCommand = rscRecoderShutDown;
					break;
				}

				//printf("[writer] updated\n");
			}
#endif
			continue;
		}
#ifdef AVIv2
SAVE_FILE:
#endif
		curtime_for_record = nexttime_for_record;
		if (bOpenFile) {
			int duration_ms = ((clip_end_sec - clip_start_sec) * 1000) + ((clip_end_usec - clip_start_usec) / 1000);
			if (vrec_close_file(ptVRecInfo, duration_ms) !=0 ) {
				printf("[vrec]close file error: %s. So Disable reocrding...\n", szRecordFilePath);
				syslog(LOG_INFO,"[vrec]close file error: %s. So Disable reocrding...\n", szRecordFilePath);
				bWriterRunning = 0;
				bTerminate = 1;
				g_iCommand = rscRecoderShutDown;
				break;
			}

		}
		bOpenFile = 0;
		dwRecSize = 0;
		dwRecFrameCnt = 0;
		if (bForceSave)
		{
			//move files;
			char buf[256] = { 0 };
			if (szLastRecordFilePath[0])
			{
				snprintf(buf, 255, "mv -f %.100s %.100s/videoclips", szLastRecordFilePath, ptVRecInfo->szPersistencePath);
				system(buf);
				szLastRecordFilePath[0] = 0;
			}

			if (szRecordFilePath[0])
			{
				snprintf(buf, 255, "mv -f %.100s %.100s/videoclips", szRecordFilePath, ptVRecInfo->szPersistencePath);
				system(buf);
				szRecordFilePath[0] = 0;
			}
			ptVRecInfo->ReceivedUsedSize = 0;
#ifdef PRE_RECORDING
			reset_prerec_mem();
			ptVRecInfo->wOverwrite = 0;
			ptVRecInfo->wPreRecCurrentChunk= 0;
			memset(ptVRecInfo->wPacketIDR,0,sizeof(ptVRecInfo->wPacketIDR));
#endif
			bForceSave = 0;
		}
		else
		{
			strcpy(szLastRecordFilePath, szRecordFilePath);
			szRecordFilePath[0] = 0;
		}
	}
	pthread_mutex_unlock(&ptVRecInfo->VrecMutex);

	///exit ////
	if (bOpenFile)
	{
		int duration_ms = ((clip_end_sec - clip_start_sec) * 1000) + ((clip_end_usec - clip_start_usec) / 1000);
		vrec_close_file(ptVRecInfo, duration_ms);
	}

	if (szRecordPath != NULL)
		free(szRecordPath);

	if(ptVRecInfo->dwContainerType == TYPE_MP4v1 || ptVRecInfo->dwContainerType == TYPE_MP4v2)
	{
		MP4C_Release(ptVRecInfo->ContainerHandle);
	}
	else
	{
		AVIC_Release(ptVRecInfo->ContainerHandle);
	}
	ptVRecInfo->ContainerHandle = NULL;

	return NULL;
}

void Vrec_Suspend()
{
	TVRecInfo *ptVRecInfo =(TVRecInfo *)vrecinfo_ptr;
	g_iCommand = rscRecoderSuspend;

	if (ptVRecInfo->tVideoBitstreamSrc.hBistreamSrc)
		ShrdBufSrc_WakeUpToTerminate(vrecinfo_ptr->tVideoBitstreamSrc.hBistreamSrc);
	if (ptVRecInfo->tAudioBitstreamSrc.hBistreamSrc)
		ShrdBufSrc_WakeUpToTerminate(vrecinfo_ptr->tAudioBitstreamSrc.hBistreamSrc);

	while(1)
	{
		pthread_mutex_lock(&ptVRecInfo->VideoMutex);
		if(ptVRecInfo->bPause[0]) {
			pthread_mutex_unlock(&ptVRecInfo->VideoMutex);
			break;
		}
		pthread_mutex_unlock(&ptVRecInfo->VideoMutex);
		usleep(10000);
	}
	while(1)
	{
		pthread_mutex_lock(&ptVRecInfo->AudioMutex);
		if(ptVRecInfo->bPause[1]) {
			pthread_mutex_unlock(&ptVRecInfo->AudioMutex);
			break;
		}
		pthread_mutex_unlock(&ptVRecInfo->AudioMutex);
		usleep(10000);
	}
	while(!ptVRecInfo->bPause[2] || !ptVRecInfo->bPause[3])
	{
		usleep(10000);
	}
	vrec_reset_sample(ptVRecInfo);
}

void Vrec_Resume()
{
	TVRecInfo *ptVRecInfo =(TVRecInfo *)vrecinfo_ptr;
	g_iCommand = rscNoCommand;
	pthread_cond_signal(&ptVRecInfo->VideoCond);
	pthread_cond_signal(&ptVRecInfo->AudioCond);
}

void msg_callback(MsgContext* msg_context, void* user_data)
{	
	(void) user_data;
	printf("Host: %s Cmd: %s\n", msg_context->pszHost, msg_context->pszCmd);

	if (!strcasecmp(msg_context->pszHost, "writer"))
	{
		if (!strcasecmp(msg_context->pszCmd, "forceSave"))
			bForceSave = 1;

		if (!strcasecmp(msg_context->pszCmd, "StartPreRec"))
		{
			g_bPreRec = 1;
		}

		if (!strcasecmp(msg_context->pszCmd, "StopPreRec"))
		{
			bForceSave = 1;
			g_bPreRec = 0;
			g_prerec_saved = 0;		//stop PreRec and start buffering

		}
	}
	else if( !strcasecmp(msg_context->pszHost, SR_MODULE_NAME) ){
		if( !strcasecmp(msg_context->pszCmd, SUSPEND_CMD) ) {
			Vrec_Suspend(); //! suspend

			MsgBroker_SuspendAckMsg();
		}else if( !strcasecmp(msg_context->pszCmd, RESUME_CMD) ) {
			Vrec_Resume(); //! resume	

		}
	}

	msg_context->bHasResponse = 0;
}

void* msg_receiver(void* hVRec)
{
	char buf[256];
	TVRecInfo *ptVRecInfo =(TVRecInfo *)hVRec;

	pthread_detach(pthread_self());

	if (ptVRecInfo->szUID)
	{
		sprintf(buf, "mkdir -p /tmp/vrec/%s", ptVRecInfo->szUID);
		system(buf);
		sprintf(buf, "/tmp/vrec/%s/command.fifo", ptVRecInfo->szUID);
	}
	else
	{
		system("mkdir -p /tmp/vrec");
		sprintf(buf, "/tmp/vrec/command.fifo");
	}
	MsgBroker_RegisterMsg(buf);
	MsgBroker_Run(buf, msg_callback, NULL, &bTerminate);
	MsgBroker_UnRegisterMsg();
	return NULL;
}

int main(int argc, char *argv[])
{
	int	iUseDefaultConfigFile = 0;
	int	i;
	struct stat stat_buf;
	char* szConfigFile = NULL;
	TVRecInfo* ptVRecInfo = NULL;
	pthread_t writer_thread;
	pthread_t checker_thread;
	pthread_t audio_thread;
	pthread_t video_thread;

	while ((i=getopt(argc, argv, "Dc:p:t:h")) != -1)
	{
		switch(i)
		{
			case 'D':
				bIsDaemon = 1;
				break;
			case 'p':
				g_szPidFile = strdup(optarg);
				break;
			case 'c':
				szConfigFile = strdup(optarg);
				break;
			case 't':
				g_eType = (MEM_TYPE) atoi(optarg);
				break;
			case 'h':
			default:
				print_usage();
				goto exit_program_2;
		}
	}

	if(szConfigFile == NULL)
	{

		print_usage();
		exit(1);

	}

	if (bIsDaemon)
		syslog(LOG_INFO, "Start vrec process with Pid : %d\n", getpid());

	/* run as Daemon*/
	if (bIsDaemon)
		daemon(1, 1);

	/* If the g_szPidFile is assigned write pid to g_szPidFile */
	if (g_szPidFile != NULL)
	{
		if (genPIDfile(g_szPidFile) != 0)
		{
			fprintf(stderr, "Generate pid file fail !!\n");
			exit(1);
		}
	}
	
	if( stat(szConfigFile, &stat_buf) )
	{
		fprintf(stderr, "Can not find the config file %s !!\n",szConfigFile);
		goto exit_program_2;
	}

	vrec_signal(SIGINT, vrec_sighandler);
	vrec_signal(SIGHUP, vrec_sighandler);
	vrec_signal(SIGSEGV, vrec_sighandler);
	vrec_signal(SIGTERM, vrec_sighandler);
	signal(SIGPIPE, SIG_IGN);

	/*1. Initialize some hanles of video recording*/
	if (!vrec_initial(&ptVRecInfo, szConfigFile))
	{
		printf("(%d)Can not run vrec_initial() successfully !!\n",__LINE__);
		goto exit_program_1;
	}

#ifdef PRE_RECORDING
	if(prerec_memory_init())
		goto exit_program_0;
#endif

#ifdef USE_DMA_COPY
	g_dma_handle = VMF_DMA_Init(1, 128);
#endif

    if (g_dwSaveTimestamp) {
        if ((g_pFile = fopen(g_pszTimestampPath, "w")) == NULL) {
            fprintf(stderr, "Fail to open file !!\n");
            goto exit_program_1;
        }
    }

	vrecinfo_ptr = ptVRecInfo;

	pthread_create(&writer_thread, NULL, &vrec_writer, ptVRecInfo);
	pthread_setname_np(writer_thread, "write");
	pthread_create(&checker_thread, NULL, &vrec_checker, ptVRecInfo);
	pthread_setname_np(checker_thread, "check");
	if (ptVRecInfo->tAudioBitstreamSrc.bEnable)
	{
		pthread_create(&audio_thread, NULL, &vrec_audio_receiver, ptVRecInfo);
		pthread_setname_np(audio_thread, "audio");
	}
	if (ptVRecInfo->tVideoBitstreamSrc.bEnable)
	{
		pthread_create(&video_thread, NULL, &vrec_video_receiver, ptVRecInfo);
		pthread_setname_np(video_thread, "video");
	}

	msg_receiver(ptVRecInfo);

	pthread_mutex_lock(&ptVRecInfo->VrecMutex);
	bWriterRunning = 0;
	pthread_cond_signal(&ptVRecInfo->VrecCond);
	pthread_mutex_unlock(&ptVRecInfo->VrecMutex);

	pthread_mutex_lock(&ptVRecInfo->CheckerMutex);
	pthread_cond_signal(&ptVRecInfo->CheckerCond);
	pthread_mutex_unlock(&ptVRecInfo->CheckerMutex);

	
	pthread_join(writer_thread, NULL);
	pthread_join(checker_thread, NULL);
	if (ptVRecInfo->tVideoBitstreamSrc.bEnable)
		pthread_join(video_thread, NULL);
	if (ptVRecInfo->tAudioBitstreamSrc.bEnable)
		pthread_join(audio_thread, NULL);
	
#ifdef PRE_RECORDING
exit_program_0:
	/*Fail allocating memory*/
	prerec_memory_release();
#endif

exit_program_1:
	/*Release some hanles of video recording */
	vrec_release(ptVRecInfo);
exit_program_2:

#ifdef USE_DMA_COPY
	VMF_DMA_Descriptor_Destroy(g_dma_desc);
	VMF_DMA_Release(g_dma_handle);
#endif

    if (g_dwSaveTimestamp)
        fclose(g_pFile);

    if (g_pszTimestampPath != NULL) {
        free(g_pszTimestampPath);
        g_pszTimestampPath = NULL;
    }

	if ((szConfigFile != NULL) && (!iUseDefaultConfigFile))
	{
		free(szConfigFile);
		szConfigFile=NULL;
	}
	if (g_szPidFile != NULL)
	{
		delPIDfile(g_szPidFile);
	}

	if (bIsDaemon)
	{
		syslog(LOG_INFO, "Stop vrec process !!\n");
	}
	if( g_szPidFile != NULL)
	{
		free( g_szPidFile );
		g_szPidFile =NULL;
	}
	//return 0;


	return 0;
}
