#ifndef XOR_U8
#define XOR_U8

#include <stdint.h>

#define XOR_U8_SRC_BYTE 1
#define XOR_U8_DST_BYTE 1

#define XOR_U8_RES_CNT 2

typedef struct xor_u8_data_t {
	uint32_t dwImgW;
	uint32_t dwImgH;
	uint8_t *apbyInBuf[2];
	uint32_t adwInStride[2];
	uint8_t *pbyOutBuf;
	uint32_t dwOutStride;
} XOR_U8_DATA_T;

#endif
