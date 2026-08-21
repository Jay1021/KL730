// librtmp.c : Defines the entry point for the console application.
//


#include "rtmp_sys.h"    
#include "log.h"    
#include "amf.h"
#include "librtmp.h"
#include <stdlib.h>
#include <string.h>


typedef struct __RTMP_PUBLISHER__
{
 	RTMP * m_RP_pstRtmp;
	RTMPPacket m_RP_stRtmpPacket;
} RTMP_PUBLISHER;

#define RTMPPUBLISHER_RETURN_SOCKET_WRITEABLE											1
#define RTMPPUBLISHER_RETURN_SOCKET_TIMEOUT											2


#define RTMPPUBLISHER_RETURN_SUCCESS												0
#define RTMPPUBLISHER_RETURN_ERROR_INVALID_INPUT_ARGUMENT	-1
#define RTMPPUBLISHER_RETURN_ERROR_MEMORY_ISSUE						-2

#define RTMPPUBLISHER_RETURN_ERROR_CONNECTION_STATUS				-100


int RTMPPublisher_Create( char * pcURI, RTMP_HANDLE * out_phRTMPHandle )
{
    RTMP * pstRtmp;
	int iResult;

	if( pcURI == NULL || out_phRTMPHandle == NULL )
	{
		return RTMPPUBLISHER_RETURN_ERROR_INVALID_INPUT_ARGUMENT;
	}

	*out_phRTMPHandle = NULL;

    pstRtmp = RTMP_Alloc();   
    if( pstRtmp == NULL) 
	{
		return RTMPPUBLISHER_RETURN_ERROR_MEMORY_ISSUE;      
	}

    RTMP_Init(pstRtmp);   

    iResult = RTMP_SetupURL(pstRtmp, pcURI);   
	if( iResult != TRUE) 
	{
		printf("Error, [RTMPPublisher_Create] URI=%s, URI is incorrect\r\n", pcURI);
		RTMP_Free(pstRtmp);
		return RTMPPUBLISHER_RETURN_ERROR_INVALID_INPUT_ARGUMENT;  
	}
  
	pstRtmp->Link.lFlags |= RTMP_LF_LIVE;


#if 1
    pstRtmp->m_outChunkSize = 4096;
    pstRtmp->m_bSendChunkSizeInfo = TRUE;
    pstRtmp->m_bUseNagle = TRUE;
#else
    pstRtmp->m_outChunkSize = RTMP_DEFAULT_CHUNKSIZE;//
    pstRtmp->m_bSendChunkSizeInfo = FALSE;

    pstRtmp->m_bUseNagle = FALSE;
#endif

    RTMP_EnableWrite(pstRtmp);   
  
    iResult = RTMP_Connect(pstRtmp, NULL);   
	if( iResult != TRUE) 
	{
		printf("Error, [RTMPPublisher_Create] RTMP_Connect fail\r\n");

		RTMP_Close(pstRtmp);
		RTMP_Free(pstRtmp);

		return RTMPPUBLISHER_RETURN_ERROR_CONNECTION_STATUS;  
	}
  
  
    iResult = RTMP_ConnectStream(pstRtmp,0);   

	printf("[RTMPPublisher_Create] RTMP_ConnectStream return(%d)\r\n", iResult);

	{
		RTMP_PUBLISHER * pstRTMPPublisher = NULL;

		pstRTMPPublisher = (RTMP_PUBLISHER *)(calloc(1, sizeof(RTMP_PUBLISHER)));
		if( pstRTMPPublisher == NULL )
		{
			printf("Error, [RTMPPublisher_Create] RTMP_PUBLISHER malloc fail\r\n");

			RTMP_Close(pstRtmp);
			RTMP_Free(pstRtmp);
			return RTMPPUBLISHER_RETURN_ERROR_MEMORY_ISSUE;
		}
		pstRTMPPublisher->m_RP_pstRtmp = pstRtmp;

		*out_phRTMPHandle = (RTMP_HANDLE)pstRTMPPublisher;
	}

	return RTMPPUBLISHER_RETURN_SUCCESS;
}


int RTMPPublisher_Close(  RTMP_HANDLE hRTMPHandle )
{
	RTMP * pstRtmp;
	RTMP_PUBLISHER * pstRTMPPublisher;

	if( hRTMPHandle == NULL )
	{
		return RTMPPUBLISHER_RETURN_ERROR_INVALID_INPUT_ARGUMENT;
	}

	pstRTMPPublisher = (RTMP_PUBLISHER *)hRTMPHandle;

	pstRtmp = pstRTMPPublisher->m_RP_pstRtmp;

	RTMPPacket_Free(&(pstRTMPPublisher->m_RP_stRtmpPacket));

	RTMP_DeleteStream(pstRtmp);

	RTMP_Close(pstRtmp);

	RTMP_Free(pstRtmp);

	free(pstRTMPPublisher);

	return RTMPPUBLISHER_RETURN_SUCCESS;
}


// if iTimeoutInMinSeconds value < 0, blocking mode
// if iTimeoutInMinSeconds value = 0, check current status 
// if iTimeoutInMinSeconds value > 0, timeout value

// RTMPPUBLISHER_RETURN_ERROR_CONNECTION_STATUS : socket read error
// RTMPPUBLISHER_RETURN_SOCKET_WRITEABLE : socket can send modia
// RTMPPUBLISHER_RETURN_SOCKET_TIMEOUT : socket timeout

int RTMPPublisher_CheckSendRecv( RTMP_HANDLE hRTMPHandle, int iSelectWritesocket, int iTimeoutInMinSeconds)
{
     fd_set read_sockset, write_sockset; 
	 struct timeval * pstTimeout = NULL;
	 struct timeval stTimeout = {0,0};
	 int socket;
	 //int iResult;
	 RTMP * pstRtmp = NULL;

	RTMP_PUBLISHER * pstRTMPPublisher = NULL;
	//RTMPPacket * pstRtmpPacket = NULL;

	 if( hRTMPHandle == NULL )
	 {
		printf("[%s](%s:%d) hRTMPHandle[%p] == NULL \n",__func__, __FILE__, __LINE__, hRTMPHandle);
		return	RTMPPUBLISHER_RETURN_ERROR_INVALID_INPUT_ARGUMENT;
	 }
	
	pstRTMPPublisher = (RTMP_PUBLISHER *)hRTMPHandle;

	pstRtmp = pstRTMPPublisher->m_RP_pstRtmp;
	//pstRtmpPacket = &(pstRTMPPublisher->m_RP_stRtmpPacket);


	//pstRtmpPacket

     if( ! RTMP_IsConnected(pstRtmp) || RTMP_IsTimedout(pstRtmp) )
     {
		printf("[%s](%s:%d) ! RTMP_IsConnected(%d) || RTMP_IsTimedout(%d) \n",__func__, __FILE__, __LINE__, ! RTMP_IsConnected(pstRtmp), RTMP_IsTimedout(pstRtmp));
		return RTMPPUBLISHER_RETURN_ERROR_CONNECTION_STATUS;
     }

	 if( iTimeoutInMinSeconds < 0 )
	 {
		 pstTimeout = NULL;
	 }
	 else if( iTimeoutInMinSeconds == 0 )
	 {
		 pstTimeout = &stTimeout;
	 }
	 else
	 {
		 pstTimeout = &stTimeout;
		 stTimeout.tv_sec = iTimeoutInMinSeconds/1000;
		 stTimeout.tv_usec = (iTimeoutInMinSeconds%1000)* 1000;
	 }

	 socket = RTMP_Socket(pstRtmp);

     FD_ZERO(&read_sockset); 
	 FD_SET(RTMP_Socket(pstRtmp), &read_sockset);


     FD_ZERO(&write_sockset); 
	 if( iSelectWritesocket )
	 {
		 FD_SET( socket, &write_sockset);
	 }

     register int result = select( socket + 1, &read_sockset, &write_sockset, NULL, pstTimeout);
     while ( result > 0 ) 
     {

		 if( FD_ISSET( socket, &read_sockset) )
		 {
			char acRecvBuffer[1600];
			int iRecvBytes = 0;
			result --;

#if 1

			iRecvBytes = recv( socket, acRecvBuffer, 1600, 0);
			printf("[%s] recv result(%d)\r\n", __func__ , iRecvBytes);

#else
			iResult = RTMP_ReadPacket(pstRtmp, pstRtmpPacket);
			if( iResult != TRUE )
			{
				printf("Error, [RTMPPublisher_CheckSendRecv], RTMP_ReadPacket result(%d)\r\n", iResult);
				return RTMPPUBLISHER_RETURN_ERROR_CONNECTION_STATUS;
			}
			if( ! RTMPPacket_IsReady(pstRtmpPacket) )
			{
				RTMP_ClientPacket(pstRtmp, pstRtmpPacket);
				RTMPPacket_Free(pstRtmpPacket);
			}
#endif
		}
		 else if( FD_ISSET( socket, &write_sockset) )
		 {
			result --;
			 printf("[RTMPPublisher_CheckSendRecv] socket writeable\r\n");
			return RTMPPUBLISHER_RETURN_SOCKET_WRITEABLE;
		 }
    }
	

	 return RTMPPUBLISHER_RETURN_SUCCESS;
}


// ucKeyframe: 1(I frame), 0(P/B frame)
int RTMPPublisher_WriteH264RawData( RTMP_HANDLE hRTMPHandle, const unsigned char *buf, int size, unsigned int uiTimeStamp, unsigned char ucKeyframe )
{
	int iResult;
	RTMP * pstRtmp = NULL;
	RTMP_PUBLISHER * pstRTMPPublisher = NULL;

	 if( hRTMPHandle == NULL )
	 {
		printf("[%s](%s:%d) hRTMPHandle[%p] == NULL \n",__func__, __FILE__, __LINE__, hRTMPHandle);
		return	RTMPPUBLISHER_RETURN_ERROR_INVALID_INPUT_ARGUMENT;
	 }
	
	pstRTMPPublisher = (RTMP_PUBLISHER *)hRTMPHandle;
	pstRtmp = pstRTMPPublisher->m_RP_pstRtmp;


	iResult = RTMP_WriteH264RawData_1( pstRtmp, buf, size, uiTimeStamp, ucKeyframe );
	if( iResult < 0 )
	{
		printf("[RTMPPublisher_WriteH264RawData] send fail\r\n");
		return RTMPPUBLISHER_RETURN_ERROR_SENDFAIL_RECONNECT;
	}
	else
	{
		return RTMPPUBLISHER_RETURN_SUCCESS;
	} 
}

int RTMPPublisher_WriteH264SPSPPSData( RTMP_HANDLE hRTMPHandle, const unsigned char *pucSPS, int iSPSLength, const unsigned char *pucPPS, int iPPSLength, unsigned int uiTimeStamp)
{

	int iResult;
	RTMP * pstRtmp = NULL;
	RTMP_PUBLISHER * pstRTMPPublisher = NULL;

	 if( hRTMPHandle == NULL )
	 {
		printf("[%s](%s:%d) hRTMPHandle[%p] == NULL \n",__func__, __FILE__, __LINE__, hRTMPHandle);
		return	RTMPPUBLISHER_RETURN_ERROR_INVALID_INPUT_ARGUMENT;
	 }
	
	pstRTMPPublisher = (RTMP_PUBLISHER *)hRTMPHandle;
	pstRtmp = pstRTMPPublisher->m_RP_pstRtmp;

	iResult = RTMP_WriteH264SPSPPSData( pstRtmp, pucSPS, iSPSLength, pucPPS, iPPSLength, uiTimeStamp);
	if( iResult < 0 )
	{
		printf("[RTMPPublisher_WriteH264SPSPPSData] send fail\r\n");
		return RTMPPUBLISHER_RETURN_ERROR_SENDFAIL_RECONNECT;
	}
	else
	{
		return RTMPPUBLISHER_RETURN_SUCCESS;
	} 
}

// usConfigFrame: 1(AAC Config data), 0(AAC data)
int RTMPPublisher_WriteAACRawData( RTMP_HANDLE hRTMPHandle, const unsigned char *buf, int size, unsigned int uiTimeStamp, unsigned char usConfigFrame  )
{
	int iResult;
	RTMP * pstRtmp = NULL;
	RTMP_PUBLISHER * pstRTMPPublisher = NULL;

	 if( hRTMPHandle == NULL )
	 {
		printf("[%s](%s:%d) hRTMPHandle[%p] == NULL \n",__func__, __FILE__, __LINE__, hRTMPHandle);
		return	RTMPPUBLISHER_RETURN_ERROR_INVALID_INPUT_ARGUMENT;
	 }
	
	pstRTMPPublisher = (RTMP_PUBLISHER *)hRTMPHandle;
	pstRtmp = pstRTMPPublisher->m_RP_pstRtmp;

	iResult = RTMP_WriteAACRawData( pstRtmp, buf, size, uiTimeStamp, usConfigFrame);
	if( iResult < 0 )
	{
		printf("[RTMPPublisher_WriteAACRawData] send fail\r\n");
		return RTMPPUBLISHER_RETURN_ERROR_SENDFAIL_RECONNECT;
	}
	else
	{
		return RTMPPUBLISHER_RETURN_SUCCESS;
	} 

}



