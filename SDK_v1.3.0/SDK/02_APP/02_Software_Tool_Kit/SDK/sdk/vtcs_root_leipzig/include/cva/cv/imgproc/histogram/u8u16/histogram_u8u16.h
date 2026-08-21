#ifndef HISTOGRAM_U8U16
#define HISTOGRAM_U8U16

#include <stdint.h>

#define HISTOGRAM_U8U16_SRC_BYTE 1
#define HISTOGRAM_U8U16_DST_BYTE 2

#define HISTOGRAM_U8U16_RES_CNT 2

typedef struct histogram_u8u16_data_t {
	uint32_t dwImgW;
	uint32_t dwImgH;
	uint8_t *pbyInBuf;
	uint32_t dwInStride;
	uint8_t *pbyOutBuf;
} HISTOGRAM_U8U16_DATA_T;

#endif
