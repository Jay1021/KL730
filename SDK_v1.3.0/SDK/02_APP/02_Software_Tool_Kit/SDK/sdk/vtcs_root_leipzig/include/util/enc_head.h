#ifndef ENC_HEAD_H
#define ENC_HEAD_H

/*
 * A structure for H.264 streaming header
 */
typedef struct
{
	//! FourCC of config
	unsigned int dwConfFourCC;

	//! streaming header total size
	unsigned int dwTotalSize;

	//! FourCC of H264
	unsigned int dwH264FourCC;

	//! Encode width
	unsigned int dwEncWidth;

	//! Encode height
	unsigned int dwEncHeight;

	//! SVC flag
	unsigned int bIsSvc;

	//! SPS data size
	unsigned int dwSpsSize;

	//! PPS data size
	unsigned int dwPpsSize;

	//! SPS data
	unsigned char abySpsData[128];

	//! PPS data
	unsigned char abyPpsData[128];
} VMF_VENC_H264_STREAM_HDR;


/*
 * A structure for H.265 streaming header
 */
typedef struct
{
	//! FourCC of config
	unsigned int dwConfFourCC;

	//! Streaming header total size
	unsigned int dwTotalSize;

	//! FourCC of H265
	unsigned int dwH265FourCC;

	//! Encode width
	unsigned int dwEncWidth;

	//! Encode height
	unsigned int dwEncHeight;

	//! SVC flag
	unsigned int bIsSvc;

	//! VPS data size
	unsigned int dwVpsSize;

	//! SPS data size
	unsigned int dwSpsSize;

	//! PPS data size
	unsigned int dwPpsSize;

	//! VPS data
	unsigned char abyVpsData[128];

	//! SPS data
	unsigned char abySpsData[128];

	//! PPS data
	unsigned char abyPpsData[128];
} VMF_VENC_H265_STREAM_HDR;

/*
 * A structure for video streaming buffer header
 */
typedef struct
{
	//! FourCC of CONF
	unsigned int dwFourCC;

	//! Frame timestamp in seconds
	unsigned int dwFrameSec;

	//! Frame timestamp in usecond
	unsigned int dwFrameUSec;

	//! Encoded data size in bytes
	unsigned int dwDataBytes;

	//! Sequence number of encoded frames
	unsigned int dwSeqNum;

	//! Is key frame or not
	unsigned int bIsKeyFrame;
} VMF_VENC_STREAM_DATA_HDR;

/*
 * A structure for MJPG streaming header
 */
typedef struct
{
	//! FourCC of CONF
	unsigned int dwConfFourCC;

	//! Encoded data size
	unsigned int dwDataBytes;

	//! FourCC of MJPG
	unsigned int dwMjpgFourCC;

	//! Encode width
	unsigned int dwEncWidth;

	//! Encode height
	unsigned int dwEncHeight;
} VMF_VENC_MJPG_STREAM_HDR;


/*
 * A structure for nal info
 */
typedef struct
{
  	//! NAL size
	unsigned int dwNalSize;

	//! NAL data address
	unsigned char* pbNalData;
} VMF_VENC_NAL_INFO;


/*
 * A structure for video streaming nal total info
 */
typedef struct
{
	//! NAL totoal number
	unsigned int dwNalTotalNumber;

	//! NAL element array
	VMF_VENC_NAL_INFO atNalElemnet[5];
} VMF_VENC_STREAM_NALS;


#endif
