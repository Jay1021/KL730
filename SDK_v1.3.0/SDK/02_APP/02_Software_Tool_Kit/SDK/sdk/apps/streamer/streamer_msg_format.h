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
#ifndef MSG_FORMAT_H
#define MSG_FORMAT_H

#include <video_buf.h>

#define VENC_CMD_FIFO 	"/tmp/venc/c0/command.fifo"

#define UNSET_INT	65536

#define MSG_VENC_START				"start"
#define MSG_VENC_STOP				"stop"
#define MSG_VENC_PRODUCE_HDR		"forceCI"
#define MSG_VENC_FORCE_INTRA_FRAME	"forceIntra"
#define MSG_VENC_CHANGE_VIDEO		"changeVideo"
#define MSG_VENC_CROP_VIDEO			"cropVideo"
#define MSG_VENC_SET_ROI			"setROI"


#define MSG_FEC_SETUP 				"setupFC"
#define MSG_FEC_DEWARP_SIZE 		"dewarpSize"
#define MSG_SRC_GET_SNAPSHOT 		"getSnapshot"
#define MSG_SRC_SET_SNAPSHOT 		"setSnapshot"
#define MSG_SRC_SET_OSD 			"setOSD"
#define MSG_FEC_BLK_SIZE 			"blockSize"
#define MSG_SRC_SET_IFP_PM 		    "setIFPPM"
#define MSG_SRC_SET_ISP_PM 		    "setISPPM"
#define MSG_SRC_SET_HDR				"setHdr"
#define MSG_SRC_CALIBRATION			"calibration"
#define MSG_DUAL_FEC_SETUP 			"setupDualFC"
#define MSG_VIC_SETUP_FPS			"setVicFps"
#define MSG_DUAL_FEC_ZOOM 			"setupDualZoom"
#define MSG_EANBLE_FOCUS_OSD		"enableFocusOSD"
#define MSG_SET_FOCUS_OSD			"setFocusOSD"
#define MSG_VENC_SHOW_FPS			"showfps"
#define MSG_SRC_ISPEE				"ispee"
#define MSG_SRC_RESUME_CTRL			"resume"
#define MSG_SRC_RESUME_DEBUG		"resume_d"
#define MSG_EIS_ENABLE			    "eisEnable"
#define MSG_EIS_BOUNDARY_CHK	    "eisBoundaryChk"
#define MSG_EIS_PREDICT_RATIO	    "eisPredictRatio"
#define MSG_EIS_SHOW_INFO           "eisShowInfo"

#define PATH_SIZE 128
#define VMF_MAX_ISP_PM_POINT_SIZE (25)

#ifdef __cplusplus
extern "C" {
#endif

/*========== Video Encoder =========*/

typedef struct
{
	unsigned int crop_width;			// encoding width
	unsigned int crop_height;		// encoding height
	// start crop (X, Y)
	unsigned int crop_x;			// crop X
	unsigned int crop_y;			// crop Y
} msg_video_crop_t;

typedef struct
{
	unsigned int enable;
	unsigned int start_x;			// start X
	unsigned int start_y;			// start Y
	unsigned int request_width;		// request width
	unsigned int request_height;	// request height
	unsigned int polygon_edge;	       // polygon edge
	VMF_POINT_T points[VMF_MAX_ISP_PM_POINT_SIZE];
} msg_video_pm_t;

typedef struct
{
	//! notice that the GOP must > FPS, and the GOP % FPS must be 0
	unsigned int enable;						//! 0: disable, 1: enable
	unsigned int max_level;			            //! fps max level number(auto set the FPS for each level)ex: FPS: 30, level: 3, FPS for each level is 30 15 10
	unsigned int bitrate_upperbound_percentage;	//! target bitrate upper bound percentage
	unsigned int bitrate_lowerbound_percentage;	//! target bitrate lower bound percentage
} msg_adj_t;

typedef struct
{
	unsigned int width;
	unsigned int height;
	char dat_path[PATH_SIZE];
} msg_dewarp_t;

/**
 * @struct      msg_snapshot_t
 * @brief       The structure for controlling the channel to get snapshot.
 */
typedef struct
{
	char 	path[PATH_SIZE];	/*!<  path to save *.jpg file */
	int 	jpeg_qp;
/*	unsigned int w;			
	unsigned int h;			
	unsigned int thumbn;	
	unsigned int thumbn_w;	
	unsigned int thumbn_h;	*/
} msg_snapshot_t;

typedef struct
{
	unsigned int rs_width;
	unsigned int rs_height;
} msg_snapshot_rs_t;

typedef struct
{
	unsigned int write_file;	//! 0: Do not write to fec_calibrate.ini, 1: write to fec_calibrate.ini
	unsigned int apply;			//! 0: Do not apply to current streamer, 1: Apply to current streamer
} msg_calibration_t;

#ifdef __cplusplus
}
#endif


#endif
