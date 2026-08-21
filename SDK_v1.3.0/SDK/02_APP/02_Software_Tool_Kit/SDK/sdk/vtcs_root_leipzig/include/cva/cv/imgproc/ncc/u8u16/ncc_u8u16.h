#ifndef NCC_U8U16
#define NCC_U8U16

#include <stdint.h>

#define NCC_U8U16_SRC_BYTE 1
#define NCC_U8U16_DST_BYTE 2

#define NCC_U8U16_RES_CNT 2

typedef struct ncc_u8u16_data_t {
	uint32_t dwImgW;
	uint32_t dwImgH;
	uint8_t *pbyInBuf;
	uint32_t dwInStride;
	uint8_t *pbyOutBuf;
	uint32_t dwOutStride;
	uint32_t dwTmplW;
	uint32_t dwTmplH;
	uint8_t *pbyTmplBuf;
	uint32_t dwTmplStride;
} NCC_U8U16_DATA_T;

#endif
