#ifndef LKPYRDOWN_U8
#define LKPYRDOWN_U8

#include <stdint.h>

// 0xFFFF means N/A

#define LKPYRDOWN_U8_SRC_BYTE 1
#define LKPYRDOWN_U8_DST_BYTE 0xFFFF

#define LKPYRDOWN_U8_PYR_CNT 10

#define LKPYRDOWN_U8_RES_CNT 0xFFFF
#define LKPYRDOWN_U8_PTS_SIZE (2 * sizeof(float))

typedef struct lkpyrdown_u8_data_t {
	uint32_t dwImgW;
	uint32_t dwImgH;

	uint8_t *pbyPrvBuf;
	uint32_t dwPrvStride;
	uint8_t *pbyNxtBuf;
	uint32_t dwNxtStride;
	float *pfPrvPtsBuf;
	float *pfNxtPtsBuf;

	float fMinEigThreshold;
	float fCriteriaEpsilon;

	uint32_t dwWinW;
	uint32_t dwWinH;
	uint32_t dwPtsNum;
	uint32_t dwPyrLevel;
} LKPYRDOWN_U8_DATA_T;

#endif
