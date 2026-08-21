#ifndef BITDEPTH_U8S16
#define BITDEPTH_U8S16

#include <stdint.h>

#define BITDEPTH_U8S16_SRC_BYTE 1
#define BITDEPTH_U8S16_DST_BYTE 2

#define BITDEPTH_U8S16_RES_CNT 2

typedef struct bitdepth_u8s16_data_t {
	uint32_t dwImgW;
	uint32_t dwImgH;
	uint8_t *pbyInBuf;
	uint32_t dwInStride;
	uint8_t *pbyOutBuf;
	uint32_t dwOutStride;
	uint32_t dwShiftBit;  //! Up-conversion from U8 to S16 bit depth performs left shift. 
	                      //! Range: 0~15
} BITDEPTH_U8S16_DATA_T;

#endif
