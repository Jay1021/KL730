#include <pthread.h>
#ifndef __MP4_READER_H__
#define __MP4_READER_H__
//-------------------------------------------------------------------------------------------------
#ifdef __cplusplus
extern "C" {
#endif
#define MAX_PATH 256
//-------------------------------------------------------------------------------------------------------------------
//     * Midnight Jan. 1, 1970 is 86400 * (365 * (1970 - 1904) + 17)
//     *     = 2082844800 seconds since the Mac epoch.
//     * (There were 17 leap years from 1904 to 1970.)
#define TIME_DIFF_SEC   2082844800
#define TIME_ZONE_SEC   0    		// For time zone +9 need subtract 9 hours => 9*60*60 = -32400
//-------------------------------------------------------------------------------------------------
typedef int (*DECRYPT_FUNC)(unsigned char *inBuf, unsigned int cbSize, unsigned int HeaderLen, void *UserData);
//-------------------------------------------------------------------------------------------------
typedef struct MP4Reader_Handle_s
{
    unsigned int   VidTrkNum;		// video total tracker number
    unsigned int   AudTrkNum;		// audio total tracker number
    int            fd;				// mp4 file handle
    unsigned int   file_size;		// mp4 file size
    unsigned int   duration;		// video duration in second
    unsigned int   creation_time;	// Creation time
    float          frame_rate;		// video frame rate

    unsigned int   vidTrkID;		// video track ID
    unsigned int   width;			// video width
    unsigned int   height;			// video height
    unsigned int   vcodec;			// video encode compression ID
    unsigned int   vps_size;		// vps size
    unsigned int   sps_size;		// sps size
    unsigned int   pps_size;		// pps size
    unsigned char *vps_data;		// vps data
    unsigned char *sps_data;		// sps data
    unsigned char *pps_data;		// pps data

    unsigned int   audTrkID;		// audio track ID
    unsigned int   channel_no;		// audio channel number
    unsigned int   sample_rate;		// audio sample rate
    unsigned int   acodec;			// audio encode compression ID

    unsigned int   has_otus_type;	// data encrypt enable
    unsigned int   otus_type;		// otus file type

    unsigned int   has_encrypt;		// data encrypt enable
    unsigned char  encrypt_type;	// data encrypt type
    unsigned char  encrypt_mode;	// data encrypt mode
    unsigned char  aes_key_size;	// data encrypt aes key size
    unsigned char  iv_key_size;		// data encrypt iv key size
    unsigned char *aes_key;			// data encrypt aes key
    unsigned char *iv_key;			// data encrypt iv key

    void*          mp4_info;		// mp4 information

    DECRYPT_FUNC   callback;		// data decrypt callback function
    void          *user_data;		// user data for callback
    pthread_mutex_t	tOpMutex;
} mp4_reader_handle_t;
//-------------------------------------------------------------------------------------------------
int MP4Reader_Init(mp4_reader_handle_t *handle);
int MP4Reader_LoadMP4File(mp4_reader_handle_t *handle, const char *filename);
int MP4Reader_Init_s(mp4_reader_handle_t *handle, const char *filename);
int MP4Reader_Release(mp4_reader_handle_t *handle);
int MP4Reader_SetVidTrack(mp4_reader_handle_t *handle, int vid_track);
int MP4Reader_SetKeyFrame(mp4_reader_handle_t *handle, int enable);
int MP4Reader_SetReversePlay(mp4_reader_handle_t *handle, int enable);
int MP4Reader_GetSample(mp4_reader_handle_t *handle, char *buf, unsigned int buf_size, unsigned int *data_size, unsigned int tracknum,  unsigned int *flag);
int MP4Reader_GetVidStream(mp4_reader_handle_t *handle, char *buf, unsigned int buf_size, unsigned int *data_size, unsigned int *delta_time, unsigned int *flag, unsigned int *final_sample);
int MP4Reader_GetAudStream(mp4_reader_handle_t *handle, char *buf, unsigned int buf_size, unsigned int *data_size, unsigned int *delta_time, unsigned int *final_sample);
int MP4Reader_GetAudData(mp4_reader_handle_t *handle, char *buf, unsigned int read_size, unsigned int *delta_time);
int MP4Reader_SeekVidStream(mp4_reader_handle_t *handle, unsigned int usec, unsigned int *vtime);
int MP4Reader_SeekAudStream(mp4_reader_handle_t *handle, unsigned int usec, unsigned int *atime);
int MP4Reader_SeekAudTime(mp4_reader_handle_t *handle, unsigned int usec, unsigned int *atime);
int MP4Reader_SeekStream(mp4_reader_handle_t *handle, unsigned int usec, unsigned int *atime, unsigned int *vtime);
int MP4Reader_SeekTime(mp4_reader_handle_t *handle, unsigned int usec, unsigned int *atime, unsigned int *vtime);
unsigned int MP4Reader_GetCurrentTime(mp4_reader_handle_t *handle);
int MP4Reader_SetVideoTrack(mp4_reader_handle_t *handle, int track_no);
int MP4Reader_GetEsdsConfigData(mp4_reader_handle_t *handle, unsigned char *buffer, unsigned int *cblen);
//-------------------------------------------------------------------------------------------------
#ifdef __cplusplus
}
#endif
//-------------------------------------------------------------------------------------------------
#endif
