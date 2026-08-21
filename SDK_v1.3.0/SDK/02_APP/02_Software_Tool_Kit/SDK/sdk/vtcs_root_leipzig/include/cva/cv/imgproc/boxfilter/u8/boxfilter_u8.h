#ifndef BOXFILTER_U8
#define BOXFILTER_U8

#include <stdint.h>

#define BOXFILTER_U8_SRC_BYTE 1
#define BOXFILTER_U8_DST_BYTE 1

#define BOXFILTER_U8_RES_CNT 2

typedef struct boxfilter_u8_data_t {
	uint32_t dwImgW;
	uint32_t dwImgH;
	uint8_t *pbyInBuf;
	uint32_t dwInStride;
	uint8_t *pbyOutBuf;
	uint32_t dwOutStride;
	uint32_t dwKSize;
} BOXFILTER_U8_DATA_T;

#endif
