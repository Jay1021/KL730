#ifndef EQUALIZEHIST_U8
#define EQUALIZEHIST_U8

#include <stdint.h>

#define EQUALIZEHIST_U8_SRC_BYTE 1
#define EQUALIZEHIST_U8_DST_BYTE 1

#define EQUALIZEHIST_U8_RES_CNT 2

typedef struct equalizehist_u8_data_t {
	uint32_t dwImgW;
	uint32_t dwImgH;
	uint8_t *pbyInBuf;
	uint32_t dwInStride;
	uint8_t *pbyOutBuf;
	uint32_t dwOutStride;
} EQUALIZEHIST_U8_DATA_T;

#endif
