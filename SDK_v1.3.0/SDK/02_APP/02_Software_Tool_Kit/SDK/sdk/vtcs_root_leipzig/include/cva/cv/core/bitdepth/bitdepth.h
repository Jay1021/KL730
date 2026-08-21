#ifndef BITDEPTH_H
#define BITDEPTH_H

#include "cv/core/bitdepth/s16u8/bitdepth_s16u8.h"
#include "cv/core/bitdepth/u8s16/bitdepth_u8s16.h"

typedef enum {
	CVA_CV_CORE_BITDEPTH_S16U8,
	CVA_CV_CORE_BITDEPTH_U8S16,
	CVA_CV_CORE_BITDEPTH_FMT_MAX_CNT
} CVA_CV_CORE_BITDEPTH_FMT_TYPE;

#endif
