#ifndef IMGPROC_H
#define IMGPROC_H

#include "cv/imgproc/boxfilter/boxfilter.h"
#include "cv/imgproc/canny/canny.h"
#include "cv/imgproc/connectedcomponents/connectedcomponents.h"
#include "cv/imgproc/convolve/convolve.h"
#include "cv/imgproc/cvtcolor/cvtcolor.h"
#include "cv/imgproc/dilate/dilate.h"
#include "cv/imgproc/equalizehist/equalizehist.h"
#include "cv/imgproc/erode/erode.h"
#include "cv/imgproc/gaussianblur/gaussianblur.h"
#include "cv/imgproc/histogram/histogram.h"
#include "cv/imgproc/integral/integral.h"
#include "cv/imgproc/lbp/lbp.h"
#include "cv/imgproc/medianblur/medianblur.h"
#include "cv/imgproc/ncc/ncc.h"
#include "cv/imgproc/resize/resize.h"
#include "cv/imgproc/sad/sad.h"
#include "cv/imgproc/sobel/sobel.h"
#include "cv/imgproc/threshold/threshold.h"
#include "cv/imgproc/warp/warp.h"

typedef enum {
	CVA_CV_IMGPROC_BOXFILTER,
	CVA_CV_IMGPROC_CANNY,
	CVA_CV_IMGPROC_CONNECTEDCOMPONENTS,
	CVA_CV_IMGPROC_CONVOLVE,
	CVA_CV_IMGPROC_CVTCOLOR,
	CVA_CV_IMGPROC_DILATE,
	CVA_CV_IMGPROC_EQUALIZEHIST,
	CVA_CV_IMGPROC_ERODE,
	CVA_CV_IMGPROC_GAUSSIANBLUR,
	CVA_CV_IMGPROC_HISTOGRAM,
	CVA_CV_IMGPROC_INTEGRAL,
	CVA_CV_IMGPROC_LBP,
	CVA_CV_IMGPROC_MEDIANBLUR,
	CVA_CV_IMGPROC_NCC,
	CVA_CV_IMGPROC_RESIZE,
	CVA_CV_IMGPROC_SAD,
	CVA_CV_IMGPROC_SOBEL,
	CVA_CV_IMGPROC_THRESHOLD,
	CVA_CV_IMGPROC_WARP,
	CVA_CV_IMGPROC_ALGO_MAX_CNT
} CVA_CV_IMGPROC_ALOG_TYPE;

#endif
