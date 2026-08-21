#ifndef CONVOLVE_H
#define CONVOLVE_H

#include "cv/imgproc/convolve/u8/convolve_u8.h"

#define KERN_W_MAX (9)
#define KERN_W_MIN (1)
#define KERN_H_MAX (9)
#define KERN_H_MIN (1)
#define KERN_SHIFT_MAX (31)

typedef enum {
	CVA_CV_IMGPROC_CONVOLVE_U8,
	CVA_CV_IMGPROC_CONVOLVE_FMT_MAX_CNT
} CVA_CV_IMGPROC_CONVOLVE_FMT_TYPE;

#endif
