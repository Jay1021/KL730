#ifndef DILATE_U8
#define DILATE_U8

#include <stdint.h>

#define DILATE_U8_SRC_BYTE 1
#define DILATE_U8_DST_BYTE 1

#define DILATE_U8_RES_CNT 2

typedef struct dilate_u8_data_t {
	uint32_t dwImgW;
	uint32_t dwImgH;
	uint8_t *pbyInBuf;
	uint32_t dwInStride;
	uint8_t *pbyOutBuf;
	uint32_t dwOutStride;
	int eKernelType;
} DILATE_U8_DATA_T;

#endif
