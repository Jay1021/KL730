#ifndef LUTYM12_U8
#define LUTYM12_U8

#include <stdint.h>

#define LUTYM12_U8_SRC_BYTE 1
#define LUTYM12_U8_DST_BYTE 1

#define LUTYM12_U8_RES_CNT 2

typedef struct lutym12_u8_data_t {
	uint32_t dwImgW;
	uint32_t dwImgH;

	uint8_t *apbyColor[3];
	uint8_t *pbyInBuf;
	uint32_t dwInStride;

	uint8_t *apbyOutBuf[3];
	uint32_t adwOutStride[3];
} LUTYM12_U8_DATA_T;

#endif
