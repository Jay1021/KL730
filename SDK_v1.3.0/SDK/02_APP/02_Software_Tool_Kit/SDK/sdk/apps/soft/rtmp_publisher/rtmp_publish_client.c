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
#include <stdarg.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <pthread.h>
#include <signal.h>
#include <fcntl.h>
#include <sys/time.h>
#include <sys/stat.h>


#include <sync_ring_buffer.h>
#include <msg_broker.h>


#include "librtmp.h"
#include "iniparser.h"

#define RTMP_PUBLISHER_VERSION	"0.93"

#define RTMP_SRB_MAX_DATA_HEADER_LENGTH	256
#define RTMP_H264_START_CODE_LENGTH		4	// H.264 start code 0x00 00 00 01

#define RTMP_PRINTF	printf

//#define DETAIL_DEBUG // printf detail debug information for audio/video

//#define PTINR_LOG
/*
#ifdef PRINT_LOG
//#define RTMP_PRINTF(str, ...)     do {         printf(str, __VA_ARGS__);     } while (0)
//#define RTMP_PRINTF(var)     do {         printf("%s: %s\n", #var, var);     } while (0)
//#define RTMP_PRINTF(...) printf(__VA_ARGS__)
#define RTMP_PRINTF	printf

#else
#define RTMP_PRINTF(str, ...)
#endif
*/
//==========AV codec default value============================
#define SRB_RCV_VENC_PIN     "venc_srb_1"                //! tinyvenc Output SRB
#define SRB_RCV_VCMD_FIFO     "/tmp/venc/c0/command.fifo" //! communicate with tinyvenc

#define SRB_RCV_AENC_PIN     "aenc_srb_1"				//! tinyaenc Output SRB
#define SRB_RCV_ACMD_FIFO     "/tmp/aenc/c0/command.fifo"	//! communicate with tinyaenc

#define RTMP_DEFAULT_URL	"rtmp://182.254.227.165:1935/livestream/67kws4ry" // default RTMP URL => camera ID C3(10000_1507a00005)


//========= RTMP function return code =============
#define RTMP_RETURN_NODATA		1
#define RTMP_RETURN_SUCCESS		0
#define RTMP_RETURN_ERROR			-1 // return value < 0, error
#define RTMP_RETURN_ERR_INVALID_ARGUMENT		-100
#define RTMP_RETURN_ERR_BUFFER_SIZE_NOTENOUGH					-101

#define RTMP_RETURN_ERR_ACTION_FAIL					-200
#define RTMP_RETURN_ERR_NEGATIVE_TIMESTAMP	-201

#define RTMP_RETURN_ERR_CODEC_FORMAT_INCORRECT	-300


#define MAKEFOURCC(ch0, ch1, ch2, ch3)  ((unsigned int)(unsigned char)(ch0) | ((unsigned int)(unsigned char)(ch1) << 8) | ((unsigned int)(unsigned char)(ch2) << 16) | ((unsigned int)(unsigned char)(ch3) << 24 ))

#define FOURCC_H264 (MAKEFOURCC('H','2','6','4'))
#define FOURCC_CONF (MAKEFOURCC('C','O','N','F'))
#define FOURCC_AAC4 (MAKEFOURCC('A','A','C','4'))
#define FOURCC_G711 (MAKEFOURCC('G','7','1','1'))
#define FOURCC_G726 (MAKEFOURCC('G','7','2','6'))

//======================================
static int gs_iRunning = 1;

int PrintCurretTme()
{
#ifdef DETAIL_DEBUG
	struct timeval tval_now;

	gettimeofday(&tval_now, NULL);

	RTMP_PRINTF("[%ld.%06ld] ", (long int)tval_now.tv_sec, (long int)tval_now.tv_usec);
#endif
    return 0;
}

int GetCurretTme( unsigned int * puiSec, unsigned int * puiUSec)
{
	struct timeval tval_now;

	gettimeofday(&tval_now, NULL);

	*puiSec = tval_now.tv_sec;
	*puiUSec = tval_now.tv_usec;

    return 0;
}

int RTMP_mSleep(unsigned msec)
{
    struct timespec req;


    req.tv_sec = msec / 1000;
    req.tv_nsec = (msec % 1000) * 1000000;

	nanosleep(&req, NULL);
	return 0;
}


//-------------------------------------------------------


int RTMP_LoadConfig( const char * pcConfigFile, char ** ppcRTMPUrl, char ** ppcVideoPath, char ** ppcVideoCommandFifo, char ** ppcAudioPath, char ** ppcAudioCommandFifo)
{
	const char * pcStr = NULL;
    dictionary* ini = NULL;


    if ( ppcRTMPUrl == NULL ||  ppcVideoPath == NULL || ppcVideoCommandFifo == NULL || ppcAudioPath == NULL || ppcAudioCommandFifo == NULL)
    {
        RTMP_PRINTF("[RTMP_LoadConfig] ppcRTMPUrl[%p] == NULL ||  ppcVideoPath[%p] == NULL || ppcVideoCommandFifo[%p] == NULL || ppcAudioPath[%p] == NULL || ppcAudioCommandFifo[%p] == NULL\n", ppcRTMPUrl, ppcVideoPath,  ppcVideoCommandFifo, ppcAudioPath, ppcAudioCommandFifo);

        return RTMP_RETURN_ERR_INVALID_ARGUMENT;
    }

    ini = iniparser_load(pcConfigFile);
    if (!ini)
    {

        RTMP_PRINTF("[RTMP_LoadConfig] load ini file:%s failed, use default.\n", pcConfigFile);
		*ppcRTMPUrl = strdup(RTMP_DEFAULT_URL);

		*ppcVideoPath = strdup(SRB_RCV_VENC_PIN);

		*ppcVideoCommandFifo = strdup(SRB_RCV_VCMD_FIFO);

		*ppcAudioPath = strdup(SRB_RCV_AENC_PIN);

		*ppcAudioCommandFifo = strdup(SRB_RCV_ACMD_FIFO);

		RTMP_PRINTF("[RTMP_LoadConfig] *ppcRTMPUrl(%s), *ppcVideoPath(%s), *ppcVideoCommandFifo(%s), *ppcAudioPath(%s), *ppcAudioCommandFifo(%s)\n", *ppcRTMPUrl, *ppcVideoPath, *ppcVideoCommandFifo, *ppcAudioPath, *ppcAudioCommandFifo);

        return RTMP_RETURN_SUCCESS;
    }


	//General Section

	pcStr = iniparser_getstring(ini, "RTMP:url", NULL);
	if (pcStr)
	{
		*ppcRTMPUrl = strdup(pcStr);
	}
	else
	{
		*ppcRTMPUrl = strdup(RTMP_DEFAULT_URL);
		RTMP_PRINTF("[RTMP_LoadConfig] can't find RTMP:url, use default(%s) /n", *ppcRTMPUrl);
	}


	pcStr = iniparser_getstring(ini, "VideoTrack:path", NULL);
	if (pcStr)
	{
		*ppcVideoPath = strdup(pcStr);
	}
	else
	{
		*ppcVideoPath = strdup(SRB_RCV_VENC_PIN);
		RTMP_PRINTF("[RTMP_LoadConfig] can't find VideoTrack:path, use default(%s) /n", *ppcVideoPath);
	}

	pcStr = iniparser_getstring(ini, "VideoTrack:command_fifo", NULL);
	if (pcStr)
	{
		*ppcVideoCommandFifo = strdup(pcStr);
	}
	else
	{
		*ppcVideoCommandFifo = strdup(SRB_RCV_VCMD_FIFO);
		RTMP_PRINTF("[RTMP_LoadConfig] can't find VideoTrack:command_fifo, use default(%s) /n", *ppcVideoCommandFifo);
	}

	pcStr = iniparser_getstring(ini, "AudioTrack:path", NULL);
	if (pcStr)
	{
		*ppcAudioPath = strdup(pcStr);
	}
	else
	{
		*ppcAudioPath = strdup(SRB_RCV_AENC_PIN);
		RTMP_PRINTF("[RTMP_LoadConfig] can't find AudioTrack:path, use default(%s) /n", *ppcAudioPath);
	}

	pcStr = iniparser_getstring(ini, "AudioTrack:command_fifo", NULL);
	if (pcStr)
	{
		*ppcAudioCommandFifo = strdup(pcStr);
	}
	else
	{
		*ppcAudioCommandFifo = strdup(SRB_RCV_ACMD_FIFO);
		RTMP_PRINTF("[RTMP_LoadConfig] can't find AudioTrack:command_fifo, use default(%s) /n", *ppcAudioCommandFifo);
	}


	RTMP_PRINTF("[RTMP_LoadConfig] *ppcRTMPUrl(%s), *ppcVideoPath(%s), *ppcVideoCommandFifo(%s), *ppcAudioPath(%s), *ppcAudioCommandFifo(%s)\n", *ppcRTMPUrl, *ppcVideoPath, *ppcVideoCommandFifo, *ppcAudioPath, *ppcAudioCommandFifo);

	iniparser_freedict(ini);
	return RTMP_RETURN_SUCCESS;
}

//-----------------------------------------------------------
#define RTMP_CODEC_COMMAND_FORCEKEYFRAME			1	//notify encoder to produce "keyframe"
#define RTMP_CODEC_COMMAND_FORCECONFIGDATA		2  //notify encode to produce "CONF data"
#define RTMP_CODEC_COMMAND_START							3  //Start encode
#define RTMP_CODEC_COMMAND_STOP								4  //Stop encode
// pcCodecCommandPath : name of codec command fifo
// uiCommand : RTMP_CODEC_COMMAND_XXX
int RTMP_Codec_SendCommand(const char * pcCodecCommandPath, const char * pcCodecPinName, unsigned int uiCommand)
{
	MsgContext msg_context;
	int iResult = 0;
	char cCodecChannel = 0;
	int iCodecPinNameLength = 0;

	if( pcCodecCommandPath == NULL || pcCodecPinName == NULL )
	{
		RTMP_PRINTF("[RTMP_Codec_SendCommand] pcCodecCommandPath[%p] || pcCodecPinName[%p]\r\n", pcCodecCommandPath, pcCodecPinName);
		return RTMP_RETURN_ERR_INVALID_ARGUMENT;
	}

	memset( &msg_context, 0, sizeof(msg_context));

	iCodecPinNameLength = strlen(pcCodecPinName);
	if( iCodecPinNameLength == 0 )
	{
		cCodecChannel = 0;
	}
	else
	{
		cCodecChannel = *(pcCodecPinName + iCodecPinNameLength - 1);
	}

	switch(cCodecChannel)
	{
		case '2':
			msg_context.pszHost= "encoder1";
			break;

		case '3':
			msg_context.pszHost = "encoder2";
			break;

		case '4':
			msg_context.pszHost = "encoder3";
			break;

		case '1':
		default :
			msg_context.pszHost = "encoder0";
			break;		

	} 

	printf("[RTMP_Codec_SendCommand], msg_context.host(%s)\n", msg_context.pszHost); 

	msg_context.dwHostLen = strlen(msg_context.pszHost) + 1;
	msg_context.dwDataSize = 0;
	msg_context.bHasResponse = 1;

	switch(uiCommand)
	{
		case RTMP_CODEC_COMMAND_FORCEKEYFRAME:
			msg_context.pszCmd = "forceIntra"; //notify encoder to produce "keyframe"
			break;
			
		case RTMP_CODEC_COMMAND_FORCECONFIGDATA:
			msg_context.pszCmd = "forceCI"; //notify encode to produce "CONF data"
			break;
			
		case RTMP_CODEC_COMMAND_START:
			msg_context.pszCmd = "start"; //Start encode
			break;
			
		case RTMP_CODEC_COMMAND_STOP:
			msg_context.pszCmd = "stop"; //stop encode
			break;
			
		default:
			RTMP_PRINTF("[RTMP_Codec_SendCommand] input invalid uiCommand (%d)\r\n", uiCommand);
			return RTMP_RETURN_ERR_INVALID_ARGUMENT;
	}

	msg_context.dwCmdLen = strlen(msg_context.pszCmd)+1;

	iResult = MsgBroker_SendMsg(pcCodecCommandPath, &msg_context);
	if ( iResult != 0)
	{
		RTMP_PRINTF("[RTMP_Codec_SendCommand] send command to codec, error(%d), Path(%s)\r\n", iResult, pcCodecCommandPath);
		return RTMP_RETURN_ERR_ACTION_FAIL;
	}

	return RTMP_RETURN_SUCCESS;
}




// iGetBufferType: 0: any, 1: config data, 2: H.264 I frame
#define	RTMP_GETCODECBUF_TYPE_ANY					0
#define	RTMP_GETCODECBUF_TYPE_CONFDATA		1
#define	RTMP_GETCODECBUF_TYPE_H264IFRAME	2
#define	RTMP_GETCODECBUF_TYPE_H264				3
#define	RTMP_GETCODECBUF_TYPE_AAC					4

// return : 
// RTMP_RETURN_SUCCESS: get correct buffer type in pstBuffer
// RTMP_RETURN_NODATA: no data in SRB
// RTMP_RETURN_ERR_ACTION_FAIL: SRB_QueryReaderBuff return other value
int RTMP_Codec_GetSRBBuf( SRB_HANDLE_T * phSRBHandle, SRB_BUFFER_T * pstBuffer, int iGetBufferType)
{
	int iResult = 0, iRetval = RTMP_RETURN_SUCCESS;
	int	iRegetBuf = 1;
	unsigned int * puiValues = NULL;

	
	while(iRegetBuf)
	{

		iResult = SRB_QueryReaderBuff( phSRBHandle,  pstBuffer);
		switch( iResult )
		{
			case 0: // success
				puiValues = (unsigned int*) (pstBuffer->buffer);

				switch(iGetBufferType)
				{
					case RTMP_GETCODECBUF_TYPE_ANY:
						return RTMP_RETURN_SUCCESS;

					case RTMP_GETCODECBUF_TYPE_CONFDATA:
						if ( puiValues[0] == FOURCC_CONF)  
						{
							return RTMP_RETURN_SUCCESS;
						}
						else
						{
							iRegetBuf = 1;
						}
						break;

					case RTMP_GETCODECBUF_TYPE_H264:
						if ( puiValues[0] == FOURCC_H264) 
						{
							return RTMP_RETURN_SUCCESS;
						}
						else
						{
							RTMP_PRINTF("[RTMP_Codec_GetSRBBuf] request H264 frame but get FourCC[0X%X] \r\n", puiValues[0]);
							iRegetBuf = 1;
						}						
						break;

					case RTMP_GETCODECBUF_TYPE_AAC:
						if ( puiValues[0] == FOURCC_AAC4) 
						{
							return RTMP_RETURN_SUCCESS;
						}
						else
						{
							RTMP_PRINTF("[RTMP_Codec_GetSRBBuf] request AAC data but get FourCC[0X%X] \r\n", puiValues[0]);
							iRegetBuf = 1;
						}						
						break;

					case RTMP_GETCODECBUF_TYPE_H264IFRAME:
						if ( puiValues[0] == FOURCC_H264) 
						{
							if(	 ( pstBuffer->buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH+RTMP_H264_START_CODE_LENGTH] & 0x1f) != 7 ) // check I frame or not, NAL unit type 7: SPS header, 256+4 = RTMP_SRB_MAX_DATA_HEADER_LENGTH(VMF header) + RTMP_H264_START_CODE_LENGTH(H.264 start code)  
							{
								iRegetBuf = 1;
							}
							else
							{
								return RTMP_RETURN_SUCCESS;
							}
						}
						else
						{
							iRegetBuf = 1;
						}						
						break;
				}
				break;
		
			case 1: // SRB is empty
				iRetval = RTMP_RETURN_NODATA;
				iRegetBuf = 0;
				break;

			default:
				RTMP_PRINTF("[RTMP_Codec_GetSRBBuf] SRB_QueryReaderBuff return value(%d)\r\n",  iResult);
				iRetval = RTMP_RETURN_ERR_ACTION_FAIL;
				iRegetBuf = 0;
				break;
		}
	}
	
	return iRetval;
}

// return the buffer to SRB
int RTMP_Codec_ReturnSRBBuf( SRB_HANDLE_T * phSRBHandle, SRB_BUFFER_T * pstBuffer)
{
	int iResult = 0;
	//unsigned int * puiValues = NULL;
	//int	iRegetBuf = 1;
	
	iResult = SRB_ReturnReaderBuff( phSRBHandle,  pstBuffer);
	if( iResult != 0 )
	{
		printf("[RTMP_Codec_ReturnSRBBuf] warning, SRB_ReturnReaderBuff return(%d)\r\n", iResult);
		return RTMP_RETURN_ERR_ACTION_FAIL;
	}
	return RTMP_RETURN_SUCCESS;
}

// flush all buffer in SRB 
int RTMP_Codec_FlushRingBuffer( SRB_HANDLE_T * phSRBHandle )
{
	int iResult = 0;
	//unsigned int * puiValue = NULL;
	//unsigned int uiConfigLength = 0;
	SRB_BUFFER_T  stBuffer;

	// exception
	if( phSRBHandle == NULL )
	{
		RTMP_PRINTF("[RTMP_Codec_FlushRingBuffer] error, phSRBHandle = NULL \r\n");
	}

	RTMP_PRINTF("[RTMP_Codec_FlushRingBuffer] Handle[%p] flush buffer \r\n", phSRBHandle);

	memset( &stBuffer, 0, sizeof(stBuffer));

	 iResult = RTMP_RETURN_SUCCESS;

	while( iResult == RTMP_RETURN_SUCCESS)
	{
		iResult = RTMP_Codec_GetSRBBuf( phSRBHandle,  &stBuffer, RTMP_GETCODECBUF_TYPE_ANY);
		RTMP_PRINTF("[RTMP_Codec_FlushRingBuffer] RTMP_Codec_GetSRBBuf result(%d) \r\n",  iResult); 
	}

	return RTMP_RETURN_SUCCESS;
}


// if RTMP_RETURN_NODATA, need to sleep a little time to get CONF DATA
int RTMP_Codec_GetAACConfigData( SRB_HANDLE_T * phSRBHandle, SRB_BUFFER_T * pstBuffer, unsigned char * pucAudioConfigBuf, unsigned int * puiAudioConfigLength)
{
	int iResult = 0;
	unsigned int * puiValue = NULL;
	unsigned int uiConfigLength = 0;

	if(  phSRBHandle == NULL || pstBuffer == NULL || pucAudioConfigBuf == NULL || puiAudioConfigLength == NULL )
	{
		RTMP_PRINTF("[RTMP_Codec_GetAACConfigData] error, phSRBHandle[%p], pstBuffer[%p], pucAudioConfigBuf [%p], puiAudioConfigLength[%p] \r\n", phSRBHandle, pstBuffer, pucAudioConfigBuf, puiAudioConfigLength);
		return RTMP_RETURN_ERROR;
	}


	iResult = RTMP_Codec_GetSRBBuf( phSRBHandle,  pstBuffer, RTMP_GETCODECBUF_TYPE_CONFDATA);
	switch( iResult )
	{
		case RTMP_RETURN_SUCCESS: 
			puiValue = (unsigned int *)(pstBuffer->buffer);
			if( *(puiValue+2) == FOURCC_AAC4)
			{
				uiConfigLength = *(puiValue+6);
				if( uiConfigLength <= *(puiAudioConfigLength) )
				{
					memcpy( pucAudioConfigBuf,  pstBuffer->buffer+28, uiConfigLength);
					*(puiAudioConfigLength) = uiConfigLength;

					RTMP_PRINTF("[RTMP_Codec_GetAACConfigData] Got AAC Config Data, size(%d) [0X%X 0X%X]\r\n", *(puiAudioConfigLength), pucAudioConfigBuf[0], pucAudioConfigBuf[1]);

					return RTMP_RETURN_SUCCESS;
				}
				else
				{
					RTMP_PRINTF("error, [RTMP_Codec_GetAACConfigData] AAC Config buffer size(%d) is not enough for CONFDATA(%d)\r\n", *(puiAudioConfigLength), uiConfigLength);
					return RTMP_RETURN_ERR_BUFFER_SIZE_NOTENOUGH;
				}
			}
			else
			{
				RTMP_PRINTF("error, [RTMP_Codec_GetAACConfigData] incorrect codec format 0X%X \r\n", *(puiValue+2));
				return RTMP_RETURN_ERR_CODEC_FORMAT_INCORRECT;
			}
			break;

		default:
			return iResult; 
	}


	return RTMP_RETURN_SUCCESS;
}

int RTMP_Codec_GetH264ConfigData( SRB_HANDLE_T * phSRBHandle, SRB_BUFFER_T * pstBuffer, unsigned char * pucSPSConfigBuf, unsigned int * puiSPSConfigLength, unsigned char * pucPPSConfigBuf, unsigned int * puiPPSConfigLength)
{

	int iResult = 0;
	unsigned int * puiValue = NULL;
	unsigned int uiSPSLength = 0;
	unsigned int uiPPSLength = 0;


	// exception
	if(  phSRBHandle == NULL || pstBuffer == NULL || pucSPSConfigBuf == NULL || puiSPSConfigLength == NULL || pucPPSConfigBuf == NULL || puiPPSConfigLength == NULL )
	{
		RTMP_PRINTF("[RTMP_Codec_GetH264ConfigData] error, phSRBHandle[%p], pstBuffer[%p], pucSPSConfigBuf[%p], puiSPSConfigLength[%p], pucPPSConfigBuf[%p], puiPPSConfigLength[%p] \r\n", phSRBHandle, pstBuffer, pucSPSConfigBuf, puiSPSConfigLength, pucPPSConfigBuf, puiPPSConfigLength);
		return RTMP_RETURN_ERROR;
	}


	iResult = RTMP_Codec_GetSRBBuf( phSRBHandle,  pstBuffer, RTMP_GETCODECBUF_TYPE_CONFDATA);
	switch( iResult )
	{
		case RTMP_RETURN_SUCCESS: 
			puiValue = (unsigned int *)(pstBuffer->buffer);
			if( *(puiValue+2) == FOURCC_H264)
			{
				uiSPSLength = *(puiValue+6);
				uiPPSLength = *(puiValue+7);

				if( (uiSPSLength > *(puiSPSConfigLength))  ||  (uiPPSLength > *(puiPPSConfigLength)) )
				{
						RTMP_PRINTF("error, [RTMP_Codec_GetH264ConfigData] H264 Config buffer, SPS size(datasize =%d, bufsize=%d), PPS size(datasize =%d, bufsize=%d) is not enough for CONFDATA\r\n", uiSPSLength, *(puiSPSConfigLength), uiPPSLength, *(puiPPSConfigLength) );
						return RTMP_RETURN_ERR_BUFFER_SIZE_NOTENOUGH;
				}
				else
				{
					memcpy( pucSPSConfigBuf,  pstBuffer->buffer+32, uiSPSLength);
					*(puiSPSConfigLength) = uiSPSLength;

					memcpy( pucPPSConfigBuf,  pstBuffer->buffer+32+uiSPSLength, uiPPSLength);
					*(puiPPSConfigLength) = uiPPSLength;

					RTMP_PRINTF("[RTMP_Codec_GetH264ConfigData] SPS length(%d)[0X%X 0X%X 0X%X 0X%X 0X%X 0X%X]\r\n", *(puiSPSConfigLength), pucSPSConfigBuf[0], pucSPSConfigBuf[1], pucSPSConfigBuf[2], pucSPSConfigBuf[3], pucSPSConfigBuf[4], pucSPSConfigBuf[5]);
					RTMP_PRINTF("[RTMP_Codec_GetH264ConfigData] PPS length(%d)[0X%X 0X%X 0X%X 0X%X 0X%X 0X%X]\r\n", *(puiPPSConfigLength), pucPPSConfigBuf[0], pucPPSConfigBuf[1], pucPPSConfigBuf[2], pucPPSConfigBuf[3], pucPPSConfigBuf[4], pucPPSConfigBuf[5]);

					return RTMP_RETURN_SUCCESS;
				}
			}
			else
			{
				return RTMP_RETURN_ERR_CODEC_FORMAT_INCORRECT;
			}
			break;

		default:
			return iResult; 
	}

	return RTMP_RETURN_SUCCESS;
}

int RTMP_CodecTimestampToRTMPTimestampMS( unsigned int uiCodecTimestampSec, unsigned int uiCodecTimestampUSec, unsigned int uiRTMPStartTimestampSec, unsigned int uiRTMPStartTimestampUSec, unsigned int * out_puiRTMPTimestampInMS)
{
	unsigned int uiSecDiff = 0;

	if( out_puiRTMPTimestampInMS == NULL )
	{
		return RTMP_RETURN_ERR_INVALID_ARGUMENT;
	}

	if( uiCodecTimestampSec < uiRTMPStartTimestampSec ) 
	{
			uiSecDiff -= (uiCodecTimestampSec - uiRTMPStartTimestampSec) * 1000;
			RTMP_PRINTF("[RTMP_CodecTimestampToRTMPTimestampMS] warning, negative timestamp, codec timestamp(%d, %d), RTSPstart timestamp(%d,%d), uiSecDiff(%d) \r\n", uiCodecTimestampSec, uiCodecTimestampUSec, uiRTMPStartTimestampSec, uiRTMPStartTimestampUSec, uiSecDiff);
			return RTMP_RETURN_ERR_NEGATIVE_TIMESTAMP;
	}

	uiSecDiff =  (uiCodecTimestampSec - uiRTMPStartTimestampSec) * 1000;
	//RTMP_PRINTF("[RTMP_CodecTimestampToRTMPTimestampMS] codec timestamp(%d, %d), RTSPstart timestamp(%d,%d), uiSecDiff(%d) \r\n", uiCodecTimestampSec, uiCodecTimestampUSec, uiRTMPStartTimestampSec, uiRTMPStartTimestampUSec, uiSecDiff);


	if( uiCodecTimestampUSec < uiRTMPStartTimestampUSec )
	{
		if( uiSecDiff == 0 )
		{
			uiSecDiff -= ( uiRTMPStartTimestampUSec - uiCodecTimestampUSec ) / 1000;
			RTMP_PRINTF("[RTMP_CodecTimestampToRTMPTimestampMS] warning, negative timestamp, codec timestamp(%d, %d), RTSPstart timestamp(%d,%d), uiSecDiff(%d) \r\n", uiCodecTimestampSec, uiCodecTimestampUSec, uiRTMPStartTimestampSec, uiRTMPStartTimestampUSec, uiSecDiff);
			return RTMP_RETURN_ERR_NEGATIVE_TIMESTAMP;
		}

		uiSecDiff -= ( uiRTMPStartTimestampUSec - uiCodecTimestampUSec ) / 1000;

	}
	else
	{
		uiSecDiff += ( uiCodecTimestampUSec - uiRTMPStartTimestampUSec ) / 1000 ;
	}

	*out_puiRTMPTimestampInMS = uiSecDiff;

	return RTMP_RETURN_SUCCESS;
}




void* RTMP_Thread_SyncFirstAudioTimeStamp_WithVideoTimeStamp(void * pvParam)
{
	SRB_HANDLE_T * phVideoSRB = NULL;
	SRB_HANDLE_T*  phAudioSRB = NULL;
	SRB_BUFFER_T  stVideoBuffer;
	SRB_BUFFER_T  stAudioBuffer;
	int iGotAudioData = 0;
	int iGotVideoData = 0;
	int iSendFirstAudioData = 0;
	int iSendFirstVideoData = 0;
	//int iSendAudioFlag = 0;
	//int iSendVideoFlag = 0;

	unsigned int *puiValue = NULL;


	int iResult = RTMP_RETURN_SUCCESS;

	unsigned char aucAACConfigData[8];
	unsigned int uiAACConfigDataLength = sizeof(aucAACConfigData); 

	unsigned char aucSPSData[64];
	unsigned int uiSPSDataLength = sizeof(aucSPSData); 

	unsigned char aucPPSData[64];
	unsigned int uiPPSDataLength = sizeof(aucPPSData); 

	unsigned int uiRTMPStartTimestampSec = 0; // wallclock time in RTMP timestamp = 0
	unsigned int uiRTMPStartTimestampUSec = 0; // wallclock time in RTMP timestamp = 0

	unsigned int uiCurrentVideoTimestampSec = 0; // wallclock of video, second 
	unsigned int uiCurrentVideoTimestampUSec = 0; // wallclock of video, micro second
	unsigned int uiCurrentVideoTimestampInMS = 0; // video timestamp

	unsigned int uiAudioTimestampOffsetInMS = 0; // Because the AAC getting packet time will be slower than capture time, the first AAC timestamp uses the current H.264 timestamp.   
	unsigned int uiCurrentAudioTimestampSec = 0; // wallclock of audio, second
	unsigned int uiCurrentAudioTimestampUSec = 0; // wallclock of audio, micro second
	unsigned int uiCurrentAudioTimestampInMS = 0; // audio timestamp


	RTMP_HANDLE hRTMPHandle = NULL; 

	char * pcConfigFilePath = NULL;
	char * pcRTMPUrl = NULL;
	char * pcVideoPath = NULL;
	char * pcVideoCommandFifo = NULL;
	char * pcAudioPath = NULL;
	char * pcAudioCommandFifo = NULL;


	printf("RTMP publisher thread with Pid : %d\n", getpid());

	// reset Codec Buffer
	memset(&stVideoBuffer, 0, sizeof(SRB_BUFFER_T));
	memset(&stAudioBuffer, 0, sizeof(SRB_BUFFER_T));

	if( pvParam == NULL )
	{
		pcConfigFilePath = strdup("rtmp_config.ini"); 
	}
	else
	{
		pcConfigFilePath = (char *)pvParam; 
	}

	iResult = RTMP_LoadConfig( pcConfigFilePath, &pcRTMPUrl, &pcVideoPath, &pcVideoCommandFifo, &pcAudioPath, &pcAudioCommandFifo);
	if( iResult != RTMP_RETURN_SUCCESS )
	{
		RTMP_PRINTF("[RTMP_THREAD] error, RTMP_LoadConfig(%d), load config parameter error\r\n", iResult);
		goto shutdown_procedure;		
	}


	// initial Codec SRB
	phVideoSRB = SRB_InitReader(pcVideoPath);
	if( phVideoSRB == NULL )
	{
		RTMP_PRINTF("[RTMP_THREAD] error, SRB_InitReader, phVideoSRB = NULL \r\n");
		goto shutdown_procedure;
	}
	else
	{
		RTMP_PRINTF("[RTMP_THREAD] SRB_InitReader, phVideoSRB[%p]\r\n", phVideoSRB);
	}

	phAudioSRB = SRB_InitReader(pcAudioPath);
	if( phAudioSRB == NULL )
	{
		RTMP_PRINTF("[RTMP_THREAD] error, SRB_InitReader, phAudioSRB = NULL \r\n");
		goto shutdown_procedure;
	}
	else
	{
		RTMP_PRINTF("[RTMP_THREAD] SRB_InitReader, phAudioSRB[%p]\r\n", phAudioSRB);
	}


	// send start command to codec
	iResult = RTMP_Codec_SendCommand(pcAudioCommandFifo, pcAudioPath, RTMP_CODEC_COMMAND_START);
	if( iResult != RTMP_RETURN_SUCCESS)
	{
		RTMP_PRINTF("[RTMP_THREAD] error, audio, RTMP_Codec_SendCommand RTMP_CODEC_COMMAND_START result=%d \r\n", iResult);
		goto shutdown_procedure;
	}
	else
	{
		RTMP_PRINTF("[RTMP_THREAD] audio, RTMP_Codec_SendCommand RTMP_CODEC_COMMAND_START \r\n");
	}

	iResult = RTMP_Codec_SendCommand(pcVideoCommandFifo, pcVideoPath, RTMP_CODEC_COMMAND_START);
	if( iResult != RTMP_RETURN_SUCCESS)
	{
		RTMP_PRINTF("[RTMP_THREAD] error, video, RTMP_Codec_SendCommand RTMP_CODEC_COMMAND_START result=%d \r\n", iResult);
		goto shutdown_procedure;
	}
	else
	{
		RTMP_PRINTF("[RTMP_THREAD] video, RTMP_Codec_SendCommand RTMP_CODEC_COMMAND_START \r\n");
	}


	while(gs_iRunning)
	{
		iSendFirstAudioData = 0;
		iSendFirstVideoData = 0;

		uiRTMPStartTimestampSec = 0;
		uiRTMPStartTimestampUSec = 0;

		uiCurrentVideoTimestampSec = 0;
		uiCurrentVideoTimestampUSec = 0;
		uiCurrentVideoTimestampInMS = 0;

		uiCurrentAudioTimestampSec = 0;
		uiCurrentAudioTimestampUSec = 0;
		uiAudioTimestampOffsetInMS = 0;  
		uiCurrentAudioTimestampInMS = 0;

		//iSendAudioFlag = 0;
		//iSendVideoFlag = 0;


		// start RTMP connection
		hRTMPHandle = NULL;
		RTMP_PRINTF("[RTMP_THREAD] start rtmp connection\r\n");
		iResult = RTMPPublisher_Create( pcRTMPUrl, &hRTMPHandle );
		if( iResult != RTMPPUBLISHER_RETURN_SUCCESS)
		{
			int iSleepCount = 0;
			RTMP_PRINTF("[RTMP_THREAD] warning, RTMPPublisher_Create result(%d), url(%s)\r\n", iResult, pcRTMPUrl);
			
			while(gs_iRunning)
			{
				iSleepCount ++;
				RTMP_PRINTF("%d\n", iSleepCount);
				RTMP_mSleep(1000);
				if( iSleepCount >= 10 )
				{
					RTMP_PRINTF(" RTMP create retry \r\n");
					iSleepCount = 0;
					break;
				}
			}
			continue;
		}

		RTMP_PRINTF("[RTMP_THREAD] success, RTMPPublisher_Create url(%s), hRTMPHandle[%p]\r\n", pcRTMPUrl, hRTMPHandle);

		// flush ring buffer
		RTMP_PRINTF("[RTMP_THREAD] flush buffer\r\n");
		RTMP_Codec_FlushRingBuffer(phAudioSRB);
		RTMP_Codec_FlushRingBuffer(phVideoSRB);

		// Force codec to send CONF data
		RTMP_PRINTF("[RTMP_THREAD] force codec config data\r\n");
		RTMP_Codec_SendCommand(pcAudioCommandFifo, pcAudioPath, RTMP_CODEC_COMMAND_FORCECONFIGDATA);
		RTMP_Codec_SendCommand(pcVideoCommandFifo, pcVideoPath, RTMP_CODEC_COMMAND_FORCECONFIGDATA);


		// keep the CONF data for audio / video
		RTMP_PRINTF("[RTMP_THREAD]  Get CONF data\r\n");
		iGotAudioData = 0;
		iGotVideoData = 0;
	
		while( iGotAudioData == 0 ||  iGotVideoData == 0 )
		{
			RTMP_mSleep(10);
			if( iGotAudioData == 0 )
			{
				uiAACConfigDataLength = sizeof(aucAACConfigData); 
				iResult = RTMP_Codec_GetAACConfigData( phAudioSRB, &stAudioBuffer, aucAACConfigData, &uiAACConfigDataLength);
				if( iResult == RTMP_RETURN_SUCCESS)
				{
					iGotAudioData = 1;
					RTMP_PRINTF("[RTMP_THREAD] Got AAC Config data, AAC Config length(%d) data[0X%X 0X%X 0X%X 0X%X] \r\n", uiAACConfigDataLength, aucAACConfigData[0], aucAACConfigData[1], aucAACConfigData[2], aucAACConfigData[3]);
				}
				else
				{
					RTMP_PRINTF("[RTMP_THREAD] RTMP_Codec_GetAACConfigData(%d) wait AAC config data \r\n",  iResult);
					RTMP_Codec_SendCommand(pcAudioCommandFifo, pcAudioPath, RTMP_CODEC_COMMAND_FORCECONFIGDATA);
				}
			}

			if( iGotVideoData == 0 )
			{
				uiSPSDataLength = sizeof(aucSPSData); 
				uiPPSDataLength = sizeof(aucPPSData); 
				iResult = RTMP_Codec_GetH264ConfigData( phVideoSRB, &stVideoBuffer, aucSPSData, &uiSPSDataLength, aucPPSData, &uiPPSDataLength);
				if( iResult == RTMP_RETURN_SUCCESS)
				{
					iGotVideoData = 1;
					RTMP_PRINTF("[RTMP_THREAD] Got H264 Config data, SPS length(%d) data[0X%X 0X%X 0X%X 0X%X 0X%X], PPS length(%d) data[0X%X 0X%X 0X%X 0X%X 0X%X] \r\n", uiSPSDataLength, aucSPSData[0], aucSPSData[1], aucSPSData[2], aucSPSData[3], aucSPSData[4],  uiPPSDataLength, aucPPSData[0], aucPPSData[1], aucPPSData[2], aucPPSData[3], aucPPSData[4]);
				}
				else
				{
					RTMP_PRINTF("[RTMP_THREAD] RTMP_Codec_GetH264ConfigData(%d) wait H264 SPS/PPS header\r\n",  iResult);
					RTMP_Codec_SendCommand(pcVideoCommandFifo, pcVideoPath, RTMP_CODEC_COMMAND_FORCECONFIGDATA);
				}
			}

		}

		// force I frame
		RTMP_PRINTF("[RTMP_THREAD] force Video I frame\r\n");
		RTMP_Codec_SendCommand(pcVideoCommandFifo, pcVideoPath, RTMP_CODEC_COMMAND_FORCEKEYFRAME);

		// get the first I frame of video and keep the current timestamp of the start timestamp for RTMP protocol timestamp 0
        // send the SPS/PPS header+first video frame and AAC config+first audio frame 
		iGotAudioData = 0;
		iGotVideoData = 0;
		while(gs_iRunning)
		{
			iResult = RTMP_Codec_GetSRBBuf( phVideoSRB, &stVideoBuffer, RTMP_GETCODECBUF_TYPE_H264IFRAME);
			if( iResult == RTMP_RETURN_SUCCESS)
			{
				puiValue = (unsigned int *)(stVideoBuffer.buffer);
				uiRTMPStartTimestampSec = uiCurrentVideoTimestampSec = puiValue[1];
				uiRTMPStartTimestampUSec = uiCurrentVideoTimestampUSec = puiValue[2];
				uiCurrentVideoTimestampInMS = 0;
				RTMP_PRINTF("[RTMP_THREAD] got first H264 I frame, timestamp(%u,%u) \r\n", uiRTMPStartTimestampSec, uiRTMPStartTimestampUSec);
				RTMP_PRINTF("[RTMP_THREAD] H264 frame, frame size(%d), data [0X%X 0X%X 0X%X 0X%X 0X%X]  \r\n", puiValue[3], stVideoBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH], stVideoBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH+1], stVideoBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH+2], stVideoBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH+3], stVideoBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH+4]);

				RTMP_PRINTF("[RTMP_THREAD] first I frame, SPSlength(%d) data [0X%X 0X%X 0X%X 0X%X 0X%X 0X%X], PPSlength(%d) data [0X%X 0X%X 0X%X 0X%X 0X%X 0X%X], frame data [0X%X 0X%X 0X%X 0X%X 0X%X 0X%X]  \r\n", uiSPSDataLength, stVideoBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH], stVideoBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH+1], stVideoBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH+2], stVideoBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH+3], stVideoBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH+4], stVideoBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH+5], uiPPSDataLength, stVideoBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH+uiSPSDataLength], stVideoBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH+uiSPSDataLength+1], stVideoBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH+uiSPSDataLength+2], stVideoBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH+uiSPSDataLength+3], stVideoBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH+uiSPSDataLength+4], stVideoBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH+uiSPSDataLength+5], stVideoBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH+uiSPSDataLength+uiPPSDataLength], stVideoBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH+uiSPSDataLength+uiPPSDataLength+1], stVideoBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH+uiSPSDataLength+uiPPSDataLength+2], stVideoBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH+uiSPSDataLength+uiPPSDataLength+3], stVideoBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH+uiSPSDataLength+uiPPSDataLength+4], stVideoBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH+uiSPSDataLength+uiPPSDataLength+5] );

				if( iSendFirstVideoData == 0)
				{
					iSendFirstVideoData = 1;
					// send SPS/PPS header
					RTMP_PRINTF("[RTMP_THREAD] send H264 Config, video timestamp(%d) \r\n ", uiCurrentVideoTimestampInMS);
					// skip  0x00 00 00 01 start code
					iResult = RTMPPublisher_WriteH264SPSPPSData( hRTMPHandle, aucSPSData+RTMP_H264_START_CODE_LENGTH, uiSPSDataLength-RTMP_H264_START_CODE_LENGTH, aucPPSData+RTMP_H264_START_CODE_LENGTH, uiPPSDataLength-RTMP_H264_START_CODE_LENGTH, uiCurrentVideoTimestampInMS);
					if( iResult != RTMP_RETURN_SUCCESS )
					{
						// reconnect
						printf("[RTMP_THREAD] warning, RTMPPublisher_WriteH264SPSPPSData() fail\r\n");
						goto reconnect_procedure;
					}
					
				}

				RTMP_PRINTF("[RTMP_THREAD] send H264 data, video timestamp(%d) \r\n ", uiCurrentVideoTimestampInMS);
				// If I frame, skip SPS/PPS header and 0x00 00 00 01 start code
				// send Video data
				if(	 ( stVideoBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH+RTMP_H264_START_CODE_LENGTH] & 0x1f) == 7 ) // check I frame or not, NAL unit type 7: SPS header, 256 + 4 = RTMP_SRB_MAX_DATA_HEADER_LENGTH(VMF header) + RTMP_H264_START_CODE_LENGTH(H.264 start code)
				{
					iResult = RTMPPublisher_WriteH264RawData( hRTMPHandle, stVideoBuffer.buffer+RTMP_SRB_MAX_DATA_HEADER_LENGTH+uiSPSDataLength+uiPPSDataLength+RTMP_H264_START_CODE_LENGTH, puiValue[3]-uiSPSDataLength-uiPPSDataLength-RTMP_H264_START_CODE_LENGTH, uiCurrentVideoTimestampInMS, RTMPPUBLISHER_H264_KEYFRAME );
				}
				else
				{
					iResult = RTMPPublisher_WriteH264RawData( hRTMPHandle, stVideoBuffer.buffer+RTMP_SRB_MAX_DATA_HEADER_LENGTH+RTMP_H264_START_CODE_LENGTH, puiValue[3]-RTMP_H264_START_CODE_LENGTH, uiCurrentVideoTimestampInMS, RTMPPUBLISHER_H264_NON_KEYFRAME );
				}	

				if( iResult != RTMP_RETURN_SUCCESS )
				{
					// reconnect
					printf("[RTMP_THREAD] warning, RTMPPublisher_WriteH264RawData() fail\r\n");
					goto reconnect_procedure;
				}

				break;
			}
			else
			{
				RTMP_PRINTF("[RTMP_THREAD] try to get first I frame, iResult(%d) \r\n", iResult);
				RTMP_mSleep(10);
			}
		}

		while(gs_iRunning)
		{
			// receive RTMP server message
			/*iResult = RTMPPublisher_CheckSendRecv( hRTMPHandle, 0, 0);
			if( iResult == RTMPPUBLISHER_RETURN_ERROR_CONNECTION_STATUS)
			{
				goto reconnect_procedure;
			}*/
			
			{
				// get AAC data
				iResult = RTMP_Codec_GetSRBBuf( phAudioSRB, &stAudioBuffer, RTMP_GETCODECBUF_TYPE_AAC);
				if( iResult == RTMP_RETURN_SUCCESS)
				{
					puiValue = (unsigned int *)(stAudioBuffer.buffer);
					uiCurrentAudioTimestampSec = puiValue[1];
					uiCurrentAudioTimestampUSec = puiValue[2];
					iResult = RTMP_CodecTimestampToRTMPTimestampMS( uiCurrentAudioTimestampSec,uiCurrentAudioTimestampUSec, uiRTMPStartTimestampSec, uiRTMPStartTimestampUSec, &uiCurrentAudioTimestampInMS);
					if( iResult == RTMP_RETURN_SUCCESS )
					{
						if( iSendFirstAudioData == 0)
						{
							
							if( uiCurrentVideoTimestampInMS > uiCurrentAudioTimestampInMS )
							{
								uiAudioTimestampOffsetInMS = uiCurrentVideoTimestampInMS - uiCurrentAudioTimestampInMS;
							}
							else
							{
								uiAudioTimestampOffsetInMS = 0;
							}
							RTMP_PRINTF("[RTMP_THREAD] audio timestamp offset(%d), first audio timestamp(%d), current video timestamp(%d)\r\n", uiAudioTimestampOffsetInMS, uiCurrentAudioTimestampInMS, uiCurrentVideoTimestampInMS);
						}

						uiCurrentAudioTimestampInMS += uiAudioTimestampOffsetInMS;
						if( uiCurrentAudioTimestampInMS < uiCurrentVideoTimestampInMS)
						{
#ifdef DETAIL_DEBUG
							RTMP_PRINTF("[RTMP_THREAD] warning, force audio timestamp, audio timestamp(%u) < video timestamp(%u)\r\n",  uiCurrentAudioTimestampInMS, uiCurrentVideoTimestampInMS);
#endif
							uiCurrentAudioTimestampInMS = uiCurrentVideoTimestampInMS;
						}
#ifdef DETAIL_DEBUG
						PrintCurretTme();
						RTMP_PRINTF("[RTMP_THREAD] got AAC data, timestamp(%u,%u) in MS(%u)\r\n", uiCurrentAudioTimestampSec, uiCurrentAudioTimestampUSec, uiCurrentAudioTimestampInMS);
						RTMP_PRINTF("[RTMP_THREAD] AAC data, frame size(%d), data[0X%X 0X%X 0X%X 0X%X 0X%X]  \r\n", puiValue[3], stAudioBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH], stAudioBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH+1], stAudioBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH+2], stAudioBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH+3], stAudioBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH+4]);
#endif
						if( iSendFirstAudioData == 0)
						{
							iSendFirstAudioData = 1;
							// send AAC Conf header
							RTMP_PRINTF("[RTMP_THREAD] send AAC Config, audio timestamp(%d) \r\n ", uiCurrentAudioTimestampInMS);
							iResult = RTMPPublisher_WriteAACRawData( hRTMPHandle, aucAACConfigData, uiAACConfigDataLength, uiCurrentAudioTimestampInMS, RTMPPUBLISHER_AAC_CONFIG_INFO );
							if( iResult != RTMP_RETURN_SUCCESS )
							{
								// reconnect
								printf("[RTMP_THREAD] warning, RTMPPublisher_WriteAACRawData( CONF Data) fail\r\n");
								goto reconnect_procedure;
							}
						}
#ifdef DETAIL_DEBUG
						PrintCurretTme();
						RTMP_PRINTF("[RTMP_THREAD] send AAC data, audio timestamp(%d) \r\n ", uiCurrentAudioTimestampInMS);
#endif
						// send Audio data
						iResult = RTMPPublisher_WriteAACRawData( hRTMPHandle, stAudioBuffer.buffer+RTMP_SRB_MAX_DATA_HEADER_LENGTH, puiValue[3], uiCurrentAudioTimestampInMS, RTMPPUBLISHER_AAC_DATA );
						if( iResult != RTMP_RETURN_SUCCESS )
						{
							// reconnect
							printf("[RTMP_THREAD] warning, RTMPPublisher_WriteAACRawData( Bitstream ) fail\r\n");
							goto reconnect_procedure;
						}
						iGotAudioData = 1;
					}
					else
					{
						RTMP_PRINTF("[RTMP_THREAD] warning negative timestamp, got AAC data,  frame size(%d), data[0X%X 0X%X 0X%X 0X%X 0X%X], timestamp(%u,%u) in MS(%d)\r\n",  puiValue[3], stAudioBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH], stAudioBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH+1], stAudioBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH+2], stAudioBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH+3], stAudioBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH+4], uiCurrentAudioTimestampSec, uiCurrentAudioTimestampUSec, uiCurrentAudioTimestampInMS);
						iGotAudioData = 0;
					}
				}
				else
				{
#ifdef DETAIL_DEBUG
					RTMP_PRINTF(" get audio data, result(%d) \r\n", iResult);
#endif
				}
			}

			//if( iGotVideoData == 0 )
			{
				// get H.264 data
				iResult = RTMP_Codec_GetSRBBuf( phVideoSRB, &stVideoBuffer, RTMP_GETCODECBUF_TYPE_H264);
				if( iResult == RTMP_RETURN_SUCCESS)
				{
					puiValue = (unsigned int *)(stVideoBuffer.buffer);
					uiCurrentVideoTimestampSec = puiValue[1];
					uiCurrentVideoTimestampUSec = puiValue[2];
					RTMP_CodecTimestampToRTMPTimestampMS( uiCurrentVideoTimestampSec, uiCurrentVideoTimestampUSec, uiRTMPStartTimestampSec, uiRTMPStartTimestampUSec, &uiCurrentVideoTimestampInMS);
					
					if( uiCurrentVideoTimestampInMS < uiCurrentAudioTimestampInMS )
					{
#ifdef DETAIL_DEBUG
						RTMP_PRINTF("[RTMP_THREAD] warning, force video timestamp, video timestamp(%u) < audio timestamp(%u)\r\n",  uiCurrentVideoTimestampInMS, uiCurrentAudioTimestampInMS);
#endif
						uiCurrentVideoTimestampInMS = uiCurrentAudioTimestampInMS;
					}

#ifdef DETAIL_DEBUG					
					PrintCurretTme();
					RTMP_PRINTF("[RTMP_THREAD] got H264 data, timestamp(%u,%u) in MS(%u)\r\n", uiCurrentVideoTimestampSec, uiCurrentVideoTimestampUSec, uiCurrentVideoTimestampInMS);
					RTMP_PRINTF("[RTMP_THREAD] H264 data, frame size(%d), data[0X%X 0X%X 0X%X 0X%X 0X%X 0X%X 0X%X 0X%X 0X%X 0X%X]  \r\n", puiValue[3], stVideoBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH], stVideoBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH+1], stVideoBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH+2], stVideoBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH+3], stVideoBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH+4], stVideoBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH+5], stVideoBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH+6], stVideoBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH+7], stVideoBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH+8], stVideoBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH+9]);

					PrintCurretTme();
					RTMP_PRINTF("[RTMP_THREAD] send H264 data, video timestamp(%d) \r\n ", uiCurrentVideoTimestampInMS);
#endif
					// If I frame, skip SPS/PPS header and 0x00 00 00 01 start code
					// send Video data
					if(	 ( stVideoBuffer.buffer[RTMP_SRB_MAX_DATA_HEADER_LENGTH+RTMP_H264_START_CODE_LENGTH] & 0x1f) == 7 ) // check I frame or not, NAL unit type 7: SPS header, 260 = RTMP_SRB_MAX_DATA_HEADER_LENGTH(VMF header) + RTMP_H264_START_CODE_LENGTH(H.264 start code)
					{
						iResult = RTMPPublisher_WriteH264RawData( hRTMPHandle, stVideoBuffer.buffer+RTMP_SRB_MAX_DATA_HEADER_LENGTH+uiSPSDataLength+uiPPSDataLength+RTMP_H264_START_CODE_LENGTH, puiValue[3]-uiSPSDataLength-uiPPSDataLength-RTMP_H264_START_CODE_LENGTH, uiCurrentVideoTimestampInMS, RTMPPUBLISHER_H264_KEYFRAME );
					}
					else
					{
						iResult = RTMPPublisher_WriteH264RawData( hRTMPHandle, stVideoBuffer.buffer+RTMP_SRB_MAX_DATA_HEADER_LENGTH+RTMP_H264_START_CODE_LENGTH, puiValue[3]-RTMP_H264_START_CODE_LENGTH, uiCurrentVideoTimestampInMS, RTMPPUBLISHER_H264_NON_KEYFRAME );
					}	

					if( iResult != RTMP_RETURN_SUCCESS )
					{
						// reconnect
						printf("[RTMP_THREAD] warning, RTMPPublisher_WriteH264RawData( Bitstream ) fail\r\n");
						goto reconnect_procedure;
					}
					iGotVideoData = 1;
				}
			}

			if( iGotVideoData == 0 && iGotAudioData == 0 )
			{
				RTMP_mSleep(10);
				continue;
			}

			iGotVideoData = 0; 
			iGotAudioData = 0;

		}


reconnect_procedure:
		// abnormal to disconnect rtmp and retry again
		printf("[RTMP_THREAD], reconnect \r\n");
		// return video/audio buffer
		if( stVideoBuffer.buffer != NULL)
		{
			RTMP_Codec_ReturnSRBBuf(phVideoSRB, &stVideoBuffer);
		}

		if( stAudioBuffer.buffer != NULL)
		{
			RTMP_Codec_ReturnSRBBuf(phAudioSRB, &stAudioBuffer);
		}

		RTMPPublisher_Close( hRTMPHandle );
		hRTMPHandle = NULL;

	}

shutdown_procedure:

	// return SRB buffer if necessary
	if( phVideoSRB && stVideoBuffer.buffer )
	{
		RTMP_Codec_ReturnSRBBuf(phVideoSRB, &stVideoBuffer);
	}

	if( phAudioSRB && stAudioBuffer.buffer )
	{
		RTMP_Codec_ReturnSRBBuf(phAudioSRB, &stAudioBuffer);
	}

	// send stop command to codec
	RTMP_Codec_SendCommand(pcVideoCommandFifo, pcVideoPath, RTMP_CODEC_COMMAND_STOP);
	RTMP_Codec_SendCommand(pcAudioCommandFifo, pcAudioPath, RTMP_CODEC_COMMAND_STOP);

	// release SRB handle
	SRB_Release(phVideoSRB);
	SRB_Release(phAudioSRB);



	if( pcConfigFilePath )
	{
		free(pcConfigFilePath);
	}

	if( pcRTMPUrl )
	{
		free(pcRTMPUrl);
	}

	if( pcVideoPath )
	{
		free(pcVideoPath);
	}

	if( pcVideoCommandFifo )
	{
		free(pcVideoCommandFifo);
	}

	if( pcAudioPath )
	{
		free(pcAudioPath);
	}

	if( pcAudioCommandFifo )
	{
		free(pcAudioCommandFifo);
	}
	
	return NULL;
}

void print_usage(void)
{
	fprintf(stderr,	"Usage:\n"
					"rtmp_publisher [-D] [-c config_file][-h] \n"
					"Options:\n"
					"    -D                 Run as Daemon\n"
					"    -c config_file     Configuration file of RTMP Publisher\n"
					"    -h                 This help\n");
}


static void sig_kill(int signo)
{
	printf("[rtmp_test] receive SIGNAL: %d\r\n", signo);
	gs_iRunning = 0;
} //sig_kill

int main( int argc, char **argv)
{
	unsigned int bIsDaemon = 0;
	char* pcConfigFile=NULL;
	pthread_t srb_pid;
	int i;

	printf(" RTMP Publisher, version: %s \n", RTMP_PUBLISHER_VERSION);

	while ((i=getopt(argc, argv, "Dc:h")) != -1)
	{
		switch(i)
		{
			case 'D':
				bIsDaemon = 1;
				break;
			case 'c':
				pcConfigFile = strdup(optarg);
				break;
			case 'h':
			default:
				print_usage();
				goto exit_program_1;
		}
	}

    /* run as Daemon*/
    if (bIsDaemon) {
		daemon(1, 1);
	}

	signal(SIGTERM, sig_kill);
	signal(SIGINT, sig_kill);
	signal(SIGPIPE, SIG_IGN);

	/* Create a SRB reader thread to receive bitstream */

	pthread_create(&srb_pid, NULL, RTMP_Thread_SyncFirstAudioTimeStamp_WithVideoTimeStamp, pcConfigFile);	

	while(gs_iRunning)
	{
		sleep(1);
	}

	//================================
	
	pthread_join(srb_pid, NULL);

exit_program_1:
	RTMP_PRINTF("Stop RTMP publisher \r\n");

	return 0;
}
