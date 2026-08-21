#ifndef __AVI_PARSER_H__
#define __AVI_PARSER_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "AVI_Types.h"
#include <string.h>

#define KEY_FLAG		(1 << 0)
#define REVERSE_FLAG	(1 << 1)
#define FOURCE1KEY_FLAG	(1 << 2)

#if 0
#define MSG		printf
#else
#define MSG(...)
#endif

typedef struct
{
	list_header_t strl_list_header;
	avi_stream_header_t avi_stream_header;
	bitmap_info_header_t *bitmap_info_header;
	wave_format_ex_t *wave_format_ex;
	/* We do not handle or store the strd and strn etc. */
} strl_t;

typedef struct
{
	strl_t *array;
	strl_t *vstrl;
	strl_t *astrl;
	size_t size;
} strl_array;

typedef struct avi_headers_info_struct
{
	riff_header_t riff_header;
	list_header_t hdrl_list_header;
	avi_main_header_t avi_main_header;
	strl_array strl;
	list_header_t movi_list_header;
	long movi_first_chunk_offset;
	DWORD movi_vidOffset;		// current video read movi file offset
	DWORD movi_audOffset;		// current audio read movi file offset
	chunk_header_t idx1_header;
	long idx1_first_entry_offset;
	DWORD idx1_vidOffset;		// current video read idx1 file offset
	DWORD idx1_audOffset;		// current audio read idx1 file offset
	DWORD vSampleCnt;			// video sample cnt
	DWORD aSampleCnt;			// audio sample cnt
	DWORD vTime;				// video time
	DWORD aTime;				// audio time

	DWORD Flag;					// key frame flag, reverse play flag
	SDWORD WI;					// ring buffer write index
	SDWORD RI;					// ring buffer read index
	SDWORD ring_size;			// ring buffer size
	unsigned char ring_buf[8192];
} avi_headers_info_t;

typedef struct
{
	avi_index_1_entry_t *array;
	size_t size;
} avi_index_1_entry_array;

typedef enum { UncompressedVideo = 0, CompressedVideo, PaletteChange, Audio, Unknown } ChunkInfo;

void AVIParser_InitializeAVIHeadersInfo(avi_headers_info_t *avi_header_info);
void AVIParser_ReleaseAVIHeadersInfo(avi_headers_info_t *avi_header_info);
void AVIParser_FourCC2StreamNumChunkInfo(FOURCC_ code, int *stream_num, ChunkInfo *chunk_info);
int AVIParser_Start(int fd, avi_headers_info_t *avi_info);
void AVIParser_PrintAVIInfo(const avi_headers_info_t *avi_info);
int AVIParser_ReadAllIndexEntries(int fd, const avi_headers_info_t *avi_info, avi_index_1_entry_array *idx1_entries);
void AVIParser_ReleaseIndexEntries(avi_index_1_entry_array *idx1_entries);
void AVIParser_PrintIndexEntries(const avi_index_1_entry_array *idx1_entries);
int AVIParser_PrintAllMoviChunk(int fd, const avi_headers_info_t *avi_info);

#ifdef __cplusplus
}
#endif

#endif


