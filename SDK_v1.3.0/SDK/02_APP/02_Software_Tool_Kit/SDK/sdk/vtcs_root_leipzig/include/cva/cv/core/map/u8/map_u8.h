#ifndef MAP_U8
#define MAP_U8

#include <stdint.h>

#define MAP_U8_SRC_BYTE 1
#define MAP_U8_DST_BYTE 1

#define MAP_U8_RES_CNT 2
#define MAP_U8_LUT_SIZE 256

typedef struct map_u8_data_t {
	uint32_t dwImgW;
	uint32_t dwImgH;
	uint8_t *pbyInBuf;
	uint32_t dwInStride;
	uint8_t *pbyOutBuf;
	uint32_t dwOutStride;
	uint8_t abyLutBuf[MAP_U8_LUT_SIZE];
	uint32_t bUsePhyMem;
} MAP_U8_DATA_T;

#endif
