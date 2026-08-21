#ifndef BITDEPTH_S16U8
#define BITDEPTH_S16U8

#include <stdint.h>

#define BITDEPTH_S16U8_SRC_BYTE 2
#define BITDEPTH_S16U8_DST_BYTE 1

#define BITDEPTH_S16U8_RES_CNT 2

typedef struct bitdepth_s16u8_data_t {
	uint32_t dwImgW;
	uint32_t dwImgH;
	uint8_t *pbyInBuf;
	uint32_t dwInStride;
	uint8_t *pbyOutBuf;
	uint32_t dwOutStride;
	uint32_t dwShiftBit;  //! Down-conversion from S16 to U8 bit depth performs right shift. 
	                      //! Range: 0~15
	uint32_t bUsePhyMem;
} BITDEPTH_S16U8_DATA_T;

#endif
