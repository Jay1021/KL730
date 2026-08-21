#ifndef PHASE_S16U8
#define PHASE_S16U8

#include <stdint.h>

#define PHASE_S16U8_SRC_BYTE 2
#define PHASE_S16U8_DST_BYTE 1

#define PHASE_S16U8_RES_CNT 2

typedef struct phase_s16u8_data_t {
	uint32_t dwImgW;
	uint32_t dwImgH;
	uint8_t *apbyInBuf[2];
	uint32_t adwInStride[2];
	uint8_t *pbyOutBuf;
	uint32_t dwOutStride;
} PHASE_S16U8_DATA_T;

#endif
