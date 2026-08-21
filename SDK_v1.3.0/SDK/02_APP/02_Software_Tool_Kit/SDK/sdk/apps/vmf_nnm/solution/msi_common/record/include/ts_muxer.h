/**
 * ts_muxer.h
 *
 * Lightweight MPEG-2 Transport Stream muxer for file recording.
 * Supports H.264 / H.265 video and AAC / G.711 audio.
 *
 * Packet layout:
 *   PAT  PID: 0x0000
 *   PMT  PID: 0x0100
 *   Video PID: 0x0101
 *   Audio PID: 0x0102
 */

#ifndef MSI_TS_MUXER_H
#define MSI_TS_MUXER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdio.h>
#include <stdint.h>

/****************************/
/**       Constants        **/
/****************************/
#define TSC_TS_PACKET_SIZE   188
#define TSC_TS_PAYLOAD_SIZE  184   /* 188 - 4 byte header */

#define TSC_PID_PAT          0x0000
#define TSC_PID_PMT          0x0100
#define TSC_PID_VIDEO        0x0101
#define TSC_PID_AUDIO        0x0102
#define TSC_PROGRAM_NUM      1

/* stream_type in PMT */
#define TSC_STREAM_TYPE_H264    0x1B
#define TSC_STREAM_TYPE_H265    0x24
#define TSC_STREAM_TYPE_MJPEG   0xA0   /* private */
#define TSC_STREAM_TYPE_AAC     0x0F
#define TSC_STREAM_TYPE_G711    0x90   /* private */

/* PES stream_id */
#define TSC_PES_SID_VIDEO    0xE0
#define TSC_PES_SID_AUDIO    0xC0

/* FourCC (same as msi_record.h) */
#define TSC_FOURCC(a,b,c,d) \
    ((uint32_t)(a) | ((uint32_t)(b)<<8) | ((uint32_t)(c)<<16) | ((uint32_t)(d)<<24))

#define TSC_FOURCC_H264  TSC_FOURCC('H','2','6','4')
#define TSC_FOURCC_H265  TSC_FOURCC('H','2','6','5')
#define TSC_FOURCC_JPEG  TSC_FOURCC('J','P','E','G')
#define TSC_FOURCC_AAC4  TSC_FOURCC('A','A','C','4')
#define TSC_FOURCC_G711  TSC_FOURCC('G','7','1','1')
#define TSC_FOURCC_G726  TSC_FOURCC('G','7','2','6')
#define TSC_FOURCC_GAMR  TSC_FOURCC('G','A','M','R')

/****************************/
/**       Handle           **/
/****************************/
typedef struct {
    FILE    *fp;

    /* continuity counters (4-bit, 0~15) */
    uint8_t  cc_pat;
    uint8_t  cc_pmt;
    uint8_t  cc_video;
    uint8_t  cc_audio;

    /* codec info (set at CreateFile) */
    uint32_t video_fourcc;
    uint32_t audio_fourcc;
    uint8_t  has_video;
    uint8_t  has_audio;

    /* stream types resolved from fourcc */
    uint8_t  video_stream_type;
    uint8_t  audio_stream_type;
} TSC_Context;

typedef TSC_Context * TSCHandle;

/****************************/
/**       API              **/
/****************************/

/**
 * Allocate and zero a TSC_Context.
 * @return handle, or NULL on failure.
 */
TSCHandle TSC_Init(void);

/**
 * Open a .ts file and write initial PAT + PMT.
 *
 * @param h          handle from TSC_Init()
 * @param path       output file path
 * @param video_cc   video codec FourCC (0 = no video track)
 * @param audio_cc   audio codec FourCC (0 = no audio track)
 * @return 0 on success, -1 on failure
 */
int TSC_CreateFile(TSCHandle h, const char *path,
                   uint32_t video_cc, uint32_t audio_cc);

/**
 * Packetize one elementary stream frame and write to file.
 *
 * @param h          handle
 * @param track_id   0 = video, 1 = audio
 * @param payload    raw bitstream (no container header)
 * @param size       payload size in bytes
 * @param sec        frame timestamp (seconds)
 * @param usec       frame timestamp (microseconds)
 * @param is_keyframe  1 = IDR / keyframe
 * @return 0 on success, -1 on failure
 */
int TSC_AddSample(TSCHandle h,
                  uint32_t track_id,
                  const uint8_t *payload, uint32_t size,
                  uint32_t sec, uint32_t usec,
                  int is_keyframe);

/**
 * Flush OS write buffer.
 */
void TSC_FlushCache(TSCHandle h);

/**
 * Equivalent to FlushCache for TS (no index rebuild needed).
 */
void TSC_CommitData(TSCHandle h);

/**
 * Close the .ts file.
 * @return 0 on success, -1 on failure
 */
int TSC_CloseFile(TSCHandle h);

/**
 * Free the handle. Does NOT close the file — call TSC_CloseFile first.
 */
void TSC_Release(TSCHandle h);

#ifdef __cplusplus
}
#endif

#endif /* MSI_TS_MUXER_H */