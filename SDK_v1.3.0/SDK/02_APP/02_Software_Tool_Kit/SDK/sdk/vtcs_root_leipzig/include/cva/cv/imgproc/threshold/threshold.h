#ifndef THRESHOLD_H
#define THRESHOLD_H

#include "cv/imgproc/threshold/s16u8/threshold_s16u8.h"
#include "cv/imgproc/threshold/u8/threshold_u8.h"

typedef enum {
	CVA_CV_IMGPROC_THRESHOLD_S16U8,
	CVA_CV_IMGPROC_THRESHOLD_U8,
	CVA_CV_IMGPROC_THRESHOLD_FMT_MAX_CNT
} CVA_CV_IMGPROC_THRESHOLD_FMT_TYPE;

#endif
