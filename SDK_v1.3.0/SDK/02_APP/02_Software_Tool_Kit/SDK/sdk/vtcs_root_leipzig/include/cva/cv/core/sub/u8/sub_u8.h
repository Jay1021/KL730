#ifndef SUB_U8
#define SUB_U8

#include <stdint.h>

#define SUB_U8_SRC_BYTE 1
#define SUB_U8_DST_BYTE 1

#define SUB_U8_RES_CNT 2

typedef struct sub_u8_data_t {
	uint32_t dwImgW;
	uint32_t dwImgH;
	uint8_t *apbyInBuf[2];
	uint32_t adwInStride[2];
	uint8_t *pbyOutBuf;
	uint32_t dwOutStride;
} SUB_U8_DATA_T;

#endif
