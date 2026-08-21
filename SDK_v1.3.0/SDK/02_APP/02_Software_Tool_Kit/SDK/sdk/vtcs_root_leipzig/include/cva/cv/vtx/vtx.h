#ifndef VTX_H
#define VTX_H

#include "cv/vtx/agc/agc.h"
#include "cv/vtx/lutym12/lutym12.h"
#include "cv/vtx/rawtobayer/rawtobayer.h"
#include "cv/vtx/tc/tc.h"

typedef enum {
	CVA_CV_VTX_AGC,
	CVA_CV_VTX_LUTYM12,
	CVA_CV_VTX_RAWTOBAYER,
	CVA_CV_VTX_TC,
	CVA_CV_VTX_ALGO_MAX_CNT
} CVA_CV_VTX_ALOG_TYPE;

#endif
