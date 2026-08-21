#ifndef AGC_S16
#define AGC_S16

#include <stdint.h>

#define AGC_S16_SRC_BYTE 2
//#define AGC_S16_DST_BYTE 1

#define AGC_S16_RES_CNT 2

typedef enum {
	AGC_OUTPUT_8BIT = 0,
	AGC_OUTPUT_12BIT = 1,
	AGC_OUTOUT_8BIT_LUT_MONO = 2,
	AGC_OUTPUT_8BIT_LUT_YM12 = 3,
	AGC_OUTPUT_BAYER = 4,
	MAX_AGC_OUTPUT_TYPE
} AGC_OUTPUT_TYPE;

typedef struct agc_s16_data_t {
	//! A data of agc output type
	AGC_OUTPUT_TYPE eAgcOutType;
	//! A data of thermal width
	uint32_t dwImgW;
	//! A data of thermal height
	uint32_t dwImgH;
	//! A data of maximum raw data (0~16384)
	uint16_t sMax;
	//! A data of minimum raw data (0~16384)
	uint16_t sMin;
	//! A data of gain data
	int32_t dwGain;	
	//! A data of shift data 
	int32_t dwShift; 
	//! A data of color y, u, v buffer
	uint8_t *apbyColor[3];
	//! A data of input buf
	uint8_t *pbyInBuf;
	//! A data of input stride 
	uint32_t dwInStride;
	//! A data of output buf
	uint8_t *apbyOutBuf[3];
	//! A data of output stride
	uint32_t adwOutStride[3];
	//! A data of Bayer Width;
	uint32_t dwBayerW;
	//! A data of Bayer Height;
	uint32_t dwBayerH;
	//! A data of Bayer stride
	uint32_t dwBayerStride;
	//! A data of Bayer buf
	uint8_t *apbyBayerBuf[4];
	//! A data of Luma Width
	uint32_t dwLumaW;
	//! A data of Luma Height
	uint32_t dwLumaH;
	//! A data of Luma Stride
	uint32_t dwLumaStride;
	//! A data of Luma Buf
	uint8_t *pbyLumaBuf;
} AGC_S16_DATA_T;

#endif
