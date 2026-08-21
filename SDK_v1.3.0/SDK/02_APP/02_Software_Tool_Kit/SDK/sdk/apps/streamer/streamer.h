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
#include "source.h"
#include "encode.h"

#ifndef STREAM_H
#define STREAM_H

#define SSM_DEFAULT_PREFIX		"vsrc_ssm"
#define SRB_DEFAULT_PREFIX		"venc_srb"
#define VENC_VSRC_B_PIN			"vsrc_ssm_b_0"				//! VMF_VSRC Draw Box Customer 
#define TEST_BUFFER_OVERLAY 1

#define NEW_SENSOR_CFG_PATH		"./sensor_%dx%d.cfg"   //! new sensor config file path
#define IMU_CONFIG_BASE_PATH "/sys/bus/iio/devices/"

typedef struct
{
	VEncoder 					encoder;
	HANDLE 						fec_handle;
	VMF_FEC_LYT_CONFIG_T		lyt_config;
	int							osd_enable;
	VMF_OVERLAY_TEXT_CONFIG_T	osd_text;
	char* 						text_string;
	FONT_INFO_T 				font;
	VMF_OVERLAY_CONFIG_T 		overlay;
	unsigned int 				osd_width;
	unsigned int 				osd_height;
	unsigned int 				osd_mode;
	int 						bufosd_enable;
    unsigned int 				tuning_enable;
#if TEST_BUFFER_OVERLAY
	VMF_OVERLAY_BUF_CONFIG_T 	bufConf;	
	char*					bufosd_filename;
	unsigned int 			bufosd_x;
	unsigned int 			bufosd_y;
	unsigned int 			bufosd_width;
	unsigned int 			bufosd_height;
#endif	
} Stream;

#endif
