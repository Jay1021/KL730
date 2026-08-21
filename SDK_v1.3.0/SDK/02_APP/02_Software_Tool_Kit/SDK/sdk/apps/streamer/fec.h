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
#ifndef FEC_API_H
#define FEC_API_H

#include "fec_layout_local.h"

#ifndef HANDLE
typedef void* HANDLE;
#endif

typedef struct
{
	HANDLE 					vsrc_handle;
	VMF_FEC_LYT_CONFIG_T* 	lyt_config;
	unsigned int 			isp_index;
	unsigned int 			input_width;
	unsigned int 			input_height;
	unsigned int 			output_width;
	unsigned int 			output_height;
	unsigned int 			init_fec_mode;
	unsigned int 			init_fec_app_type;
	unsigned int 			bEisEnable;
} fec_init_option;

int fec_init(HANDLE* fec_handle, fec_init_option* init_opt);

void fec_init_def_cell(void* front_config, unsigned int app_mode, unsigned int fec_mode, unsigned int bEisEnable);

void fec_release_def_cell();

void fec_load_config();

int fec_do_msg(HANDLE fec_handle, void* data);

int fec_change_output_size(HANDLE fec_handle, int output_width, int output_height);

void fec_release(HANDLE fec_handle);

int fec_set_output_size(HANDLE fec_handle);

void get_dual_config();

void set_gtr_dual_lens_cfg(VMF_ISP_GTR_CONFIG_T dual_config[2]);

int fec_get_mode(HANDLE fec_handle);

void fec_dual_sensor_compensation(unsigned int* bSenComp);

int fec_check_pt();

int update_fec_pt( char* dat_path);

void set_eis(VMF_EIS_INIT_T* ptEisInit);

unsigned int get_eis_image_type(void);

#endif
