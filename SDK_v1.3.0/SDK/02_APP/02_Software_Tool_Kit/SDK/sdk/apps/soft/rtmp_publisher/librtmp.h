#ifndef __LIBRTMP_H__
#define __LIBRTMP_H__


#ifdef __cplusplus
extern "C"
{
#endif


#define RTMP_HANDLE	void *

#define RTMPPUBLISHER_RETURN_SOCKET_WRITEABLE		1
#define RTMPPUBLISHER_RETURN_SOCKET_TIMEOUT		2


#define RTMPPUBLISHER_RETURN_SUCCESS				0
#define RTMPPUBLISHER_RETURN_ERROR_INVALID_INPUT_ARGUMENT	-1
#define RTMPPUBLISHER_RETURN_ERROR_MEMORY_ISSUE			-2

#define RTMPPUBLISHER_RETURN_ERROR_CONNECTION_STATUS		-100
#define RTMPPUBLISHER_RETURN_ERROR_SENDFAIL_RECONNECT		-101



// if iTimeoutInMinSeconds value < 0, blocking mode
// if iTimeoutInMinSeconds value = 0, check current status 
// if iTimeoutInMinSeconds value > 0, timeout value


// RTMPPUBLISHER_RETURN_ERROR_CONNECTION_STATUS : socket read error
// RTMPPUBLISHER_RETURN_SOCKET_WRITEABLE : socket can send modia
// RTMPPUBLISHER_RETURN_SOCKET_TIMEOUT : socket timeout
int RTMPPublisher_CheckSendRecv( RTMP_HANDLE hRTMPHandle, int iSelectWritesocket, int iTimeoutInMinSeconds);

int RTMPPublisher_Create( char * pcURI, RTMP_HANDLE * out_phRTMPHandle );

int RTMPPublisher_Close(  RTMP_HANDLE hRTMPHandle );


// ucKeyframe: 1(I frame), 0(P/B frame)
#define RTMPPUBLISHER_H264_KEYFRAME				1
#define RTMPPUBLISHER_H264_NON_KEYFRAME			0
int RTMPPublisher_WriteH264RawData( RTMP_HANDLE hRTMPHandle, const unsigned char *buf, int size, unsigned int uiTimeStamp, unsigned char ucKeyframe );

int RTMPPublisher_WriteH264SPSPPSData( RTMP_HANDLE hRTMPHandle, const unsigned char *pcSPS, int iSPSLength, const unsigned char *pcPPS, int iPPSLength, unsigned int uiTimeStamp);

// usConfigFrame: 1(AAC Config data), 0(AAC data)
#define RTMPPUBLISHER_AAC_CONFIG_INFO	1
#define RTMPPUBLISHER_AAC_DATA			0
int RTMPPublisher_WriteAACRawData( RTMP_HANDLE hRTMPHandle, const unsigned char *buf, int size, unsigned int uiTimeStamp, unsigned char usConfigFrame  );

#ifdef __cplusplus
};
#endif

#endif // __LIBRTMP_H__





