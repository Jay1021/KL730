#ifndef __MP4_PARSER_H__
#define __MP4_PARSER_H__
//-------------------------------------------------------------------------------------------------
#ifdef __cplusplus
extern "C" {
#endif
//-------------------------------------------------------------------------------------------------
#include "MP4_Utils.h"
#include "MP4_Types.h"
//-------------------------------------------------------------------------------------------------
#define TRACK_MAX		4
//-------------------------------------------------------------------------------------------------
#define SUCCESS			0
#define FAIL			(-1)
#define READ_FAIL		(-2)
#define MEM_FAIL		(-3)
//-------------------------------------------------------------------------------------------------
#define KEY_FLAG		(1 << 0)
#define REVERSE_FLAG	(1 << 1)
#define FOURCE1KEY_FLAG (1 << 2)
//-------------------------------------------------------------------------------------------------
#if 0
#define MSG		printf
#else
#define MSG(...)
#endif
//-------------------------------------------------------------------------------------------------
typedef struct
{
    UINT16	wFormatTag;
    UINT16	nChannels;
    UINT32	nSamplesPerSec;
    UINT32	nAvgBytesPerSec;
    UINT16	nBlockAlign;
    UINT16	wBitsPerSample;
    UINT16	cbSize;
} owave_format_ex_t;
//-------------------------------------------------------------------------------------------------
typedef struct
{
    UINT32 biSize;
    UINT32 biWidth;
    UINT32 biHeight;
    UINT16 biPlanes;
    UINT16 biBitCount;
    UINT32 biCompression;
    UINT32 biSizeImage;
    UINT32 biXPelsPerMeter;
    UINT32 biYPelsPerMeter;
    UINT32 biClrUsed;
    UINT32 biClrImportant;
} bitmap_info_t;
//-------------------------------------------------------------------------------------------------
typedef struct trak_info
{
    TKHD *tkhd;	//track
    MDHD *mdhd;	//media
    HDLR *hdlr;
    VMHD *vmhd;	//vid
    SMHD *smhd;	//aud

    // Sample description atom
    STSD stsd;	
    STSD_VID *stsd_vid;
    STSD_AUD *stsd_aud;

    // H26x SPS and PPS and AAC Configure Data
    STSD_AVCC *stsd_avcC; 
    STSD_HVCC *stsd_hvcC;
    UINT32 vps_size;
    UINT32 sps_size;
    UINT32 pps_size;
    UINT32 esds_size;
    UINT8 vps_data[128];
    UINT8 sps_data[128];
    UINT8 pps_data[128];
    UINT8 esds_data[256];

    // Time-to-sample atom
    STTS stts;
    UINT32 stts_offset;
    UINT32 stts_index;			// count form 0
    UINT32 stts_start_cnt;		// count form 0
    UINT32 stts_end_cnt;		// count form 0
    TIME_TO_SAMPLE curSTTS;

    // Sync sample atom, key frame
    STSS stss;
    UINT32 stss_offset;
    UINT32 stss_key_index;		// count form 0
    UINT32 stss_key_frame_low;	// count form 0
    UINT32 stss_key_frame_hi;	// count form 0

    // Sample size atom
    STSZ stsz;
    UINT32 stsz_offset;

    // Sample-to-chunk atom
    STSC stsc;
    UINT32 stsc_offset;
    SINT32 stsc_start_cnt;		// count form 0
    SINT32 stsc_end_cnt;		// count form 0
    SINT32 stsc_chunk_cnt;		// count from 0
    SAMPLE_TO_CHUNCK curSTSC;
    SAMPLE_TO_CHUNCK newSTSC;

    // Chunk offset atom
    STCO stco;
    UINT32 stco_offset;
    UINT64 stco_offset_64;

    // Codec Information
    bitmap_info_t    *pBitmap;
    owave_format_ex_t *pWave;
    UINT32 IsBigEndianPCM;
} trak_info_t;
//-------------------------------------------------------------------------------------------------
typedef struct
{
    UINT8 EncryptType;	// 0:AES 1:TDES 2:DES
    UINT8 EncryptMode;	// 0:EBC 1:CBC  2:CFB 3:OFB 4:CTR
    UINT8 AESKeySize;	// AES Key Size, 256/192/128 bit
    UINT8 IVKeySize;	// IVKey size, 16
    UINT8 AESKey[32];	// AES Key
    UINT8 IVKey[16];	// IV Key
} DataCryptoInfo;
//-------------------------------------------------------------------------------------------------
typedef struct mp4_info
{
    UINT32 vSampleCnt;	//target video sample
    UINT32 aSampleCnt;	//target audio sample
    UINT32 vTime;
    UINT32 aTime;

    UINT32 flag;
    float factor;
    UINT32 WI;
    UINT32 RI;
    UINT32 ring_size;
    UINT8 ring_buf[8192];

    MVHD *mvhd;
    UINT8 vtrackcnt;
    UINT8 atrackcnt;
    trak_info_t *vtrack;
    trak_info_t *atrack;
    trak_info_t *track[TRACK_MAX];

    UINT8 has_otus_type;
    UINT8 otus_type;

    UINT8 has_encrypt;
    DataCryptoInfo encrypt_info;
    UINT32 isCO64;
} mp4_info_t;
//-------------------------------------------------------------------------------------------------
typedef struct sample_info
{
    UINT32 Count;
	UINT32 Offset_32;
    UINT64 Offset_64;
    UINT32 Size;
    UINT32 DTime;
    UINT32 IsKey;
} sample_info_t;
//-------------------------------------------------------------------------------------------------
SINT32 mp4_parser_init(SINT32 fd, mp4_info_t *mp4, UINT32 *file_size);
void   mp4_parser_release(mp4_info_t *mp4);
void   mp4_reset_data(SINT32 fd, trak_info_t *track);
float  mp4_parser_get_audio_unit_factor(SINT32 fd, trak_info_t *track);
SINT32 mp4_parser_get_sample_offset(SINT32 fd, trak_info_t *track, UINT32 TargetSample, UINT32 IsCo64, sample_info_t *Sample);
SINT32 mp4_parser_get_sample_size(SINT32 fd, trak_info_t *track, UINT32 TargetSample, sample_info_t *Sample);
SINT32 mp4_parser_get_sample_time(SINT32 fd, trak_info_t *track, UINT32 TargetSample, sample_info_t *Sample);
SINT32 mp4_parser_get_sample_iskey(SINT32 fd, trak_info_t *track, UINT32 TargetSample, sample_info_t *Sample);
SINT32 mp4_parser_get_stream(int fd, trak_info_t *track, UINT32 TargetSample, UINT32 IsCo64, sample_info_t *Sample);
//-------------------------------------------------------------------------------------------------
#ifdef __cplusplus
}
#endif
//-------------------------------------------------------------------------------------------------
#endif
