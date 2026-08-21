#ifndef INTEGRAL_U8U32
#define INTEGRAL_U8U32

#include <stdint.h>

#define INTEGRAL_U8U32_SRC_BYTE 1
#define INTEGRAL_U8U32_DST_BYTE 4

#define INTEGRAL_U8U32_RES_CNT 2

typedef struct integral_u8u32_data_t {
	uint32_t dwImgW;
	uint32_t dwImgH;
	uint8_t *pbyInBuf;
	uint32_t dwInStride;
	uint8_t *pbyOutBuf;
	uint32_t dwOutStride;
} INTEGRAL_U8U32_DATA_T;

#endif
