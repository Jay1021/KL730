#ifndef THRESHOLD_S16U8
#define THRESHOLD_S16U8

#include <stdint.h>

#define THRESHOLD_S16U8_SRC_BYTE 2
#define THRESHOLD_S16U8_DST_BYTE 1

#define THRESHOLD_S16U8_RES_CNT 2

typedef enum {
	THRESHOLD_S16U8_BINARY,
	THRESHOLD_S16U8_BINARY_INVERTED,
	THRESHOLD_S16U8_MAX_CNT
} THRESHOLD_S16U8_MODE;

typedef struct threshold_s16u8_ctrl_t {
	//! Threshold mode
	THRESHOLD_S16U8_MODE eThrS16U8Mode;
	//! Thresholdold value (-32,768 <= dwThrVal <= 32,767) 
	int16_t sThrVal;
	//! Minimum value when input value is smaller than threshold value.
	int16_t sMinVal; 
	//! Maxmum value when input value is bigger than threshold value.
	int16_t sMaxVal; 
} THRESHOLD_S16U8_CTRL_T;

typedef struct threshold_s16u8_data_t {
	uint32_t dwImgW;
	uint32_t dwImgH;
	uint8_t *pbyInBuf;
	uint32_t dwInStride;
	uint8_t *pbyOutBuf;
	uint32_t dwOutStride;
	THRESHOLD_S16U8_CTRL_T tThrS16U8Ctrl;
} THRESHOLD_S16U8_DATA_T;

#endif
