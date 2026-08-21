#ifndef RESIZE_U8
#define RESIZE_U8

#include <stdint.h>

#define RESIZE_U8_SRC_BYTE 1
#define RESIZE_U8_DST_BYTE 1

#define RESIZE_U8_RES_CNT 4

typedef enum {
	RESIZE_U8_GREY,
	RESIZE_U8_COLOR,
	RESIZE_U8_MAX_CNT
} RESIZE_U8_MODE;

enum COLOR_CHANNEL { Y, U, V, CHANNEL_MAX_CNT };

typedef struct resize_u8_data_t {
	RESIZE_U8_MODE eMode;

	uint32_t dwInputW;
	uint32_t dwInputH;
	uint8_t *apbyInBuf[CHANNEL_MAX_CNT];
	uint32_t adwInStride[CHANNEL_MAX_CNT];

	uint32_t dwOutputW;
	uint32_t dwOutputH;
	uint8_t *apbyOutBuf[CHANNEL_MAX_CNT];
	uint32_t adwOutStride[CHANNEL_MAX_CNT];

	int eInterpolationType;
	uint32_t bUsePhyMem;
} RESIZE_U8_DATA_T;

#endif
