#ifndef RAWTOBAYER_S16
#define RAWTOBAYER_S16

#include <stdint.h>

#define RAWTOBAYER_S16_SRC_BYTE (2)
#define RAWTOBAYER_S16_DST_BYTE (1)

#define RAWTOBAYER_S16_RES_CNT (8)

typedef struct rawtobayer_s16_data_t {
	uint32_t dwImgW;
	uint32_t dwImgH;
	uint32_t dwInStride;
	uint8_t *pbyInBuf;
	
	//! out bayer buf
	uint32_t dwBayerW;
	uint32_t dwBayerH;
	uint32_t dwBayerStride;
	uint32_t dwBayerSize;
	uint8_t *pbyBayerBuf[4]; //! 4: gr r b gb
	//! out luma buf
	uint32_t dwLumaW;
	uint32_t dwLumaH;
	uint32_t dwLumaStride;
	uint32_t dwLumaSize;
	uint8_t *pbyLumaBuf;
} RAWTOBAYER_S16_DATA_T;

#endif
