/*
 *******************************************************************************
 *  Copyright (c) 2010-2022 VATICS(KNERON) Inc. All rights reserved.
 *
 *  +-----------------------------------------------------------------+
 *  | THIS SOFTWARE IS FURNISHED UNDER A LICENSE AND MAY ONLY BE USED |
 *  | AND COPIED IN ACCORDANCE WITH THE TERMS AND CONDITIONS OF SUCH  |
 *  | A LICENSE AND WITH THE INCLUSION OF THE THIS COPY RIGHT NOTICE. |
 *  | THIS SOFTWARE OR ANY OTHER COPIES OF THIS SOFTWARE MAY NOT BE   |
 *  | PROVIDED OR OTHERWISE MADE AVAILABLE TO ANY OTHER PERSON. THE   |
 *  | OWNERSHIP AND TITLE OF THIS SOFTWARE IS NOT TRANSFERRED.        |
 *  |                                                                 |
 *  | THE INFORMATION IN THIS SOFTWARE IS SUBJECT TO CHANGE WITHOUT   |
 *  | ANY PRIOR NOTICE AND SHOULD NOT BE CONSTRUED AS A COMMITMENT BY |
 *  | VATICS(KNERON) INC.                                             |
 *  +-----------------------------------------------------------------+
 *
 *******************************************************************************
 */
#ifndef WEIGHTED_BLENDING_H
#define WEIGHTED_BLENDING_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

int Weighted_Blending(unsigned char *pcInImgLeft,
		unsigned char *pcInImgRight,
		unsigned char *pcOutImg,
		const int iBlendSize,
		const int iStride,
		const int iOutH);

typedef enum { kWeightedBlendingNoSkip = 0, kWeightedBlendingSkipLeft, kWeightedBlendingSkipRight } WeightedBlendingSkipMode;
typedef enum { kWeightedBlendingNoCopy = 0, kWeightedBlendingCopyFromLeft, kWeightedBlendingCopyFromRight } WeightedBlendingCopySource;

int Weighted_Blending_Skip_Copy(unsigned char *pcInImgLeft,
		unsigned char *pcInImgRight,
		unsigned char *pcOutImg,
		int iBlendSize,
		int iStride,
		int iOutH,
		WeightedBlendingSkipMode skip_mode,
		size_t skip_width,
		WeightedBlendingCopySource copy_src_mode,
		int blending_filter_table);

#ifdef __cplusplus
}
#endif

#endif

