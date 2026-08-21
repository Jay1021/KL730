#ifndef ADD_S16S32
#define ADD_S16S32

#include <stdint.h>

#define ADD_S16S32_SRC_BYTE 2
#define ADD_S16S32_DST_BYTE 4

#define ADD_S16S32_RES_CNT 2

typedef struct add_s16s32_data_t {
	uint32_t dwImgW;
	uint32_t dwImgH;
	uint8_t *apbyInBuf[2];
	uint32_t adwInStride[2];
	uint8_t *pbyOutBuf;
	uint32_t dwOutStride;
} ADD_S16S32_DATA_T;

#endif
