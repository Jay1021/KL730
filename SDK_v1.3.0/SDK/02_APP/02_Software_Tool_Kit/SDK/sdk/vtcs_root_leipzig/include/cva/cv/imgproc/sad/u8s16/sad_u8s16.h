#ifndef SAD_U8S16
#define SAD_U8S16

#include <stdint.h>

#define SAD_U8S16_SRC_BYTE 1
#define SAD_U8S16_DST_BYTE 2

#define SAD_U8S16_RES_CNT 2

typedef enum {
	SAD_U8S16_4X4,
	SAD_U8S16_8X8,
	SAD_U8S16_16X16,
	SAD_U8S16_MAX_CNT
} SAD_U8S16_MODE;

typedef struct sad_u8s16_data_t {
	SAD_U8S16_MODE eMode;        //! 0:4x4, 1:8x8, 2:16x16

	uint32_t dwImgW;
	uint32_t dwImgH;

	uint8_t *apbyInBuf[2];
	uint32_t adwInStride[2];

	uint8_t *pbyOutBuf;
	uint32_t dwOutStride;

	uint8_t *pbyOutThreshold;
	unsigned short  usThreshold;
	unsigned short  usThresholdMax;       //! sad_value > dwThreshold, dst_value = dwThresMax
	unsigned short  usThresholdMin;       //! sad_value <= dwThreshold, dst_value = dwThresMin
} SAD_U8S16_DATA_T;

#endif
