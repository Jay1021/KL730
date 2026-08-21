#ifndef CONVOLVE_U8
#define CONVOLVE_U8

#include <stdint.h>

#define CONVOLVE_U8_SRC_BYTE 1
#define CONVOLVE_U8_DST_BYTE 1
#define CONVOLVE_U8_K_BYTE 2

#define CONVOLVE_U8_RES_CNT 2

typedef struct convolve_u8_ctrl_t{
	//! kernel data 
	int16_t *pwKData;
	//! kwidth 1<= kwidth <= 9
	uint32_t dwKWidth;
	//! kheight 1<= kheight <= 9
	uint32_t dwKHeight;
	//! shift range 0 ~ 31
	uint32_t dwShiftVal;
} CONVOLVE_U8_CTRL_T;

typedef struct convolve_u8_data_t {
	uint32_t dwImgW;
	uint32_t dwImgH;
	uint8_t *pbyInBuf;
	uint32_t dwInStride;
	uint8_t *pbyOutBuf;
	uint32_t dwOutStride;
	CONVOLVE_U8_CTRL_T tCvlU8Ctrl;
} CONVOLVE_U8_DATA_T;

#endif
