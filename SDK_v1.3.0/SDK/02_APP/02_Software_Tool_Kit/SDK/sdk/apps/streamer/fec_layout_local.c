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
#include "fec_layout_local.h"
#include "fec_config.h"

extern FECDefValue gFecDefValue;

int set_layout_360video_pano_360fe(VMF_VSRC_HANDLE_T* handle, VMF_FEC_LYT_CONFIG_T* lyt_config, VMF_FEC_CELL_CONFIG_T* cell_configs)
{
	lyt_config->dwClearBackColor = 0x80800000;
	Video360P360FE* ptV360_360fe = &(gFecDefValue.video360_p360fe);

	//! setup layout
	int customize_layout_idx = -1;

	if(lyt_config->dwOutputId == 0)
	{
		if(ptV360_360fe->customize_layout[0]) customize_layout_idx = 0;
	}
	else
	{
		if(ptV360_360fe->customize_layout[1]) customize_layout_idx = 1;
	}


	switch(customize_layout_idx)
	{
		case 0:
		case 1: {
			unsigned int rectangle[2][2];
			unsigned int offset[2][2];			
			//printf("[%s]: Use customize layout.\n", __func__);
			rectangle[0][0] = ptV360_360fe->top_width[customize_layout_idx];
			rectangle[0][1] = ptV360_360fe->top_height[customize_layout_idx];
			rectangle[1][0] = ptV360_360fe->bottom_width[customize_layout_idx];
			rectangle[1][1] = ptV360_360fe->bottom_height[customize_layout_idx];

			offset[0][0] = ptV360_360fe->top_x[customize_layout_idx];
			offset[0][1] = ptV360_360fe->top_y[customize_layout_idx];
			offset[1][0] = ptV360_360fe->bottom_x[customize_layout_idx];
			offset[1][1] = ptV360_360fe->bottom_y[customize_layout_idx];
			return VMF_FEC_LYT_Double_Customize(handle, lyt_config, cell_configs, (const unsigned int (*)[2])rectangle, (const unsigned int (*)[2])offset);
		}
		default:
			//printf("[%s]: Use default layout.\n", __func__);
			return VMF_FEC_LYT_Double_Horizontal(handle, lyt_config, cell_configs);
	}
}

int set_layout_360video_pano_180v(VMF_VSRC_HANDLE_T* handle, VMF_FEC_LYT_CONFIG_T* lyt_config, VMF_FEC_CELL_CONFIG_T* cell_configs)
{
	lyt_config->dwClearBackColor = 0x80800000;
	Video360P180V* ptV360_180v = &(gFecDefValue.video360_p180v);

	//! setup layout
	int customize_layout_idx = -1;

	if(lyt_config->dwOutputId == 0)
	{
		if(ptV360_180v->customize_layout[0]) customize_layout_idx = 0;
	}
	else
	{
		if(ptV360_180v->customize_layout[1]) customize_layout_idx = 1;
	}

	switch(customize_layout_idx)
	{
		case 0:
		case 1: {
			const unsigned int rectangle[2][2] = {
				{ptV360_180v->left_width[customize_layout_idx], ptV360_180v->left_height[customize_layout_idx]},
				{ptV360_180v->right_width[customize_layout_idx], ptV360_180v->right_height[customize_layout_idx]}
			};
			const unsigned int offset[2][2] = {
				{ptV360_180v->left_x[customize_layout_idx], ptV360_180v->left_y[customize_layout_idx]},
				{ptV360_180v->right_x[customize_layout_idx], ptV360_180v->right_y[customize_layout_idx]}
			};
			return VMF_FEC_LYT_Double_Customize(handle, lyt_config, cell_configs, rectangle, offset);
		}
		default:
			//printf("[%s]: Use default layout.\n", __func__);
			return VMF_FEC_LYT_Double_Vertical(handle, lyt_config, cell_configs);
	}
}

int get_default_dual360(VMF_VSRC_FEC_INIT_CONFIG_T* ptFecInitCfg, unsigned int index, VMF_FEC_DUAL_OUTPUT_TYPE * pDualOutputType )
{
	VMF_FEC_DUAL_LENS_CONFIG_T* dual_config = (VMF_FEC_DUAL_LENS_CONFIG_T*)(ptFecInitCfg->ptFecConfig);
	dual_config->fPan = gFecDefValue.dual_pan[index];
	dual_config->fTilt = gFecDefValue.dual_tilt[index];
    dual_config->fSpin = gFecDefValue.dual_spin[index];
	dual_config->fZoom = gFecDefValue.dual_zoom[index];
	dual_config->fFocalLength = gFecDefValue.dual_focal_length[index];
	dual_config->fDstOffsetX = gFecDefValue.dst_offset_x[index];
	dual_config->fDstOffsetY = gFecDefValue.dst_offset_y[index];
	dual_config->fDstXYRatio = gFecDefValue.dst_xy_ratio[index];
	dual_config->eLensType = gFecDefValue.dual_lens_type[index];
	dual_config->dwBlendingWidth = gFecDefValue.blending_width;
	dual_config->dwOutRadius = gFecDefValue.dual_dst_radius[index];
	dual_config->dwSrcRadius = gFecDefValue.dual_src_radius[index];
	dual_config->pfHomographyMatrix = gFecDefValue.dual_homography_matrix[index];
	dual_config->fVerCvxRatio = gFecDefValue.dual_convex_ratio_v[index];
	dual_config->fHorCvxRatio = gFecDefValue.dual_convex_ratio_h[index];
	dual_config->fDepthRatio = gFecDefValue.dual_depth_ratio[index];
	dual_config->bPerspectiveMatrixEn = gFecDefValue.dual_perspective_matrix_en[index];
	dual_config->pfPerspectiveMatrix = gFecDefValue.dual_perspective_matrix[index];
	*pDualOutputType = gFecDefValue.output_type;

	switch (gFecDefValue.output_type) {
		case VMF_FEC_DUAL_VIDEO_360:	// dual lens 360
		case VMF_FEC_DUAL_VIDEO_RS_ORIGINAL:
		case VMF_FEC_DUAL_VIDEO_360_ENLARGE:
			dual_config->eModeType = (index == 0)?VMF_FEC_MODE_DUAL_LENS_0:VMF_FEC_MODE_DUAL_LENS_1;
			break;
		case VMF_FEC_DUAL_VIDEO_P180_UP_DOWN:	// dual lens up/down layout (all FEC modes)
		case VMF_FEC_DUAL_VIDEO_1O_UP_DOWN:
			dual_config->eModeType = gFecDefValue.fec_mode[index];
			break;
		case VMF_FEC_DUAL_VIDEO_P180_CYLINDER:   
			dual_config->eModeType = VMF_FEC_MODE_PANO_180_CYLINDER;
			break;
		default: 
			return -1;
	}
	return 0;
}
