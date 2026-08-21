#ifndef CV_H
#define CV_H

#include "cv/core/core.h"
#include "cv/features2d/features2d.h"
#include "cv/imgproc/imgproc.h"
#include "cv/video/video.h"
#include "cv/vtx/vtx.h"

typedef enum {
	CVA_CV_CORE,
	CVA_CV_FEATURES2D,
	CVA_CV_IMGPROC,
	CVA_CV_VIDEO,
	CVA_CV_VTX,
	CVA_CV_MODULE_MAX_CNT
} CVA_CV_MODULE_TYPE;

#endif
