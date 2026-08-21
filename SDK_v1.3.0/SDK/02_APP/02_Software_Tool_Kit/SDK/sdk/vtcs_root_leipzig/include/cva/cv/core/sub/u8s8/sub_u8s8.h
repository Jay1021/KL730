#ifndef SUB_U8S8
#define SUB_U8S8

#include <stdint.h>

#define SUB_U8S8_SRC_BYTE 1
#define SUB_U8S8_DST_BYTE 1

#define SUB_U8S8_RES_CNT 2

typedef struct sub_u8s8_data_t {
	uint32_t dwImgW;
	uint32_t dwImgH;
	uint8_t *pbyInBuf[2];
	uint32_t dwInStride[2];
	uint8_t *pbyOutBuf;
	uint32_t dwOutStride;
} SUB_U8S8_DATA_T;

#endif
