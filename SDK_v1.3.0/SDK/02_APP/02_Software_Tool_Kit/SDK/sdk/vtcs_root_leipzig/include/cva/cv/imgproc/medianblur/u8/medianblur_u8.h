#ifndef MEDIANBLUR_U8
#define MEDIANBLUR_U8

#include <stdint.h>

#define MEDIANBLUR_U8_SRC_BYTE 1
#define MEDIANBLUR_U8_DST_BYTE 1

#define MEDIANBLUR_U8_RES_CNT 2

typedef struct medianblur_u8_data_t {
	uint32_t dwImgW;
	uint32_t dwImgH;
	uint8_t *pbyInBuf;
	uint32_t dwInStride;
	uint8_t *pbyOutBuf;
	uint32_t dwOutStride;
	int eKernelType;
} MEDIANBLUR_U8_DATA_T;

#endif
