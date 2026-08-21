#ifndef GAUSSIANBLUR_U8
#define GAUSSIANBLUR_U8

#include <stdint.h>

#define GAUSSIANBLUR_U8_SRC_BYTE 1
#define GAUSSIANBLUR_U8_DST_BYTE 1

#define GAUSSIANBLUR_U8_RES_CNT 2

typedef struct gaussianblur_u8_data_t {
	uint32_t dwImgW;
	uint32_t dwImgH;
	uint8_t *pbyInBuf;
	uint32_t dwInStride;
	uint8_t *pbyOutBuf;
	uint32_t dwOutStride;
	int eKernelType;
} GAUSSIANBLUR_U8_DATA_T;

#endif
