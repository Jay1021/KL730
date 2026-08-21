#ifndef __AVI_READER_H__
#define __AVI_READER_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>
#include "AVI_Parser.h"

typedef struct AVIReader_Handle_s
{
	int fd_; /**< The file descriptor of AVI file. */
	size_t current_movi_chunk_index_; /**< The index to point one movi chunk. */
	avi_headers_info_t *avi_info_; /**< The pointer to point the AVI information structure. */
	avi_index_1_entry_array idx1_entries_; /**< The queue to store the entries of AVI 1.0 index. */
} avi_reader_handle_t;

int AVIReader_Init(avi_reader_handle_t *);
int AVIReader_Release(avi_reader_handle_t *);
int AVIReader_LoadAVIFile(avi_reader_handle_t *, const char* filename);
int AVIReader_GetSample(avi_reader_handle_t *, char* buf, size_t buf_len, size_t *data_len, int *stream_num, ChunkInfo *chunk_info);
void AVIReader_SetKeyFrame(avi_reader_handle_t *handle, int enable);
void AVIReader_SetReversePlay(avi_reader_handle_t *handle, int enable);
int AVIReader_GetVidStream(avi_reader_handle_t *handle, char* buf, unsigned int buf_size, unsigned int *data_size, unsigned int *delta_time, unsigned int *flag, unsigned int *final_sample);
int AVIReader_GetAudStream(avi_reader_handle_t *handle, char* buf, unsigned int buf_size, unsigned int *data_size, unsigned int *delta_time, unsigned int *final_sample);
int AVIReader_GetAudData(avi_reader_handle_t *handle, char* buf, unsigned int read_size, unsigned int *delta_time);

int AVIReader_SeekVidStream(avi_reader_handle_t *handle, unsigned int usec, unsigned int *vtime);
int AVIReader_SeekAudStream(avi_reader_handle_t *handle, unsigned int usec, unsigned int *atime);
int AVIReader_SeekAudTime(avi_reader_handle_t *handle, unsigned int usec, unsigned int *atime);
int AVIReader_SeekStream(avi_reader_handle_t *handle, unsigned int usec, unsigned int *atime, unsigned int *vtime);
int AVIReader_SeekTime(avi_reader_handle_t *handle, unsigned int usec, unsigned int *atime, unsigned int *vtime);
unsigned int AVIReader_GetCurrentTime(avi_reader_handle_t *handle);
#ifdef __cplusplus
}
#endif

#endif

