#ifndef WARP_U8
#define WARP_U8

#include <stdint.h>

#define WARP_U8_SRC_BYTE 1
#define WARP_U8_DST_BYTE 1

#define WARP_U8_RES_CNT 2

typedef enum {
	WARP_U8_AFFINE,
	WARP_U8_PERSPECTIVE,
	WARP_U8_MAX_CNT
} WARP_U8_MODE;

typedef struct warp_u8_data_t {
	WARP_U8_MODE eMode;

	uint32_t dwInputW;
	uint32_t dwInputH;
	uint8_t *pbyInBuf;
	uint32_t dwInStride;

	uint32_t dwOutputW;
	uint32_t dwOutputH;
	uint8_t *pbyOutBuf;
	uint32_t dwOutStride;

	float afMatrix[9];
	int eInterpolationType;
	uint32_t bUsePhyMem;
} WARP_U8_DATA_T;

#endif
