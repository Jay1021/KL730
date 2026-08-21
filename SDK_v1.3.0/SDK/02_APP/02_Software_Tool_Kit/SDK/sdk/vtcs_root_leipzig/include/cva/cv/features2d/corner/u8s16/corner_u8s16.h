#ifndef CORNER_U8S16
#define CORNER_U8S16

#include <stdint.h>

// 0xFFFF means N/A

#define CORNER_U8S16_SRC_BYTE 1
#define CORNER_U8S16_DST_BYTE 0xFFFF

#define CORNER_U8S16_RES_CNT 0xFFFF
#define CORNER_U8S16_PTS_SIZE (2 * sizeof(int16_t))

typedef enum {
	CORNER_U8S16_HARRIS = 0,
	CORNER_U8S16_SHITOMASI,
	CORNER_U8S16_MAX_CNT
} CORNER_U8S16_MODE;

typedef enum {
	CORNER_U8S16_BLOCK_3X3,
	CORNER_U8S16_BLOCK_5X5,
	CORNER_U8S16_BLOCK_MAX_CNT
} CORNER_U8S16_BLOCK_TYPE;

typedef struct corner_u8s16_data_t {
	uint32_t dwImgW;
	uint32_t dwImgH;
	uint8_t *pbyImgBuf;

	uint8_t *pbyPtsBuf;
	uint32_t dwPtsCnt;

	CORNER_U8S16_MODE eMode;
	CORNER_U8S16_BLOCK_TYPE eBlockType;
	/* int eKernelType; */
	float fK;
	uint32_t dwThreshold;
} CORNER_U8S16_DATA_T;

#endif
