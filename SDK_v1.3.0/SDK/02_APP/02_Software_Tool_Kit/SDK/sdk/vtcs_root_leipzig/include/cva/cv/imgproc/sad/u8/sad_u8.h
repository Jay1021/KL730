#ifndef SAD_U8
#define SAD_U8

#include <stdint.h>

#define SAD_U8_SRC_BYTE 1
#define SAD_U8_DST_BYTE 1

#define SAD_U8_RES_CNT 2

typedef enum {
	SAD_U8_4X4,
	SAD_U8_8X8,
	SAD_U8_16X16,
	SAD_U8_MAX_CNT
} SAD_U8_MODE;

typedef struct sad_u8_data_t {
	SAD_U8_MODE eMode;        //! 0:4x4, 1:8x8, 2:16x16

	uint32_t dwImgW;
	uint32_t dwImgH;

	uint8_t *apbyInBuf[2];
	uint32_t adwInStride[2];

	uint8_t *pbyOutBuf;
	uint32_t dwOutStride;

	uint8_t *pbyOutThreshold;
	uint8_t  ucThreshold;
	uint8_t  ucThresholdMax;       //! sad_value > dwThreshold, dst_value = dwThresMax
	uint8_t  ucThresholdMin;       //! sad_value <= dwThreshold, dst_value = dwThresMin
} SAD_U8_DATA_T;

#endif
