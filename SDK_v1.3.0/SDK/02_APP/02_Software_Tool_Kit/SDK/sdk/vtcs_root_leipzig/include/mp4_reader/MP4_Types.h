#ifndef __MP4_TYPES_H__
#define __MP4_TYPES_H__
//-------------------------------------------------------------------------------------------------
#ifdef __cplusplus
extern "C" {
#endif
//-------------------------------------------------------------------------------------------------
#include "MP4_Utils.h"
#include <stdint.h>
//-------------------------------------------------------------------------------------------------
/** @brief UINT64 is a 64 bits unsigned integer */
typedef unsigned long long UINT64;
/** @brief SINT64 is a 64 bits signed integer */
typedef signed long long   SINT64;
/** @brief UINT32 is a 32 bits unsigned integer */
typedef unsigned int       UINT32;
/** @brief SINT32 is a 32 bits signed integer */
typedef signed int         SINT32;
/** @brief UINT16 is a 16 bits unsigned integer */
typedef unsigned short     UINT16;
/** @brief SINT16 is a 16 bits signed integer */
typedef signed short       SINT16;
/** @brief UINT8 is a 8 bits unsigned integer */
typedef unsigned char      UINT8;
/** @brief SINT8 is a 8 bits signed integer */
typedef signed char        SINT8;
//-------------------------------------------------------------------------------------------------
// wave format
#define WAVE_FORMAT_PCM				(0x0001)
#define WAVE_FORMAT_MULAW			(0x0007)
#define WAVE_FORMAT_ALAW			(0x0006)
#define WAVE_FORMAT_ADPCM			(0x0002)
#define WAVE_FORMAT_DVI_ADPCM		(0x0011)
#define WAVE_FORMAT_MPEGLAYER3		(0x0055)
#define WAVE_FORMAT_NEC_AAC			(0x00B0)
#define WAVE_FORMAT_MPEG_ADTS_AAC	(0x1600)
//-------------------------------------------------------------------------------------------------
// fourcc
#define _moov	MAKEFOURCC('m','o','o','v')
#define _mdat	MAKEFOURCC('m','d','a','t')
#define _mvhd	MAKEFOURCC('m','v','h','d')
#define _trak	MAKEFOURCC('t','r','a','k')
#define _iods	MAKEFOURCC('i','o','d','s')
#define _tkhd	MAKEFOURCC('t','k','h','d')
#define _tref	MAKEFOURCC('t','r','e','f')
#define _rtng	MAKEFOURCC('r','t','n','g')
#define _uuid	MAKEFOURCC('u','u','i','d')
#define _mdia	MAKEFOURCC('m','d','i','a')
#define _mdhd	MAKEFOURCC('m','d','h','d')
#define _hdlr	MAKEFOURCC('h','d','l','r')
#define _minf	MAKEFOURCC('m','i','n','f')
#define _smhd	MAKEFOURCC('s','m','h','d')
#define _vmhd	MAKEFOURCC('v','m','h','d')
#define _hmhd	MAKEFOURCC('h','m','h','d')
#define _nmhd	MAKEFOURCC('n','m','h','d')
#define _dinf	MAKEFOURCC('d','i','n','f')
#define _dref	MAKEFOURCC('d','r','e','f')
#define _stbl	MAKEFOURCC('s','t','b','l')
#define _stsd	MAKEFOURCC('s','t','s','d')
#define _stts	MAKEFOURCC('s','t','t','s')
#define _stss	MAKEFOURCC('s','t','s','s')
#define _stsc	MAKEFOURCC('s','t','s','c')
#define _stsz	MAKEFOURCC('s','t','s','z')
#define _meta	MAKEFOURCC('m','e','t','a')
#define _udta	MAKEFOURCC('u','d','t','a')
#define _hnti	MAKEFOURCC('h','n','t','i')
#define _sdp	MAKEFOURCC('s','d','p',' ')
#define _rtp	MAKEFOURCC('r','t','p',' ')
#define _stco	MAKEFOURCC('s','t','c','o')
#define _co64	MAKEFOURCC('c','o','6','4')
#define _ftyp	MAKEFOURCC('f','t','y','p')
#define _free	MAKEFOURCC('f','r','e','e')

#define _vide	MAKEFOURCC('v','i','d','e')
#define _soun	MAKEFOURCC('s','o','u','n')

#define _NONE	MAKEFOURCC('N','O','N','E')
#define _raw	MAKEFOURCC('r','a','w',' ')
#define _twos	MAKEFOURCC('t','w','o','s')
#define _sowt	MAKEFOURCC('s','o','w','t')
#define _MAC3	MAKEFOURCC('M','A','C','3')
#define _MAC6	MAKEFOURCC('M','A','C','6')
#define _ima4	MAKEFOURCC('i','m','a','4')
#define _fl32	MAKEFOURCC('f','l','3','2')
#define _fl64	MAKEFOURCC('f','l','6','4')
#define _in24	MAKEFOURCC('i','n','2','4')
#define _ulaw	MAKEFOURCC('u','l','a','w')
#define _alaw	MAKEFOURCC('a','l','a','w')
#define _dvca	MAKEFOURCC('d','v','c','a')
#define _QMDC	MAKEFOURCC('Q','M','D','C')
#define _Qclp	MAKEFOURCC('Q','c','l','p')
#define _mp3	MAKEFOURCC('.','m','p','3')
#define _mp4a	MAKEFOURCC('m','p','4','a')

#define _cvid	MAKEFOURCC('c','v','i','d')
#define _jpeg	MAKEFOURCC('j','p','e','g')
#define _smc 	MAKEFOURCC('s','m','c',' ')
#define _rle 	MAKEFOURCC('r','l','e',' ')
#define _rpza	MAKEFOURCC('r','p','z','a')
#define _kpcd	MAKEFOURCC('k','p','c','d')
#define _png 	MAKEFOURCC('p','n','g',' ')
#define _mjpa	MAKEFOURCC('m','j','p','a')
#define _mjpb	MAKEFOURCC('m','j','p','b')
#define _SVQ1	MAKEFOURCC('S','V','Q','1')
#define _SVQ3	MAKEFOURCC('S','V','Q','3')
#define _mp4v	MAKEFOURCC('m','p','4','v')
#define _dvc 	MAKEFOURCC('d','v','c',' ')
#define _dvcp	MAKEFOURCC('d','v','c','p')
#define _gif 	MAKEFOURCC('g','i','f',' ')
#define _h263	MAKEFOURCC('h','2','6','3')
#define _s263	MAKEFOURCC('s','2','6','3')
#define _d263	MAKEFOURCC('d','2','6','3')
#define _tiff	MAKEFOURCC('t','i','f','f')
#define _raw    MAKEFOURCC('r','a','w',' ')
#define _2vuy   MAKEFOURCC('2','v','u','y')
#define _yuv2   MAKEFOURCC('y','u','v','2')
#define _v308   MAKEFOURCC('v','3','0','8')
#define _v408   MAKEFOURCC('v','4','0','8')
#define _v216   MAKEFOURCC('v','2','1','6')
#define _v410   MAKEFOURCC('v','4','1','0')
#define _v210   MAKEFOURCC('v','2','1','0')
#define _avc1	MAKEFOURCC('a','v','c','1')
#define _hev1	MAKEFOURCC('h','e','v','1')

#define _wave	MAKEFOURCC('w','a','v','e')
#define _frma	MAKEFOURCC('f','r','m','a')
#define _esds	MAKEFOURCC('e','s','d','s')

#define _avcC	MAKEFOURCC('a','v','c','C')
#define _hvcC	MAKEFOURCC('h','v','c','C')

#define _edts	MAKEFOURCC('e','d','t','s')
#define _skip	MAKEFOURCC('s','k','i','p')
#define _wide	MAKEFOURCC('w','i','d','e')
#define _pnot	MAKEFOURCC('p','n','o','t')

#define _tapt	MAKEFOURCC('t','a','p','t')
#define _iods	MAKEFOURCC('i','o','d','s')
#define _PICT	MAKEFOURCC('P','I','C','T')
#define _ctts	MAKEFOURCC('c','t','t','s')

#define _btrt	MAKEFOURCC('b','t','r','t')

#define _otus	MAKEFOURCC('o','t','u','s')
#define _cryp	MAKEFOURCC('c','r','y','p')

#define _ESDescrTag				0x03
#define _ESDecConfigDescrTag	0x04
#define _ESDecSpecificDescrTag	0x05
#define _ESSLDDescrTypeTag		0x06
//-------------------------------------------------------------------------------------------------
typedef union
{
    UINT32 v;
    SINT8 s[4];
} FOURCC;
//-------------------------------------------------------------------------------------------------
typedef struct
{
    UINT32 len;
    FOURCC type;
} ATOM_HDR;
//-------------------------------------------------------------------------------------------------
typedef struct
{
    FOURCC  Major_Brand;
    FOURCC  Minor_Version;
} FTYP;
//-------------------------------------------------------------------------------------------------
typedef struct
{
    UINT32  ver_flag;			// Version // Flags
    UINT32  Creation_time;		// Creation time
    UINT32  Modification_time;	// Modification time
    UINT32  Time_scale;			// Time scale
    UINT32  Duration;			// Duration
    UINT32  Preferred_rate;		// Preferred rate
    UINT16  Preferred_volume;	// Preferred volume
    SINT8   Reserved[10];		// Reserved
    UINT32  Matrix_structure[9];// Matrix structure
    UINT32  Preview_time;		// Preview time
    UINT32  Preview_duration;	// Preview duration
    UINT32  Poster_time;		// Poster time
    UINT32  Selection_time;		// Selection time
    UINT32  Selection_duration;	// Selection duration
    UINT32  Current_time;		// Current time
    UINT32  Next_track_ID;		// Next track ID
} MVHD;
//-------------------------------------------------------------------------------------------------
typedef struct
{
    UINT32  ver_flag;           // Version // Flags
    UINT32  Creation_time;      // Creation time
    UINT32  Modification_time;  // Modification time
    UINT32  Track_ID;           // Track ID
    UINT32  Reserved;           // Reserved
    UINT32  Duration;           // Duration
    UINT32  Reserved2[2];       // Reserved
    UINT16  Layer;              // Layer
    UINT16  Alternate_group;    // Alternate group
    UINT16  Volume;             // Volume
    UINT16  Reserved3;          // Reserved
    UINT32  Matrix_structure[9];// Matrix structure
    UINT32  Track_width;        // Track width
    UINT32  Track_height;       // Track height
} TKHD;
//-------------------------------------------------------------------------------------------------
typedef struct
{
    UINT32  ver_flag;
    UINT32  Creation_time;
    UINT32  Modification_time;
    UINT32  Time_scale;
    UINT32  Duration;
    UINT16  Language;
    UINT16  Quality;
} MDHD;
//-------------------------------------------------------------------------------------------------
typedef struct
{
    UINT32	ver_flag;
    FOURCC  Component_type;
    FOURCC  Component_subtype;
    UINT32	Component_manufacturer;
    UINT32	Component_flags;
    UINT32	Component_flags_mask;
} HDLR;
//-------------------------------------------------------------------------------------------------
typedef struct
{
    UINT32  ver_flag;
    UINT16  Graphics_mode;
    UINT16  Opcolor[3];
} VMHD;
//-------------------------------------------------------------------------------------------------
typedef struct
{
    UINT32  ver_flag;
    UINT16  Balance;
    UINT16  Reserved;
} SMHD;
//-------------------------------------------------------------------------------------------------
typedef struct
{
    UINT32  ver_flag;
    UINT32  Number_of_entries;
} STSD; // Sample Description Atoms
//-------------------------------------------------------------------------------------------------
typedef struct
{
    UINT32  ver_flag;
    UINT32  Number_of_entries;

    UINT16 	Version;
    UINT16	ReversionLv;
    UINT32	Vendor;
    UINT32	TemporalQuality;
    UINT32	SpatialQuality;
    UINT16	Width;
    UINT16	Height;

#if 0
    UINT16	HResolution; //32-bit fixed_point: 16:16; default is 72 dpi
    UINT16	VResolution; //32-bit fixed_point: 16:16; default is 72 dpi
#else
    UINT32	HResolution; //32-bit fixed_point: 16:16; default is 72 dpi
    UINT32	VResolution; //32-bit fixed_point: 16:16; default is 72 dpi
#endif

    UINT32	DataSize;
    UINT16	FrmaeCount;
    UINT8	acCompressorName[32];
    UINT16	Depth; // per pixel using 12 bits --->how come mp4v2 uses 24bits????
    SINT16	ColorTableID; // default is -1
} __attribute__((packed)) STSD_VID;
//-------------------------------------------------------------------------------------------------
typedef struct
{
    UINT32  ver_flag;
    UINT32  Number_of_entries;

    UINT16 	Version;
    UINT16	ReversionLv;
    UINT32	Vendor;
    UINT32	TemporalQuality;
    UINT32	SpatialQuality;
    //UINT16  DataIndex;
    UINT16	Width;
    UINT16	Height;

#if 0
    UINT16	HResolution; //32-bit fixed_point: 16:16; default is 72 dpi
    UINT16	VResolution; //32-bit fixed_point: 16:16; default is 72 dpi
#else
    UINT32	HResolution; //32-bit fixed_point: 16:16; default is 72 dpi
    UINT32	VResolution; //32-bit fixed_point: 16:16; default is 72 dpi
#endif

    UINT32	DataSize;
    UINT16	FrmaeCount;
    UINT8	acCompressorName[32];
    UINT16	Depth; // per pixel using 12 bits --->how come mp4v2 uses 24bits????
    SINT16	ColorTableID; // default is -1
} __attribute__((packed)) STSD_VID_265;
//-------------------------------------------------------------------------------------------------
typedef struct
{
    UINT32  ver_flag;
    UINT32  Number_of_entries;

    UINT16 	Version;
    UINT16	ReversionLv;
    UINT32	Vendor;
    UINT16	NumofChannals;
    UINT16	SampleSize;
    UINT16	CompressionID;
    UINT16	PacketSize;
    UINT16	Samplerate;//32-bit fixed_point: 16:16;
    UINT16	Reserved;
} __attribute__((packed)) STSD_AUD;
//-------------------------------------------------------------------------------------------------
typedef struct
{
    UINT32 header_size;
    FOURCC type;
    UINT8  version;
    UINT8  AVCProfile_Indicate;
    UINT8  AVCProfile_Compatibility;
    UINT8  AVC_Level;
    UINT16 NAL;
    UINT8  SPS_PPS_Data[256]; // sps_size(2byte)+sps_data+pps_number(1byte)+pps_size(2byte)+pps_data
} STSD_AVCC;
//-------------------------------------------------------------------------------------------------
typedef struct
{
    UINT32 header_size;
    FOURCC type;
    UINT16 NAL;
    UINT8  VPS_SPS_PPS_Data[256]; // sps_size(2byte)+sps_data+pps_number(1byte)+pps_size(2byte)+pps_data
} STSD_HVCC;
//-------------------------------------------------------------------------------------------------
typedef struct
{
    UINT32  ver_flag;
    UINT32  Number_of_entries;
} STTS;
//-------------------------------------------------------------------------------------------------
typedef struct
{
    UINT32  ver_flag;
    UINT32  Number_of_entries;
} STSS;
//-------------------------------------------------------------------------------------------------
typedef struct
{
    UINT32  ver_flag;
    UINT32  Number_of_entries;
} STSC;
//-------------------------------------------------------------------------------------------------
// When stsz.Sample_size = 0, has Number_of_entries of size table. Get sample size by sample size table.
// When stsz.Sample_size != 0, doesn't have sample size table, sample size = stsc.Samples_per_chunk * stsz.Sample_size
// And stsc will be 1, get the sample offset by stco offset. 
//-------------------------------------------------------------------------------------------------
typedef struct
{
    UINT32  ver_flag;
    UINT32  Sample_size;
    UINT32  Number_of_entries;
} STSZ;
//-------------------------------------------------------------------------------------------------
typedef struct
{
    UINT32  ver_flag;
    UINT32  Number_of_entries;
} STCO;
//-------------------------------------------------------------------------------------------------
typedef struct
{
    UINT32  ver_flag;
} ESDS;
//-------------------------------------------------------------------------------------------------
typedef struct
{
    UINT8  Tag_size;
    UINT16 ES_ID;
    UINT8  Stream_dependence_flag:1;
    UINT8  URL_flag:1;
    UINT8  OCR_stream_flag:1;
    UINT8  Stream_priority:5;
//	UINT16   dependsOn_ES_ID; 		//if (Stream_dependence_flag)
//	UINT8    URLlength;       		//if (URL_flag)
//	UINT8    URLstring[URLlength];	//if (URL_flag)
} __attribute__((packed)) ESDS_DescrTag;
//-------------------------------------------------------------------------------------------------
typedef struct
{
    UINT8  Tag_size;
    UINT8  Object_type_indication;
    UINT8  Stream_type:6;
    UINT8  Up_stream:1;
    UINT8  Reserved:1;
    UINT8  Buffer_size[3];
    UINT32 Max_bitrate;
    UINT32 Min_bitrate;
} __attribute__((packed)) ESDS_DecConfigDescrTag;
//-------------------------------------------------------------------------------------------------
typedef struct
{
    UINT8  Tag_size;
//	UINT16 Audio_object_type:5;
//	UINT16 Sampling_freq_index:4;
//	UINT16 Channel_configuration:4;
//	UINT16 Reserved:3;
} __attribute__((packed)) ESDS_DecSpecificDescrTag;
//-------------------------------------------------------------------------------------------------
typedef struct
{
    UINT32 Sample_count;	// number of sample
    UINT32 Sample_duration;	// time-unit per sample
} TIME_TO_SAMPLE;
//-------------------------------------------------------------------------------------------------
typedef struct
{
    UINT32 First_chunk;
    UINT32 Samples_per_chunk;
    UINT32 Sample_description_ID;
} SAMPLE_TO_CHUNCK;
//-------------------------------------------------------------------------------------------------
#ifdef __cplusplus
}
#endif
//-------------------------------------------------------------------------------------------------
#endif
