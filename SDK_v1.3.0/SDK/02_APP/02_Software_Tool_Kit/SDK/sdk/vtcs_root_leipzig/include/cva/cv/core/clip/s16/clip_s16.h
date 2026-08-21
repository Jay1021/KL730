#ifndef CLIP_S16
#define CLIP_S16

#include <stdint.h>

#define CLIP_S16_SRC_BYTE 2
#define CLIP_S16_DST_BYTE 2

#define CLIP_S16_RES_CNT 2

typedef struct clip_s16_data_t {
	uint32_t dwImgW;
	uint32_t dwImgH;
	uint8_t *pbyInBuf;
	uint32_t dwInStride;
	uint8_t *pbyOutBuf;
	uint32_t dwOutStride;
	int32_t  iLowThreshold;
	int32_t  iHighThreshold;
} CLIP_S16_DATA_T;

#endif
