#ifndef MAP_S16
#define MAP_S16

#include <stdint.h>

#define MAP_S16_SRC_BYTE 2
#define MAP_S16_DST_BYTE 2

#define MAP_S16_RES_CNT 2

typedef struct map_s16_data_t {
	uint32_t dwImgW;
	uint32_t dwImgH;

	uint8_t *pbyInBuf;
	uint32_t dwInStride;

	uint8_t *pbyOutBuf;
	uint32_t dwOutStride;

	int16_t *pnLutBuf;
	uint32_t dwLutSize;
	int32_t iLutOffset;
	uint32_t bUsePhyMem;
} MAP_S16_DATA_T;

#endif
