#ifndef CORE_H
#define CORE_H

#include "cv/core/add/add.h"
#include "cv/core/and/and.h"
#include "cv/core/bitdepth/bitdepth.h"
#include "cv/core/clip/clip.h"
#include "cv/core/magnitude/magnitude.h"
#include "cv/core/phase/phase.h"
#include "cv/core/scale/scale.h"
#include "cv/core/xor/xor.h"
#include "cv/core/map/map.h" 
#include "cv/core/or/or.h"
#include "cv/core/sub/sub.h"

typedef enum {
	CVA_CV_CORE_ADD,
	CVA_CV_CORE_AND,
	CVA_CV_CORE_BITDEPTH,
	CVA_CV_CORE_CLIP,
	CVA_CV_CORE_MAGNITUDE,
	CVA_CV_CORE_MAP,
	CVA_CV_CORE_OR,
	CVA_CV_CORE_PHASE,
	CVA_CV_CORE_SCALE,
	CVA_CV_CORE_SUB,
	CVA_CV_CORE_XOR,
	CVA_CV_CORE_ALGO_MAX_CNT
} CVA_CV_CORE_ALOG_TYPE;

#endif
