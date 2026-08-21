#ifndef THRESHOLD_U8
#define THRESHOLD_U8

#include <stdint.h>

#define THRESHOLD_U8_SRC_BYTE 1
#define THRESHOLD_U8_DST_BYTE 1

#define THRESHOLD_U8_RES_CNT 2

typedef enum {
	THRESHOLD_U8_BINARY,
	THRESHOLD_U8_BINARY_INVERTED,
	THRESHOLD_U8_TRUNCATE,
	THRESHOLD_U8_TO_ZERO,
	THRESHOLD_U8_TO_ZERO_INVERTED,
	THRESHOLD_U8_MAX_CNT
} THRESHOLD_U8_MODE;

typedef struct threshold_u8_ctrl_t {
	//! Threshold mode
	THRESHOLD_U8_MODE eThrU8Mode;
	//! Thresholdold value (0<=ThrVal<=255) 
	uint8_t ThrVal;
	//! Minimum value when input value is smaller than threshold value.
	uint8_t MinVal; 
	//! Maxmum value when input value is bigger than threshold value.
	uint8_t MaxVal; 
} THRESHOLD_U8_CTRL_T;

typedef struct threshold_u8_data_t {
	uint32_t dwImgW;
	uint32_t dwImgH;
	uint8_t *pbyInBuf;
	uint32_t dwInStride;
	uint8_t *pbyOutBuf;
	uint32_t dwOutStride;
	THRESHOLD_U8_CTRL_T tThrU8Ctrl;
} THRESHOLD_U8_DATA_T;

#endif
