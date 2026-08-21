#ifndef SAD_H
#define SAD_H

#include "cv/imgproc/sad/u8/sad_u8.h"
#include "cv/imgproc/sad/u8s16/sad_u8s16.h"

typedef enum {
	CVA_CV_IMGPROC_SAD_U8,
	CVA_CV_IMGPROC_SAD_U8S16,
	CVA_CV_IMGPROC_SAD_FMT_MAX_CNT
} CVA_CV_IMGPROC_SAD_FMT_TYPE;

#endif
