#ifndef SOBEL_U8S16
#define SOBEL_U8S16

#include <stdint.h>

#define SOBEL_U8S16_SRC_BYTE 1
#define SOBEL_U8S16_DST_BYTE 2

#define SOBEL_U8S16_RES_CNT 2

typedef struct sobel_u8s16_data_t {
	uint32_t dwImgW;
	uint32_t dwImgH;
	uint8_t *pbyInBuf;
	uint32_t dwInStride;
	uint8_t *pbyOutBufX;
	uint32_t dwOutStrideX;
	uint8_t *pbyOutBufY;
	uint32_t dwOutStrideY;
	int eKernelType;
	int bNormalized;
} SOBEL_U8S16_DATA_T;

#endif
