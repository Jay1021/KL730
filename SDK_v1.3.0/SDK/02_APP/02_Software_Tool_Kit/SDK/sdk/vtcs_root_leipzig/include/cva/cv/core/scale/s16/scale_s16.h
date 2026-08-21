#ifndef SCALE_S16
#define SCALE_S16

#include <stdint.h>

#define SCALE_S16_SRC_BYTE 2
#define SCALE_S16_DST_BYTE 2

#define SCALE_S16_RES_CNT 2

typedef enum {
	SCALE_S16_RELATIVE,
	SCALE_S16_ABSOLUTE,
	SCALE_S16_MAX_CNT
} SCALE_S16_MODE;

typedef struct scale_s16_data_t {
	uint32_t dwImgW;
	uint32_t dwImgH;
	uint8_t *pbyInBuf;
	uint32_t dwInStride;
	uint8_t *pbyOutBuf;
	uint32_t dwOutStride;
	int32_t iScale;         //! Out = scale * In + const
	int32_t iOffset;
	SCALE_S16_MODE eMode;
} SCALE_S16_DATA_T;

#endif
