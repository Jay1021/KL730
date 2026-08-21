#ifndef MOG_U8
#define MOG_U8

#include <stdint.h>

#define MOG_U8_SRC_BYTE 1
#define MOG_U8_DST_BYTE 1

#define MOG_U8_BAS_CNT 2
#define MOG_U8_EXT_CNT 3
#define MOG_U8_RES_CNT (MOG_U8_BAS_CNT + MOG_U8_EXT_CNT)

typedef struct mog_u8_data_t {
	uint32_t dwImgW;
	uint32_t dwImgH;
	uint8_t *pbyInBuf;
	uint32_t dwInStride;
	uint8_t *pbyOutBuf;
	uint32_t dwOutStride;
	uint8_t *apbyExtBuf[MOG_U8_EXT_CNT];
	uint32_t adwExtSize[MOG_U8_EXT_CNT];
	uint32_t dwImgIdx;
	float fRate;
} MOG_U8_DATA_T;

#endif
