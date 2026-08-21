#ifndef CONNECTEDCOMPONENTS_I8U16
#define CONNECTEDCOMPONENTS_I8U16

#include <stdint.h>

#define CONNECTEDCOMPONENTS_I8U16_SRC_BYTE 1
#define CONNECTEDCOMPONENTS_I8U16_DST_BYTE 2

#define CONNECTEDCOMPONENTS_I8U16_RES_CNT 2

typedef struct connectedcomponents_i8u16_data_t {
	uint32_t dwImgW;
	uint32_t dwImgH;
	uint8_t *pbyInBuf;
	uint32_t dwInStride;
	uint8_t *pbyOutBuf;
	uint32_t dwOutStride;
	uint32_t eMode;
} CONNECTEDCOMPONENTS_I8U16_DATA_T;

#endif
