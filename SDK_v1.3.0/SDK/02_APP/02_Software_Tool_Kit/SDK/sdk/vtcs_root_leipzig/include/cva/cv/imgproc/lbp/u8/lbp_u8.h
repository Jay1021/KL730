#ifndef LBP_U8
#define LBP_U8

#include <stdint.h>

#define LBP_U8_SRC_BYTE 1
#define LBP_U8_DST_BYTE 1

#define LBP_U8_RES_CNT 2

typedef enum {
	LBP_U8_STANDARD,
	LBP_U8_MODIFIED,
	LBP_U8_UNIFORM,
	LBP_U8_MAX_CNT
} LBP_U8_MODE;

typedef struct lbp_u8_data_t {
	uint32_t dwImgW;
	uint32_t dwImgH;
	uint8_t *pbyInBuf;
	uint32_t dwInStride;
	uint8_t *pbyOutBuf;
	uint32_t dwOutStride;
	int eKernelType;
	LBP_U8_MODE eMode;
} LBP_U8_DATA_T;

#endif
