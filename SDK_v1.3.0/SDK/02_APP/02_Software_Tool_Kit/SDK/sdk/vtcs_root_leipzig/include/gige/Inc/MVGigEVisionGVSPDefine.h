#ifndef __MV_GIGEVISION_GVSP_H__
#define __MV_GIGEVISION_GVSP_H__

#define GVSP_EI0_PACKET_SIZE        8           // GVSP 1.x, or GVSP 2.x basic head length with ei = 0
#define GVSP_EI1_PACKET_SIZE        20          // GVSP 2.x basic head length with ei = 1
#define GVSP_PACKET_ID_MAX			0xFFFFFFFF
#define GVSP_PACKET_ID_MAX_V1			0x00FFFFFF

// The type of GVSP packet
// For Standard Transmission Mode:
#define GVSP_PACKET_FMT_LEADER              GVSP_PACKET_FMT_LEADER_V1
#define GVSP_PACKET_FMT_TRAILER             GVSP_PACKET_FMT_TRAILER_V1
#define GVSP_PACKET_FMT_PAYLOAD_GENERIC     GVSP_PACKET_FMT_PAYLOAD_GENERIC_V1
#define GVSP_PACKET_FMT_PAYLOAD_H264        0x05
#define GVSP_PACKET_FMT_PAYLOAD_IMAGE       0x06
// For All-in Transmission Mode:
#define GVSP_PACKET_FMT_ALL_IN              GVSP_PACKET_FMT_ALL_IN_V1

/////////////////////////////////////////////////////GVSP v1.x Define ////////////////////////////////////////////
/////////////////////////////////////// GVSP v1.x common packet header define ////////////////////////////////////

/*                                All GVSP packets share the same basic header.
 *  0 bit                    7|8                      15|16                     23|24                     31|
 *  +------------+------------+------------+------------+------------+------------+------------+------------+
 *  |                      status                       |                      block_id                     |
 *  ---------------------------------------------------------------------------------------------------------
 *  |        packet_fmt       |                                    packet_id                                |
 *  ---------------------------------------------------------------------------------------------------------
 *  |                                           ......                                                      |
 *  +------------+------------+------------+------------+------------+------------+------------+------------+
 */
typedef struct _GVSP_PACKET_HEADER_V1_
{
	unsigned short  status;                     // 16bits status
	unsigned short  block_id;                   // 16bits

	union
	{
		struct
		{
			unsigned int    packet_fmt:8;               // 8bits, packet format
			unsigned int    packet_id:24;               // 24bits
		};
		unsigned int    packet_fmt_id;
	};
} GVSP_PACKET_HEADER_V1;


// The type of GVSP packet
// For Standard Transmission Mode:
#define GVSP_PACKET_FMT_LEADER_V1              0x01
#define GVSP_PACKET_FMT_TRAILER_V1             0x02
#define GVSP_PACKET_FMT_PAYLOAD_GENERIC_V1     0x03
// For All-in Transmission Mode:
#define GVSP_PACKET_FMT_ALL_IN_V1              0x04

//////////////////////////// Data Leader define ////////////////////////////

// additional info for Image Data Leader Packet
typedef struct _GVSP_IMAGE_DATA_LEADER_V1_
{
	unsigned short  reserved;           // filled with 0
	unsigned short  payload_type;       // 0x0001
	unsigned int    timestamp_high;
	unsigned int    timestamp_low;
	unsigned int    pixel_format;
	unsigned int    size_x;
	unsigned int    size_y;
	unsigned int    offset_x;
	unsigned int    offset_y;
	unsigned short  padding_x;
	unsigned short  padding_y;
} GVSP_IMAGE_DATA_LEADER_V1;

//////////////////////////// Data Payload define ////////////////////////////


//////////////////////////// Data Trailer define ////////////////////////////

// additional info for Image Data Trailer Packet
typedef struct _GVSP_IMAGE_DATA_TRAILER_V1_
{
	unsigned short  reserved;           // filled with 0
	unsigned short  payload_type;       // 0x0001
	unsigned int    size_y;             // 32bit
} GVSP_IMAGE_DATA_TRAILER_V1;



/////////////////////////////////////////////////////GVSP v2.x Define ////////////////////////////////////////////
/////////////////////////////////////// GVSP v2.x common packet header define ////////////////////////////////////

/*                                All GVSP packets share the same basic header.
 *  0 bit                    7|8                      15|16                     23|24                     31|
 *  +------------+------------+------------+------------+------------+------------+------------+------------+
 *  |                      status                       |                   block_id / flag                 |
 *  ---------------------------------------------------------------------------------------------------------
 *  |EI|reserved | packet_fmt |                               packet_id / reserved                          |
 *  ---------------------------------------------------------------------------------------------------------
 *  |                                           block_id64 (high part)                                      |
 *  ---------------------------------------------------------------------------------------------------------
 *  |                                           block_id64 (low part)                                       |
 *  ---------------------------------------------------------------------------------------------------------
 *  |                                           packet_id32                                                 |
 *  ---------------------------------------------------------------------------------------------------------
 *  |                                           ......                                                      |
 *  +------------+------------+------------+------------+------------+------------+------------+------------+
 */
typedef struct _GVSP_PACKET_HEADER_
{
	unsigned short  status;                     // 16bits

	/*
	 * The meaning of flag field is defined by ei. ei = 0 -> block_id, ei = 1 -> flag
	 * 1. If block_id, block_id = 9 means test packet
	 * 2. If flag,
	 *		bit 0 to 7 : device specific
	 *		bit 8 to 12 : Reserved, filled with 0.
	 *		bit 13 : GEV_FLAG_RESEND_RANGE_ERROR
	 *		bit 14 : GEV_FLAG_PREVIOUS_BLOCK_DROPPED
	 *		bit 15 : GEV_FLAG_PACKET_RESEND
	 */
	unsigned short  flag;                       // 16bits

	//unsigned char   ei;                         // 1bit
	//unsigned char   packet_format;              // 4bits, 参考 GVSP的包类型定义
	union {
		struct
		{
			struct
			{
				/* Reverse the declared order (orignial : ei , reserved, packet_fmt) in order to implement little-endiain to big-endian.
				*/
				unsigned char   packet_fmt:4;	// 4 bits, packet format
				unsigned char   reserved:3;
				unsigned char   ei:1;			// 1bit
				/*
				 * ei = 0 -> block_id,  represent block_id is using 16bits length, packet_id is using 24bits length; no expansion.
				 * ei = 1 -> flag,  represent block_id is using 64bits length,  packet_id is using 32bits length with expansion.
				 */
			} ei_packetfmt;

			unsigned int   reserved_2:24;
		};
		unsigned int    packet_fmt_id;
	};

	// Below declation is only available if ei = 1
	unsigned int    block_id_high;              // 32bits
	unsigned int    block_id_low;               // 32bits
	unsigned int    packet_id;                  // 32bits

} GVSP_PACKET_HEADER;

typedef struct _GVSP_PACKET_HEADER_ERROR_HANDLE_EXTEND
{
	unsigned int    	last_packet_id;		// 32bits
	unsigned short	reserved;			// 16bits

	union
	{
		struct
		{
			unsigned short	HO_shift:4;		// 4bits
			unsigned short	hold_off:12;		// 12bits
		};
		unsigned short	packet_holdoff_time;
	};

} GVSP_PACKET_ERROR_HANDLE_EXTEND;

// additional info for Image Data Leader Packet
typedef struct _GVSP_IMAGE_DATA_LEADER_
{
	struct
	{
		unsigned char   id:4;
		unsigned char   count:4;
	}field;

	unsigned char   reserved;           // filled with 0
	unsigned short  payload_type;       // 0x0001 or 0x4001
	unsigned int    timestamp_high;
	unsigned int    timestamp_low;
	unsigned int    pixel_format;
	unsigned int    size_x;
	unsigned int    size_y;
	unsigned int    offset_x;
	unsigned int    offset_y;
	unsigned short  padding_x;
	unsigned short  padding_y;
} GVSP_IMAGE_DATA_LEADER;

//////////////////////////// Data Trailer define ////////////////////////////

// additional info for Image Data Trailer Packet
typedef struct _GVSP_IMAGE_DATA_TRAILER_
{
	unsigned short  reserved;           // filled with 0
	unsigned short  payload_type;       // 0x0001
	unsigned int    size_y;             // 32bit
} GVSP_IMAGE_DATA_TRAILER;



////////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////Unused GVSP Define /////////////////////////////////////////////

#if 0

#ifndef GVSP_COMMON

#define GVSP_COMMON         unsigned short status;  \
	union                                           \
	{                                               \
		unsigned short      block_id;               \
		unsigned short      flag;                   \
	};                                              \
	unsigned  char      EIAndPF;                    \
	unsigned  char      packetid[3];                \
	unsigned int        block_id64High;             \
	unsigned int        block_id64Low;              \
	unsigned int        packet_id32;                \

#endif
// GVSP HEAD 2.0 standard
#ifndef TAG_GVSP_HEAD
#define TAG_GVSP_HEAD
typedef struct tagGVSP_Head
{
	GVSP_COMMON

} GVSPHEAD;
#endif

/////////////////////Data Leader define ///////////////////////////////////

// Image Data Leader Define

#ifndef TAG_GVSP_IMAGE_DATA_LEADER
#define TAG_GVSP_IMAGE_DATA_LEADER
typedef struct tagGVSPImageDataLeader
{
	unsigned char   field_id_count;
	unsigned char   reserved;
	unsigned short  payload_type; // 0x0001 or 0x4001
	unsigned int    timestampHigh;
	unsigned int    timestampLow;
	unsigned int    pixel_format;
	unsigned int    size_x;
	unsigned int    size_y;
	unsigned int    offset_x;
	unsigned int    offset_y;
	unsigned short  padding_x;
	unsigned short  padding_y;
} GVSPIMAGEDATALEADER;
#endif

#ifndef TAG_GVSP_IMAGE_DATA_TRAILER
#define TAG_GVSP_IMAGE_DATA_TRAILER
typedef struct tagImageDataTrailer
{
	unsigned short  reserved;
	unsigned short  payload_type; // 0x0001 or 0x4001
	unsigned int    size_y;
} GVSPIMAGEDATATRAILER;
#endif

//#endif  // MV_GIGEVISION_MAJOR_VERSION == 2

///////////////////////////////////////////////////////////////////////////

// GVSP packet format
#define MV_DATA_LEADER_FORMAT           0x1
#define MV_DATA_TRAILER_FORMAT          0x2
#define MV_DATA_PAYLOAD_FORMAT_GD       0x3
#define MV_ALL_IN_FORMAT                0x4
#define MV_DATA_PAYLOAD_FORMAT_264      0x5
#define MV_DATA_PAYLOAD_FORMAT_MI       0x6

// payload type
#define MV_PAYLOAD_IMAGE                0x0001
#define MV_PAYLOAD_IMAGE_EX             0x4001
#define MV_PAYLOAD_RAWDATA              0x0002
#define MV_PAYLOAD_RAWDATA_EX           0x4002
#define MV_PAYLOAD_FILE                 0x0003
#define MV_PAYLOAD_FILE_EX              0x4003
#define MV_PAYLOAD_CHUNKDATA            0x0004
#define MV_PAYLOAD_CHUNKDATA_EX         0x0005
#define MV_PAYLOAD_JPEG                 0x0006
#define MV_PAYLOAD_JPEG_EX              0x4006
#define MV_PAYLOAD_JPEG2000             0x0007
#define MV_PAYLOAD_JPEG2000_EX          0x4007
#define MV_PAYLOAD_H264                 0x0008
#define MV_PAYLOAD_H264_EX              0x4008
#define MV_PAYLOAD_MULTIZONEIMAGE       0x0009
#define MV_PAYLOAD_MULTIZONEIMAGE_EX    0x0009
#define MV_PAYLOAD_DEVICESPECIFIC       0x8000  // >= 0x8000都是这个宏
#endif /* if 0 */

#endif /* __MV_GIGEVISION_GVSP_H__ */
