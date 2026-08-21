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
#ifndef VMF_FEATURES_H_
#define _VMF_FEATURES_H_

#define SDK_VERSION "1.3.0"

//#define DYNAMIC_COMPRESS_RATIO_SWITCH
#define H5E_LOAD_BALANCING_WORKAROUND

#define DYNAMIC_SWITCH_IFP_COMPRESSION

//#define ISP_FRAMERATE_CONTROL

#define FIXED_SSM_NUM_ISP_OUTPUT 2

//#define DISPLAY_GODSHAND_RESUME_TIME 1
#ifdef DISPLAY_GODSHAND_RESUME_TIME
#define DISPLAY_GODSHAND_CHAR_NUM    32
#endif

#endif //__COMM_VMF_LOG_H__
