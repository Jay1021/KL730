#ifndef MAGNITUDE_S16
#define MAGNITUDE_S16

#include <stdint.h>

#define MAGNITUDE_S16_SRC_BYTE 2
#define MAGNITUDE_S16_DST_BYTE 2

#define MAGNITUDE_S16_RES_CNT 2

typedef struct magnitude_s16_data_t {
	uint32_t dwImgW;
	uint32_t dwImgH;
	uint8_t *apbyInBuf[2];
	uint32_t adwInStride[2];
	uint8_t *pbyOutBuf;
	uint32_t dwOutStride;
} MAGNITUDE_S16_DATA_T;

#endif
