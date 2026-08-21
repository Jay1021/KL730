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
#define _GNU_SOURCE  //For fixed warning: implicit declaration of function 'getline'
#include <stdio.h>
#include <stdbool.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/stat.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>

#include "fec_config.h"
#include "fec_layout_local.h"
#include <iniparser.h>


#define FEC_CONFIG_PATH    "fec_conf.ini"              //! config file of fec layout parameters
char* fec_calibrate_path = "fec_calibrate.ini";         //! config file of fec calibration parameters

FECDefValue gFecDefValue;	

VMF_FEC_CELL_CONFIG_T* init_fec_cell_ori(unsigned int fec_app_type, unsigned int bEisEnable)
{
	VMF_FEC_CELL_CONFIG_T* ori_cell = calloc(1, sizeof(VMF_FEC_CELL_CONFIG_T));
	VMF_FEC_ORIG_CONFIG_T* ori_config = calloc(1, sizeof(VMF_FEC_ORIG_CONFIG_T));

	ori_config->fZoom = gFecDefValue.orig_zoom;
	ori_config->dwSrcRadius = gFecDefValue.orig_src_radius;
	ori_config->dwOutRadius = gFecDefValue.orig_dst_radius;
	ori_config->eAppType = (VMF_FEC_APP_TYPE)fec_app_type;
	ori_config->fVerCvxRatio = gFecDefValue.orig_convex_ratio_v;
	ori_config->fHorCvxRatio = gFecDefValue.orig_convex_ratio_h;
	ori_config->fDepthRatio = gFecDefValue.orig_depth_ratio;
	ori_cell->eFecMode = VMF_FEC_COEF_MODE_ORIG;
	ori_cell->pFecConfig = (void*)ori_config;
	ori_cell->bEisMode = bEisEnable;
	memcpy(&ori_config->tExtraPt, &gFecDefValue.orig_extra_pt, sizeof(Extra_PT));
	return ori_cell;
}

VMF_FEC_CELL_CONFIG_T* init_fec_cell_ldc()
{
	VMF_FEC_CELL_CONFIG_T* ldc_cell = calloc(1, sizeof(VMF_FEC_CELL_CONFIG_T));
	VMF_FEC_LDC_CONFIG_T* ldc_config = calloc(1, sizeof(VMF_FEC_LDC_CONFIG_T));

	ldc_config->fZoom = gFecDefValue.tLdc.fZoom;
	ldc_config->afLDCCoef[0] = gFecDefValue.tLdc.afLDCCoef[0];
	ldc_config->afLDCCoef[1] = gFecDefValue.tLdc.afLDCCoef[1];
	ldc_config->afLDCCoef[2] = gFecDefValue.tLdc.afLDCCoef[2];
	ldc_config->fLDCCrvMax   = gFecDefValue.tLdc.fLDCCurveMax;
	ldc_config->fVerCvxRatio = gFecDefValue.tLdc.fConvxRatioV;
	ldc_config->fHorCvxRatio = gFecDefValue.tLdc.fConvxRatioH;
	ldc_config->fDepthRatio  = gFecDefValue.tLdc.fDepthRatio;
	ldc_cell->eFecMode = VMF_FEC_COEF_MODE_LDC;
	ldc_cell->pFecConfig = (void *)ldc_config;
	return ldc_cell;
}

VMF_FEC_CELL_CONFIG_T* init_fec_cell_360(VMF_FEC_MODE_TYPE fec_mode, unsigned int fec_app_type, unsigned int bEisEnable)
{
	VMF_FEC_CELL_CONFIG_T* p360_cell = calloc(1, sizeof(VMF_FEC_CELL_CONFIG_T));
	VMF_FEC_P360_CONFIG_T* p360_cfg = calloc(1, sizeof(VMF_FEC_P360_CONFIG_T));

	p360_cfg->fTilt = gFecDefValue.p360_tilt;
	p360_cfg->fZoom = gFecDefValue.p360_zoom;
	p360_cfg->fFocalLength = gFecDefValue.p360_focal;
	p360_cfg->eModeType = fec_mode;
	p360_cfg->eLensType = gFecDefValue.lens_type;
	p360_cfg->eAppType = (VMF_FEC_APP_TYPE)fec_app_type;
	p360_cfg->fVerCvxRatio = gFecDefValue.p360_convex_ratio_v;
	p360_cfg->fHorCvxRatio = gFecDefValue.p360_convex_ratio_h;
	p360_cfg->fDepthRatio = gFecDefValue.p360_depth_ratio;
	p360_cfg->dwOutRadius = gFecDefValue.p360_dst_radius;
	p360_cell->eFecMode = VMF_FEC_COEF_MODE_P360;
	p360_cell->pFecConfig = (void*)p360_cfg;
	p360_cell->bEisMode = bEisEnable;
	return p360_cell;
}

VMF_FEC_CELL_CONFIG_T* init_fec_cell_180a()
{
	VMF_FEC_CELL_CONFIG_T* cell_180a = calloc(1, sizeof(VMF_FEC_CELL_CONFIG_T));
	VMF_FEC_P180_CONFIG_T* p180a_cfg = calloc(1, sizeof(VMF_FEC_P180_CONFIG_T));

	p180a_cfg->fTilt = gFecDefValue.p180a_tilt;
	p180a_cfg->fZoom = gFecDefValue.p180a_zoom;
	p180a_cfg->fFocalLength = gFecDefValue.p180a_focal;
	p180a_cfg->eModeType = VMF_FEC_MODE_PANO_180_ALL_DIRECTION;
	p180a_cfg->fDstOffsetX = gFecDefValue.p180_dst_offset_x;
	p180a_cfg->fDstOffsetY = gFecDefValue.p180_dst_offset_y;
	p180a_cfg->fDstXYRatio = gFecDefValue.p180_dst_xy_ratio;
	p180a_cfg->dwSrcRadius = gFecDefValue.p180_src_radius;
	p180a_cfg->dwOutRadius = gFecDefValue.p180_dst_radius;
	p180a_cfg->eLensType = gFecDefValue.lens_type;
	p180a_cfg->fSpin = gFecDefValue.p180a_spin;
	p180a_cfg->fVerCvxRatio = gFecDefValue.p180_convex_ratio_v;
	p180a_cfg->fHorCvxRatio = gFecDefValue.p180_convex_ratio_h;
	p180a_cfg->fDepthRatio = gFecDefValue.p180_depth_ratio;
	p180a_cfg->pdwCurveLut = gFecDefValue.pdwCurveLut;
	cell_180a->eFecMode = VMF_FEC_COEF_MODE_P180;
	cell_180a->pFecConfig = (void*)p180a_cfg;
	memcpy(&p180a_cfg->tExtraPt, &gFecDefValue.p180a_extra_pt, sizeof(Extra_PT));
	return cell_180a;
}

VMF_FEC_CELL_CONFIG_T* init_fec_cell_180o(unsigned int bEisEnable)
{
	VMF_FEC_CELL_CONFIG_T* cell_180o = calloc(1, sizeof(VMF_FEC_CELL_CONFIG_T));
	VMF_FEC_P180_CONFIG_T* p180o_cfg = calloc(1, sizeof(VMF_FEC_P180_CONFIG_T));

	p180o_cfg->fTilt = gFecDefValue.p180o_tilt;
	p180o_cfg->fZoom = gFecDefValue.p180o_zoom;
	p180o_cfg->fFocalLength = gFecDefValue.p180o_focal;
	p180o_cfg->eModeType = VMF_FEC_MODE_PANO_180_ONE_DIRECTION;
	p180o_cfg->fDstOffsetX = gFecDefValue.p180_dst_offset_x;
	p180o_cfg->fDstOffsetY = gFecDefValue.p180_dst_offset_y;
	p180o_cfg->fDstXYRatio = gFecDefValue.p180_dst_xy_ratio;
	p180o_cfg->dwSrcRadius = gFecDefValue.p180_src_radius;
	p180o_cfg->dwOutRadius = gFecDefValue.p180_dst_radius;
	p180o_cfg->eLensType = gFecDefValue.lens_type;
	p180o_cfg->fSpin = gFecDefValue.p180o_spin;
	p180o_cfg->fVerCvxRatio = gFecDefValue.p180_convex_ratio_v;
	p180o_cfg->fHorCvxRatio = gFecDefValue.p180_convex_ratio_h;
	p180o_cfg->fDepthRatio = gFecDefValue.p180_depth_ratio;
	cell_180o->eFecMode = VMF_FEC_COEF_MODE_P180;
	cell_180o->pFecConfig = (void*)p180o_cfg;
	cell_180o->bEisMode = bEisEnable;
	memcpy(&p180o_cfg->tExtraPt, &gFecDefValue.p180o_extra_pt, sizeof(Extra_PT));
	return cell_180o;
}

VMF_FEC_CELL_CONFIG_T* init_fec_cell_180m()
{
	VMF_FEC_CELL_CONFIG_T* cell_180m = calloc(1, sizeof(VMF_FEC_CELL_CONFIG_T));
	VMF_FEC_P180_CONFIG_T* p180m_cfg = calloc(1, sizeof(VMF_FEC_P180_CONFIG_T));

	p180m_cfg->fTilt          = gFecDefValue.p180m_tilt;
	p180m_cfg->fZoom          = gFecDefValue.p180m_zoom;
	p180m_cfg->fFocalLength   = gFecDefValue.p180m_focal;

	p180m_cfg->eModeType = VMF_FEC_MODE_PANO_180_MERCATOR;

	p180m_cfg->fDstOffsetX = gFecDefValue.p180_dst_offset_x;
	p180m_cfg->fDstOffsetY = gFecDefValue.p180_dst_offset_y;
	p180m_cfg->fDstXYRatio = gFecDefValue.p180_dst_xy_ratio;
	p180m_cfg->dwSrcRadius = gFecDefValue.p180_src_radius;
	p180m_cfg->dwOutRadius = gFecDefValue.p180_dst_radius;
	p180m_cfg->eLensType   = gFecDefValue.lens_type;
	p180m_cfg->fSpin       = gFecDefValue.p180m_spin;
	p180m_cfg->fVerCvxRatio = gFecDefValue.p180_convex_ratio_v;
	p180m_cfg->fHorCvxRatio = gFecDefValue.p180_convex_ratio_h;
	p180m_cfg->fDepthRatio = gFecDefValue.p180_depth_ratio;

	cell_180m->eFecMode = VMF_FEC_COEF_MODE_P180;
	cell_180m->pFecConfig = (void*)p180m_cfg;

	return cell_180m;
}

VMF_FEC_CELL_CONFIG_T* init_fec_cell_180one_line()
{
	VMF_FEC_CELL_CONFIG_T* cell_180one_line = calloc(1, sizeof(VMF_FEC_CELL_CONFIG_T));
	VMF_FEC_P180_CONFIG_T* p180one_line = calloc(1, sizeof(VMF_FEC_P180_CONFIG_T));

	p180one_line->eModeType = VMF_FEC_MODE_ONELINE;
	p180one_line->eLensType   = VMF_FEC_LENS_NODISTORT;
	p180one_line->fDstXYRatio = gFecDefValue.p180one_line_dst_xy_ratio;
	p180one_line->fHorCvxRatio = gFecDefValue.p180one_line_convex_ratio_h;

	cell_180one_line->eFecMode = VMF_FEC_COEF_MODE_P180;
	cell_180one_line->pFecConfig = (void*)p180one_line;

	return cell_180one_line;
}

VMF_FEC_CELL_CONFIG_T* init_fec_cell_180c()
{
	VMF_FEC_CELL_CONFIG_T* cell_180c = calloc(1, sizeof(VMF_FEC_CELL_CONFIG_T));
	VMF_FEC_P180_CONFIG_T* p180c_cfg = calloc(1, sizeof(VMF_FEC_P180_CONFIG_T));

    p180c_cfg->fTilt          = gFecDefValue.p180c_tilt;
	p180c_cfg->fZoom          = gFecDefValue.p180c_zoom;
	p180c_cfg->fFocalLength   = gFecDefValue.p180c_focal;

	p180c_cfg->eModeType = VMF_FEC_MODE_PANO_180_CYLINDER;

	p180c_cfg->fDstOffsetX = gFecDefValue.p180_dst_offset_x;
	p180c_cfg->fDstOffsetY = gFecDefValue.p180_dst_offset_y;
	p180c_cfg->fDstXYRatio = gFecDefValue.p180_dst_xy_ratio;
	p180c_cfg->dwSrcRadius = gFecDefValue.p180_src_radius;
	p180c_cfg->dwOutRadius = gFecDefValue.p180_dst_radius;
	p180c_cfg->eLensType   = gFecDefValue.lens_type;
	p180c_cfg->fSpin       = gFecDefValue.p180c_spin;
	p180c_cfg->fVerCvxRatio = gFecDefValue.p180_convex_ratio_v;
	p180c_cfg->fHorCvxRatio = gFecDefValue.p180_convex_ratio_h;
	p180c_cfg->fDepthRatio = gFecDefValue.p180_depth_ratio;

	cell_180c->eFecMode = VMF_FEC_COEF_MODE_P180;
	cell_180c->pFecConfig = (void*)p180c_cfg;

	return cell_180c;
}

VMF_FEC_CELL_CONFIG_T* init_fec_cell_180w(unsigned int bEisEnable)
{
	VMF_FEC_CELL_CONFIG_T* cell_180w = calloc(1, sizeof(VMF_FEC_CELL_CONFIG_T));
	VMF_FEC_P180_CONFIG_T* p180w_cfg = calloc(1, sizeof(VMF_FEC_P180_CONFIG_T));

    p180w_cfg->fTilt          = gFecDefValue.p180w_tilt;
	p180w_cfg->fZoom          = gFecDefValue.p180w_zoom;
	p180w_cfg->fFocalLength   = gFecDefValue.p180w_focal;
	p180w_cfg->fRectCurvature = gFecDefValue.p180w_curvature;
	p180w_cfg->fRectSlope     = gFecDefValue.p180w_slope;
	p180w_cfg->fSpin          = gFecDefValue.p180w_spin;

	p180w_cfg->eModeType = VMF_FEC_MODE_PANO_180_WPERS;

	p180w_cfg->fDstOffsetX = gFecDefValue.p180_dst_offset_x;
	p180w_cfg->fDstOffsetY = gFecDefValue.p180_dst_offset_y;
	p180w_cfg->fDstXYRatio = gFecDefValue.p180_dst_xy_ratio;
	p180w_cfg->dwSrcRadius = gFecDefValue.p180_src_radius;
	p180w_cfg->dwOutRadius = gFecDefValue.p180_dst_radius;
	p180w_cfg->eLensType   = gFecDefValue.lens_type;
	p180w_cfg->fVerCvxRatio = gFecDefValue.p180_convex_ratio_v;
	p180w_cfg->fHorCvxRatio = gFecDefValue.p180_convex_ratio_h;
	p180w_cfg->fDepthRatio = gFecDefValue.p180_depth_ratio;

	cell_180w->bEisMode   = bEisEnable;
	cell_180w->eFecMode   = VMF_FEC_COEF_MODE_P180;
	cell_180w->pFecConfig = (void*)p180w_cfg;

	return cell_180w;
}

void load_fec_cell_4r(void* cells, int app_type, unsigned int bEisEnable)
{
	int i;
	VMF_FEC_CELL_CONFIG_T* m4r_cells = (VMF_FEC_CELL_CONFIG_T*)cells;
	VMF_FEC_PTZ_CONFIG_T* ptz_cfg = NULL;
	if (VMF_FEC_APP_WALL == app_type) {
		for (i = 0 ; i < 4 ; i++) {
            ptz_cfg = m4r_cells[i].pFecConfig;
			ptz_cfg->fPan = gFecDefValue.m4r_pan_wall[i];
			ptz_cfg->fTilt = gFecDefValue.m4r_tilt_wall[i];
			ptz_cfg->fZoom = gFecDefValue.m4r_zoom[i];
			ptz_cfg->fFocalLength = gFecDefValue.m4r_focal;
			ptz_cfg->eLensType = gFecDefValue.lens_type;
			ptz_cfg->eAppType = app_type;
			ptz_cfg->pdwCurveLut = gFecDefValue.pdwCurveLut;
			memcpy(&ptz_cfg->tExtraPt, &gFecDefValue.m4r_extra_pt[i], sizeof(Extra_PT));
			if (ptz_cfg->tExtraPt.bExtraPtEn && (ptz_cfg->fPan || ptz_cfg->fTilt)) {
				printf("[4r] Pan and tilt should be zero while using extra PT. \n");
				ptz_cfg->fPan = ptz_cfg->fTilt = 0;
			}
			m4r_cells[i].eFecMode = VMF_FEC_COEF_MODE_PTZ;
			m4r_cells[i].bEisMode = (bEisEnable)?gFecDefValue.m4r_eis_enable[i]:0;
		}
	} else {
		for (i = 0 ; i < 4 ; i++) {
            ptz_cfg = m4r_cells[i].pFecConfig; 
			ptz_cfg->fPan = gFecDefValue.m4r_pan[i];
			ptz_cfg->fTilt = gFecDefValue.m4r_tilt[i];
			ptz_cfg->fZoom = gFecDefValue.m4r_zoom[i];
			ptz_cfg->fFocalLength = gFecDefValue.m4r_focal;
			ptz_cfg->eLensType = gFecDefValue.lens_type;
			ptz_cfg->eAppType = app_type;
			ptz_cfg->pdwCurveLut = gFecDefValue.pdwCurveLut;
			memcpy(&ptz_cfg->tExtraPt, &gFecDefValue.m4r_extra_pt[i], sizeof(Extra_PT));
			if (ptz_cfg->tExtraPt.bExtraPtEn && (ptz_cfg->fPan || ptz_cfg->fTilt)) {
				printf("[4r] Pan and tilt should be zero while using extra PT. \n");
				ptz_cfg->fPan = ptz_cfg->fTilt = 0;
			}
			m4r_cells[i].eFecMode = VMF_FEC_COEF_MODE_PTZ;
			m4r_cells[i].bEisMode = (bEisEnable)?gFecDefValue.m4r_eis_enable[i]:0;
		}
	}
}

VMF_FEC_CELL_CONFIG_T* init_fec_cell_4r(unsigned int fec_app_type, unsigned int bEisEnable)
{
	VMF_FEC_CELL_CONFIG_T* m4r_cells = calloc(1, sizeof(VMF_FEC_CELL_CONFIG_T)*4);

    for (int i=0; i<4; i++) {        
	    VMF_FEC_PTZ_CONFIG_T* ptz_cfg = calloc(1, sizeof(VMF_FEC_PTZ_CONFIG_T));
        m4r_cells[i].pFecConfig = ptz_cfg;
    }
	//! ceil, tabl
	load_fec_cell_4r(m4r_cells, (int)fec_app_type, bEisEnable);

	return m4r_cells;
}

VMF_FEC_CELL_CONFIG_T* init_fec_cell_1p2r()
{
	int i;
	VMF_FEC_CELL_CONFIG_T* cell_1p2r = calloc(1, sizeof(VMF_FEC_CELL_CONFIG_T)*3);
	VMF_FEC_P180_CONFIG_T* p180a_cfg = calloc(1, sizeof(VMF_FEC_P180_CONFIG_T));

	p180a_cfg->fZoom = gFecDefValue.p180a_zoom;
	p180a_cfg->fFocalLength = gFecDefValue.p180a_focal;
	p180a_cfg->eModeType = VMF_FEC_MODE_PANO_180_ALL_DIRECTION;
	p180a_cfg->fDstOffsetX = gFecDefValue.p180_dst_offset_x;
	p180a_cfg->fDstOffsetY = gFecDefValue.p180_dst_offset_y;
	p180a_cfg->fDstXYRatio = gFecDefValue.p180_dst_xy_ratio;
	p180a_cfg->dwSrcRadius = gFecDefValue.p180_src_radius;
	p180a_cfg->dwOutRadius = gFecDefValue.p180_dst_radius;
	p180a_cfg->eLensType = gFecDefValue.lens_type;
	p180a_cfg->fVerCvxRatio = gFecDefValue.p180_convex_ratio_v;
	p180a_cfg->fHorCvxRatio = gFecDefValue.p180_convex_ratio_h;
	p180a_cfg->fDepthRatio = gFecDefValue.p180_depth_ratio;
	p180a_cfg->pdwCurveLut = gFecDefValue.pdwCurveLut;
	cell_1p2r[0].eFecMode = VMF_FEC_COEF_MODE_P180;
	cell_1p2r[0].pFecConfig = (void*)p180a_cfg;	

	//! wall
	for (i = 0 ; i < 2 ; i++) {
        VMF_FEC_PTZ_CONFIG_T* ptz_cfg = calloc(1, sizeof(VMF_FEC_PTZ_CONFIG_T));
		ptz_cfg->fPan = gFecDefValue.m4r_pan_wall[i];
		ptz_cfg->fTilt = gFecDefValue.m4r_tilt_wall[i];
		ptz_cfg->fZoom = gFecDefValue.m4r_zoom[i];
		ptz_cfg->fFocalLength = gFecDefValue.m4r_focal;
		ptz_cfg->eAppType = VMF_FEC_APP_WALL;
		ptz_cfg->pdwCurveLut = gFecDefValue.pdwCurveLut;
		memcpy(&ptz_cfg->tExtraPt, &gFecDefValue.m4r_extra_pt[i], sizeof(Extra_PT));
		if (ptz_cfg->tExtraPt.bExtraPtEn && (ptz_cfg->fPan || ptz_cfg->fTilt)) {
			printf("[1p2r] Pan and tilt should be zero while using extra PT. \n");
			ptz_cfg->fPan = ptz_cfg->fTilt = 0;
		}

		cell_1p2r[i+1].eFecMode = VMF_FEC_COEF_MODE_PTZ;
		cell_1p2r[i+1].pFecConfig = ptz_cfg;	
	}	
	return cell_1p2r;
}

void load_fec_cell_1o3r(void* cells, int app_type)
{
	int i;
	VMF_FEC_CELL_CONFIG_T* cell_1o3r = (VMF_FEC_CELL_CONFIG_T*)cells;
    VMF_FEC_PTZ_CONFIG_T* ptz_cfg = NULL;
    
	if (VMF_FEC_APP_WALL == app_type) {
		for (i = 0 ; i < 3 ; i++) {
            ptz_cfg = cell_1o3r[i+1].pFecConfig;
			ptz_cfg->fPan = gFecDefValue.m4r_pan_wall[i];
			ptz_cfg->fTilt = gFecDefValue.m4r_tilt_wall[i];
			ptz_cfg->fZoom = gFecDefValue.m4r_zoom[i];
			ptz_cfg->fFocalLength = gFecDefValue.m4r_focal;
			ptz_cfg->eAppType = app_type;
			memcpy(&ptz_cfg->tExtraPt, &gFecDefValue.m4r_extra_pt[i], sizeof(Extra_PT));
			if (ptz_cfg->tExtraPt.bExtraPtEn && (ptz_cfg->fPan || ptz_cfg->fTilt)) {
				printf("[1o3r] Pan and tilt should be zero while using extra PT. \n");
				ptz_cfg->fPan = ptz_cfg->fTilt = 0;
			}
			cell_1o3r[i+1].eFecMode = VMF_FEC_COEF_MODE_PTZ;
		}
	} else {
		for (i = 0 ; i < 3 ; i++) {
            ptz_cfg = cell_1o3r[i+1].pFecConfig;
			ptz_cfg->fPan = gFecDefValue.m4r_pan[i];
			ptz_cfg->fTilt = gFecDefValue.m4r_tilt[i];
			ptz_cfg->fZoom = gFecDefValue.m4r_zoom[i];
			ptz_cfg->fFocalLength = gFecDefValue.m4r_focal;
			ptz_cfg->eLensType = gFecDefValue.lens_type;
			ptz_cfg->eAppType = app_type;
			memcpy(&ptz_cfg->tExtraPt, &gFecDefValue.m4r_extra_pt[i], sizeof(Extra_PT));
			if (ptz_cfg->tExtraPt.bExtraPtEn && (ptz_cfg->fPan || ptz_cfg->fTilt)) {
				printf("[1o3r] Pan and tilt should be zero while using extra PT. \n");
				ptz_cfg->fPan = ptz_cfg->fTilt = 0;
			}
			cell_1o3r[i+1].eFecMode = VMF_FEC_COEF_MODE_PTZ;			
		}
	}
}

VMF_FEC_CELL_CONFIG_T* init_fec_cell_1o3r(unsigned int fec_app_type)
{
	VMF_FEC_CELL_CONFIG_T* cell_1o3r = calloc(1, sizeof(VMF_FEC_CELL_CONFIG_T)*4);

	cell_1o3r[0].eFecMode = VMF_FEC_COEF_MODE_ORIG;
	cell_1o3r[0].pFecConfig = NULL;

    for (int i=0; i<3; i++) {        
	    VMF_FEC_PTZ_CONFIG_T* ptz_cfg = calloc(1, sizeof(VMF_FEC_PTZ_CONFIG_T));
        cell_1o3r[i+1].pFecConfig = ptz_cfg;
    }
	//! ceil, tabl
	load_fec_cell_1o3r(cell_1o3r, (int)fec_app_type);

	return cell_1o3r;	
}

void load_fec_cell_1r(void* cells, int app_type, unsigned int bEisEnable)
{
	VMF_FEC_CELL_CONFIG_T* m1r_cell = (VMF_FEC_CELL_CONFIG_T*)cells;
	VMF_FEC_PTZ_CONFIG_T* ptz_cfg = m1r_cell->pFecConfig;
    
	if(VMF_FEC_APP_WALL == app_type) {
		ptz_cfg->fPan = gFecDefValue.m1r_pan_wall;
		ptz_cfg->fTilt = gFecDefValue.m1r_tilt_wall;
	}
	else {
		ptz_cfg->fTilt = gFecDefValue.m1r_tilt;
	}
	ptz_cfg->fZoom = gFecDefValue.m1r_zoom;
	ptz_cfg->fFocalLength = gFecDefValue.m1r_focal;
	ptz_cfg->eLensType = gFecDefValue.lens_type;
	ptz_cfg->eAppType = app_type;
	ptz_cfg->fDstRotate = gFecDefValue.m1r_dst_rotate;
	memcpy(&ptz_cfg->tExtraPt, &gFecDefValue.m1r_extra_pt, sizeof(Extra_PT));
	ptz_cfg->fVerCvxRatio = gFecDefValue.m1r_convex_ratio_v;
	ptz_cfg->fHorCvxRatio = gFecDefValue.m1r_convex_ratio_h;
	ptz_cfg->fDepthRatio = gFecDefValue.m1r_depth_ratio;
	ptz_cfg->pdwCurveLut = gFecDefValue.pdwCurveLut;
	ptz_cfg->dwSrcRadius = gFecDefValue.m1r_src_radius;
	ptz_cfg->dwOutRadius = gFecDefValue.m1r_dst_radius;

	m1r_cell[0].eFecMode = VMF_FEC_COEF_MODE_PTZ;
	m1r_cell[0].bEisMode= bEisEnable;
}

VMF_FEC_CELL_CONFIG_T* init_fec_cell_1r(unsigned int fec_app_type, unsigned int bEisEnable)
{
	VMF_FEC_CELL_CONFIG_T* m1r_cell = calloc(1, sizeof(VMF_FEC_CELL_CONFIG_T));
	VMF_FEC_PTZ_CONFIG_T* ptz_cfg = calloc(1, sizeof(VMF_FEC_PTZ_CONFIG_T));
    m1r_cell->pFecConfig = ptz_cfg;
    
	//! ceil, tabl
	load_fec_cell_1r(m1r_cell, (int) fec_app_type, bEisEnable);
	return m1r_cell;	
}

VMF_FEC_CELL_CONFIG_T* init_fec_cell_360video_360fe(unsigned int fec_app_type)
{
	VMF_FEC_CELL_CONFIG_T* cell_360fe = calloc(1, sizeof(VMF_FEC_CELL_CONFIG_T));
	VMF_FEC_P360_CONFIG_T* p360_cfg = calloc(1, sizeof(VMF_FEC_P360_CONFIG_T));

	Video360P360FE* ptV360_360fe = &(gFecDefValue.video360_p360fe);
	p360_cfg->fPan = ptV360_360fe->pan;
	p360_cfg->fTilt = ptV360_360fe->tilt;
	p360_cfg->fZoom = ptV360_360fe->zoom;
	p360_cfg->fFocalLength = ptV360_360fe->focal;
	p360_cfg->eModeType = VMF_FEC_MODE_PANO_360_FULL_EQUIRECT;
	p360_cfg->eLensType = gFecDefValue.lens_type;
	p360_cfg->eAppType = (VMF_FEC_APP_TYPE)fec_app_type;
	cell_360fe->eFecMode = VMF_FEC_COEF_MODE_P360;
	cell_360fe->pFecConfig = (void*)p360_cfg;

	return cell_360fe;
}

VMF_FEC_CELL_CONFIG_T* init_fec_cell_360video_p180()
{
	VMF_FEC_CELL_CONFIG_T* cell_p180 = calloc(1, sizeof(VMF_FEC_CELL_CONFIG_T));
	VMF_FEC_P180_CONFIG_T* p180_cfg = calloc(1, sizeof(VMF_FEC_P180_CONFIG_T));

	Video360P180V* ptV360_180v = &(gFecDefValue.video360_p180v);
	p180_cfg->fTilt = ptV360_180v->tilt;
	p180_cfg->fZoom = ptV360_180v->zoom;
	p180_cfg->fFocalLength = ptV360_180v->focal;
	p180_cfg->fDstOffsetX = ptV360_180v->dst_offset_x;
	p180_cfg->fDstOffsetY = ptV360_180v->dst_offset_y;
	p180_cfg->fDstXYRatio = ptV360_180v->dst_xy_ratio;
	p180_cfg->dwSrcRadius = gFecDefValue.p180_src_radius;
	p180_cfg->dwOutRadius = gFecDefValue.p180_dst_radius;
	p180_cfg->eModeType = VMF_FEC_MODE_PANO_180_ONE_DIRECTION;
	p180_cfg->eLensType = gFecDefValue.lens_type;
	// Wall
	cell_p180->eFecMode = VMF_FEC_COEF_MODE_P180;
	cell_p180->pFecConfig = (void*)p180_cfg;

	return cell_p180;	
}

VMF_FEC_CELL_CONFIG_T* init_fec_cell_p360fe(unsigned int fec_app_type)
{
	VMF_FEC_CELL_CONFIG_T* p360fe_cell = calloc(1, sizeof(VMF_FEC_CELL_CONFIG_T));
	VMF_FEC_P360_CONFIG_T* p360_cfg = calloc(1, sizeof(VMF_FEC_P360_CONFIG_T));

	p360_cfg->fTilt = gFecDefValue.p360fe_tilt;
	p360_cfg->fZoom = gFecDefValue.p360fe_zoom;
	p360_cfg->fFocalLength = gFecDefValue.p360fe_focal;
	p360_cfg->eModeType = VMF_FEC_MODE_PANO_360_FULL_EQUIRECT;
	p360_cfg->eLensType = gFecDefValue.lens_type;
	p360_cfg->eAppType = (VMF_FEC_APP_TYPE)fec_app_type;
	p360_cfg->fVerCvxRatio = gFecDefValue.p360fe_convex_ratio_v;
	p360_cfg->fHorCvxRatio = gFecDefValue.p360fe_convex_ratio_h;
	p360_cfg->fDepthRatio = gFecDefValue.p360fe_depth_ratio;
	p360fe_cell->eFecMode = VMF_FEC_COEF_MODE_P360;
	p360fe_cell->pFecConfig = (void*)p360_cfg;
	return p360fe_cell;		
}

VMF_FEC_CELL_CONFIG_T* init_fec_cell_1o1r1p()
{
	VMF_FEC_CELL_CONFIG_T* cell_1o1r1p = calloc(1, sizeof(VMF_FEC_CELL_CONFIG_T)*3);
	VMF_FEC_ORIG_CONFIG_T* ori_config = calloc(1, sizeof(VMF_FEC_ORIG_CONFIG_T));
	VMF_FEC_PTZ_CONFIG_T* ptz_cfg = calloc(1, sizeof(VMF_FEC_PTZ_CONFIG_T));	
	VMF_FEC_P180_CONFIG_T* p180a_cfg = calloc(1, sizeof(VMF_FEC_P180_CONFIG_T));

	ori_config->fZoom = 1.0;
	cell_1o1r1p[0].eFecMode = VMF_FEC_COEF_MODE_ORIG;
	cell_1o1r1p[0].pFecConfig = (void*)ori_config;	

	//! wall
	ptz_cfg->fTilt = gFecDefValue.m1r_tilt_wall;
	ptz_cfg->fZoom = gFecDefValue.m1r_zoom;
	ptz_cfg->fFocalLength = gFecDefValue.m1r_focal;
	ptz_cfg->eLensType = gFecDefValue.lens_type;
	ptz_cfg->eAppType = VMF_FEC_APP_WALL;
	memcpy(&ptz_cfg->tExtraPt, &gFecDefValue.m1r_extra_pt, sizeof(Extra_PT));
	ptz_cfg->fVerCvxRatio = gFecDefValue.m1r_convex_ratio_v;
	ptz_cfg->fHorCvxRatio = gFecDefValue.m1r_convex_ratio_h;
	ptz_cfg->fDepthRatio = gFecDefValue.m1r_depth_ratio;

	if (ptz_cfg->tExtraPt.bExtraPtEn && (ptz_cfg->fPan || ptz_cfg->fTilt)) {
		printf("[1o1r1p] Pan and tilt should be zero while using extra PT. \n");
		ptz_cfg->fPan = ptz_cfg->fTilt = 0;
	}

	cell_1o1r1p[1].eFecMode = VMF_FEC_COEF_MODE_PTZ;
	cell_1o1r1p[1].pFecConfig = ptz_cfg;			

	p180a_cfg->fZoom = 1.0;
	p180a_cfg->fFocalLength = gFecDefValue.p180a_focal;
	p180a_cfg->eModeType = VMF_FEC_MODE_PANO_180_ALL_DIRECTION;
	p180a_cfg->fDstOffsetX = gFecDefValue.p180_dst_offset_x;
	p180a_cfg->fDstOffsetY = gFecDefValue.p180_dst_offset_y;
	p180a_cfg->fDstXYRatio = gFecDefValue.p180_dst_xy_ratio;
	p180a_cfg->dwSrcRadius = gFecDefValue.p180_src_radius;
	p180a_cfg->dwOutRadius = gFecDefValue.p180_dst_radius;
	p180a_cfg->eLensType = gFecDefValue.lens_type;
	p180a_cfg->fVerCvxRatio = gFecDefValue.p180_convex_ratio_v;
	p180a_cfg->fHorCvxRatio = gFecDefValue.p180_convex_ratio_h;
	p180a_cfg->fDepthRatio = gFecDefValue.p180_depth_ratio;
	cell_1o1r1p[2].eFecMode = VMF_FEC_COEF_MODE_P180;
	cell_1o1r1p[2].pFecConfig = (void*)p180a_cfg;	
		
	return 	cell_1o1r1p;
}

VMF_FEC_CELL_CONFIG_T* init_fec_cell_pt()
{
	VMF_FEC_CELL_CONFIG_T* pt_cell = calloc(1, sizeof(VMF_FEC_CELL_CONFIG_T));	
	VMF_FEC_PT_CONFIG_T* pPt_cfg = calloc(1, sizeof(VMF_FEC_PT_CONFIG_T));
	FILE *fpDat = NULL;
	struct stat st;
	
	if(gFecDefValue.pszDatFile) {			
		fpDat = fopen(gFecDefValue.pszDatFile, "r");
		if (fpDat) {
			if (fstat(fileno(fpDat), &st) == 0) {
				pPt_cfg->dwCoeffDataSize = st.st_size;
				pPt_cfg->pCoeffData = calloc(1, st.st_size);
				if(pPt_cfg->pCoeffData) {
					if(fread(pPt_cfg->pCoeffData, pPt_cfg->dwCoeffDataSize, 1, fpDat) != 1) {
						fprintf(stderr, "Read %s failed: %s\n", gFecDefValue.pszDatFile, strerror(errno));
					}
				}
			}else
				fprintf(stderr, "Cannot determine size of %s: %s\n", gFecDefValue.pszDatFile, strerror(errno));
			fclose(fpDat);
            fpDat = NULL;
		}else {
			fprintf(stderr, "Open %s failed: %s\n", gFecDefValue.pszDatFile, strerror(errno));
		}	
	}

	if(gFecDefValue.pszComplexDatFile) {
		fpDat = fopen(gFecDefValue.pszComplexDatFile, "r");
		if (fpDat) {
			if (fstat(fileno(fpDat), &st) == 0) {
				pPt_cfg->dwComplexCoeffDataSize = st.st_size;
				pPt_cfg->pComplexCoeffData = calloc(1, st.st_size);
				if(pPt_cfg->pComplexCoeffData) {
					if(fread(pPt_cfg->pComplexCoeffData, pPt_cfg->dwComplexCoeffDataSize, 1, fpDat) != 1) {
						fprintf(stderr, "Read %s failed: %s\n", gFecDefValue.pszComplexDatFile, strerror(errno));
					}
				}
			}else
				fprintf(stderr, "Cannot determine complex size of %s: %s\n", gFecDefValue.pszComplexDatFile, strerror(errno));
			fclose(fpDat);
            fpDat = NULL;
		}else {
			fprintf(stderr, "Open %s failed: %s\n", gFecDefValue.pszComplexDatFile, strerror(errno));
		}	
	} 

	if(gFecDefValue.pszMrfDatFile) {
		fpDat = fopen(gFecDefValue.pszMrfDatFile, "r");
		if (fpDat) {
			if (fstat(fileno(fpDat), &st) == 0) {
				pPt_cfg->dwMrfCoeffDataSize = st.st_size;
				pPt_cfg->pMrfCoeffData = calloc(1, st.st_size);
				if(pPt_cfg->pMrfCoeffData) {
					if(fread(pPt_cfg->pMrfCoeffData, pPt_cfg->dwMrfCoeffDataSize, 1, fpDat) != 1) {
						fprintf(stderr, "Read %s failed: %s\n", gFecDefValue.pszMrfDatFile, strerror(errno));
					}
				}
			}else
				fprintf(stderr, "Cannot determine mrf size of %s: %s\n", gFecDefValue.pszMrfDatFile, strerror(errno));
			fclose(fpDat);
			fpDat = NULL;
		}else {
			fprintf(stderr, "Open %s failed: %s\n", gFecDefValue.pszMrfDatFile, strerror(errno));
		}		
	}

	pt_cell->eFecMode = VMF_FEC_COEF_MODE_PT;
	pt_cell->pFecConfig = (void*)pPt_cfg;
	return pt_cell;		
}

VMF_FEC_CELL_CONFIG_T* init_fec_cell_1p1r()
{
	VMF_FEC_CELL_CONFIG_T* cell_1p1r = calloc(1, sizeof(VMF_FEC_CELL_CONFIG_T)*2);
	VMF_FEC_P180_CONFIG_T* p180_cfg = calloc(1, sizeof(VMF_FEC_P180_CONFIG_T));
	VMF_FEC_PTZ_CONFIG_T* ptz_cfg = calloc(1, sizeof(VMF_FEC_PTZ_CONFIG_T));	

	P180* pt1p1r_180 = &(gFecDefValue.m1p1r_p180);
	p180_cfg->fZoom = pt1p1r_180->zoom;
	p180_cfg->fFocalLength = pt1p1r_180->focal;
	p180_cfg->fRectCurvature = pt1p1r_180->curvature;
	p180_cfg->fRectSlope = pt1p1r_180->slope;
	p180_cfg->fDstOffsetX = pt1p1r_180->dst_offset_x;
	p180_cfg->fDstOffsetY = pt1p1r_180->dst_offset_y;
	p180_cfg->fDstXYRatio = pt1p1r_180->dst_xy_ratio;
	p180_cfg->dwSrcRadius = gFecDefValue.p180_src_radius;
	p180_cfg->dwOutRadius = gFecDefValue.p180_dst_radius;
	p180_cfg->eModeType = pt1p1r_180->type;
	p180_cfg->eLensType = gFecDefValue.lens_type;
	cell_1p1r[0].eFecMode = VMF_FEC_COEF_MODE_P180;
	cell_1p1r[0].pFecConfig = (void*)p180_cfg;	

	PTZ_R* pt1p1r_1r = &(gFecDefValue.m1p1r_1r);
	ptz_cfg->fPan = pt1p1r_1r->pan;
	ptz_cfg->fTilt = pt1p1r_1r->tilt;
	ptz_cfg->fZoom = pt1p1r_1r->zoom;
	ptz_cfg->fFocalLength = pt1p1r_1r->focal;
	ptz_cfg->fDstOffsetX = pt1p1r_1r->dst_offset_x;
	ptz_cfg->fDstOffsetY = pt1p1r_1r->dst_offset_y;
	ptz_cfg->eLensType = gFecDefValue.lens_type;
	ptz_cfg->eAppType = VMF_FEC_APP_WALL;
	memcpy(&ptz_cfg->tExtraPt, &pt1p1r_1r->extra_pt, sizeof(Extra_PT));
	if (ptz_cfg->tExtraPt.bExtraPtEn && (ptz_cfg->fPan || ptz_cfg->fTilt)) {
		printf("[1p1r] Pan and tilt should be zero while using extra PT. \n");
		ptz_cfg->fPan = ptz_cfg->fTilt = 0;
	}

	cell_1p1r[1].eFecMode = VMF_FEC_COEF_MODE_PTZ;
	cell_1p1r[1].pFecConfig = (void*)ptz_cfg;			
		
	return 	cell_1p1r;
}


void load_fec_cell_2r(void* cells, int app_type, unsigned int bEisEnable)
{
	int i;
	VMF_FEC_CELL_CONFIG_T* m2r_cells = (VMF_FEC_CELL_CONFIG_T*)cells;
	VMF_FEC_PTZ_CONFIG_T* ptz_cfg = NULL;

	if (VMF_FEC_APP_WALL == app_type) {
		for (i = 0 ; i < 2 ; i++) {
            ptz_cfg = m2r_cells[i].pFecConfig;
			ptz_cfg->fPan = gFecDefValue.m2r_pan_wall[i];
			ptz_cfg->fTilt = gFecDefValue.m2r_tilt_wall[i];
			ptz_cfg->fZoom = gFecDefValue.m2r_zoom[i];
			ptz_cfg->fFocalLength = gFecDefValue.m2r_focal;
			ptz_cfg->eLensType = gFecDefValue.lens_type;
			ptz_cfg->eAppType = app_type;
			memcpy(&ptz_cfg->tExtraPt, &gFecDefValue.m2r_extra_pt[i], sizeof(Extra_PT));
			if (ptz_cfg->tExtraPt.bExtraPtEn && (ptz_cfg->fPan || ptz_cfg->fTilt)) {
				printf("[2r] Pan and tilt should be zero while using extra PT. \n");
				ptz_cfg->fPan = ptz_cfg->fTilt = 0;
			}

			m2r_cells[i].eFecMode = VMF_FEC_COEF_MODE_PTZ;
			m2r_cells[i].bEisMode = (bEisEnable)?gFecDefValue.m2r_eis_enable[i]:0;
		}
	} else {
		for (i = 0 ; i < 2 ; i++) {
            ptz_cfg = m2r_cells[i].pFecConfig;
			ptz_cfg->fPan = gFecDefValue.m2r_pan[i];
			ptz_cfg->fTilt = gFecDefValue.m2r_tilt[i];
			ptz_cfg->fZoom = gFecDefValue.m2r_zoom[i];
			ptz_cfg->fFocalLength = gFecDefValue.m2r_focal;
			ptz_cfg->eLensType = gFecDefValue.lens_type;
			ptz_cfg->eAppType = app_type;
			memcpy(&ptz_cfg->tExtraPt, &gFecDefValue.m2r_extra_pt[i], sizeof(Extra_PT));
			if (ptz_cfg->tExtraPt.bExtraPtEn && (ptz_cfg->fPan || ptz_cfg->fTilt)) {
				printf("[2r] Pan and tilt should be zero while using extra PT. \n");
				ptz_cfg->fPan = ptz_cfg->fTilt = 0;
			}

			m2r_cells[i].eFecMode = VMF_FEC_COEF_MODE_PTZ;
			m2r_cells[i].bEisMode = (bEisEnable)?gFecDefValue.m2r_eis_enable[i]:0;
		}
	}

}

VMF_FEC_CELL_CONFIG_T* init_fec_cell_2r(unsigned int fec_app_type, unsigned int bEisEnable)
{
	VMF_FEC_CELL_CONFIG_T* m2r_cells = calloc(1, sizeof(VMF_FEC_CELL_CONFIG_T)*2);

    for (int i=0; i<2; i++) {        
        VMF_FEC_PTZ_CONFIG_T* ptz_cfg = calloc(1, sizeof(VMF_FEC_PTZ_CONFIG_T));
        m2r_cells[i].pFecConfig = ptz_cfg;
    }

	//! ceil, tabl
	load_fec_cell_2r(m2r_cells, (int)fec_app_type, bEisEnable);

	return m2r_cells;
}

VMF_FEC_CELL_CONFIG_T* init_fec_cell_2p180o(unsigned int bEisEnable)
{
	int i;
	VMF_FEC_CELL_CONFIG_T* cell_2p180o = calloc(1, sizeof(VMF_FEC_CELL_CONFIG_T)*2);

	for(i=0;i<2;i++)
	{
        VMF_FEC_P180_CONFIG_T* p180_cfg = calloc(1, sizeof(VMF_FEC_P180_CONFIG_T));
		P180* pt2p180o = &(gFecDefValue.m2p180o);
		p180_cfg->fZoom = pt2p180o->zoom;
		p180_cfg->fFocalLength = pt2p180o->focal;
		p180_cfg->eModeType = VMF_FEC_MODE_PANO_180_ONE_DIRECTION;
		p180_cfg->fDstOffsetX = pt2p180o->dst_offset_x;
		p180_cfg->fDstOffsetY = pt2p180o->dst_offset_y;
		p180_cfg->fDstXYRatio = pt2p180o->dst_xy_ratio;
		p180_cfg->dwSrcRadius = gFecDefValue.p180_src_radius;
		p180_cfg->dwOutRadius = gFecDefValue.p180_dst_radius;
		p180_cfg->eLensType = gFecDefValue.lens_type;
		p180_cfg->fVerCvxRatio = gFecDefValue.p180_convex_ratio_v;
		p180_cfg->fHorCvxRatio = gFecDefValue.p180_convex_ratio_h;
		p180_cfg->fDepthRatio = gFecDefValue.p180_depth_ratio;
		cell_2p180o[i].eFecMode = VMF_FEC_COEF_MODE_P180;
		cell_2p180o[i].pFecConfig = (void*)p180_cfg;
		cell_2p180o[i].bEisMode = (bEisEnable)?i:0;
	}

	return 	cell_2p180o;
}
/*
VMF_FEC_CELL_CONFIG_T* init_fec_cell_dual_lens()
{
	int i;
	VMF_FEC_CELL_CONFIG_T* dual_cell = calloc(1, sizeof(VMF_FEC_CELL_CONFIG_T)*2);	

	for(i=0;i<2;i++)
	{
        VMF_FEC_DUAL_LENS_CONFIG_T* dual_config = calloc(1, sizeof(VMF_FEC_DUAL_LENS_CONFIG_T));
		dual_config->fPan = gFecDefValue.dual_pan[i];
		dual_config->fTilt = gFecDefValue.dual_tilt[i];
		dual_config->fZoom = gFecDefValue.dual_zoom[i];
		dual_config->fFocalLength = gFecDefValue.dual_focal_length[i];
		dual_config->fDstOffsetX = gFecDefValue.dst_offset_x[i];
		dual_config->fDstOffsetY = gFecDefValue.dst_offset_y[i];
		dual_config->fDstXYRatio = gFecDefValue.dst_xy_ratio[i];
		dual_config->eModeType = (i == 0)?VMF_FEC_MODE_DUAL_LENS_0:VMF_FEC_MODE_DUAL_LENS_1;
		dual_config->eLensType = gFecDefValue.dual_lens_type[i];
		dual_config->dwOutRadius = gFecDefValue.dual_dst_radius[i];
		dual_config->dwBlendingWidth = gFecDefValue.blending_width;
		dual_config->pfHomographyMatrix = gFecDefValue.dual_homography_matrix[i];

		dual_cell[i].eFecMode = VMF_FEC_COEF_MODE_DUAL;
		dual_cell[i].pFecConfig = dual_config;
	}
	return dual_cell;
}
*/
void init_def_cell(void* cells, unsigned int fec_app_type, unsigned int bEisEnable)
{
	VMF_FEC_CELL_CONFIG_T** cell_all = (VMF_FEC_CELL_CONFIG_T**) cells;
	memset(cell_all, 0, sizeof(VMF_FEC_CELL_CONFIG_T*)*FEC_LAYOUT_MAX_NUM );
	// Ori
	cell_all[FEC_LAYOUT_ORI] = init_fec_cell_ori(fec_app_type, bEisEnable);
	//P360 full
	cell_all[FEC_LAYOUT_P360] = init_fec_cell_360(VMF_FEC_MODE_PANO_360_FULL_EQUIRECT, fec_app_type, bEisEnable);	
	//P360 sepe
	cell_all[FEC_LAYOUT_P360_SEPE] = init_fec_cell_360(VMF_FEC_MODE_PANO_360_SEPE_EQUIRECT, fec_app_type, bEisEnable);
	//P360 half
	cell_all[FEC_LAYOUT_P360_HALF] = init_fec_cell_360(VMF_FEC_MODE_PANO_360_HALF_EQUIRECT, fec_app_type, bEisEnable);
	//P180A
	cell_all[FEC_LAYOUT_P180_A] = init_fec_cell_180a();
	//P180S
	cell_all[FEC_LAYOUT_P180_O] = init_fec_cell_180o(bEisEnable);
    //P180W
	cell_all[FEC_LAYOUT_P180_W] = init_fec_cell_180w(bEisEnable);
	//4R
	cell_all[FEC_LAYOUT_4R] = init_fec_cell_4r(fec_app_type, bEisEnable);
	//4R HCUT
	cell_all[FEC_LAYOUT_4R_HCUT] = init_fec_cell_4r(fec_app_type, bEisEnable);
	//1P2R
	cell_all[FEC_LAYOUT_1P2R] = init_fec_cell_1p2r();
	//1O3R
	cell_all[FEC_LAYOUT_1O3R] = init_fec_cell_1o3r(fec_app_type);
	//1R
	cell_all[FEC_LAYOUT_1R] = init_fec_cell_1r(fec_app_type, bEisEnable);
	//360 video 360fe
	cell_all[FEC_LAYOUT_360VIDEO_PANO_360FE] = init_fec_cell_360video_360fe(fec_app_type);
	//360 video p180
	cell_all[FEC_LAYOUT_360VIDEO_PANO_180V] = init_fec_cell_360video_p180();
	//p360fe
	cell_all[FEC_LAYOUT_P360FE] = init_fec_cell_p360fe(fec_app_type);
	//1O1R1P
	cell_all[FEC_LAYOUT_1O1R1P] = init_fec_cell_1o1r1p();
	//PT mode
	cell_all[FEC_LAYOUT_PT] = init_fec_cell_pt();
	//1p1r mode
	cell_all[FEC_LAYOUT_1P1R] = init_fec_cell_1p1r();
	//2R
    cell_all[FEC_LAYOUT_2R] = init_fec_cell_2r(fec_app_type, bEisEnable);
    //2P180o mode
    cell_all[FEC_LAYOUT_2P180_O] = init_fec_cell_2p180o(bEisEnable);
	//P180M
	cell_all[FEC_LAYOUT_P180_M] = init_fec_cell_180m();
	//P180C
	cell_all[FEC_LAYOUT_P180_C] = init_fec_cell_180c();
	//LDC 
	cell_all[FEC_LAYOUT_LDC] = init_fec_cell_ldc();
	//One line
	cell_all[FEC_LAYOUT_P180_ONELINE] = init_fec_cell_180one_line();
}

static void get_matrix_val(const char* filename, float* matrix, size_t dwSize)
{
	char *lineptr = NULL;
	size_t buf_size = 0;
	char *token, *saveptr;
	ssize_t strlen;
	char *temp_str;
	size_t element_idx = 0;
	FILE *fd = fopen(filename, "r");
	if(!fd) {
		printf("Unable to open %s.\n", filename);
		return;
	}

	if(-1 == (strlen = getline(&lineptr, &buf_size, fd)))
		return;

	if(strlen != 0) {
		lineptr[strlen - 1] = '\0';
		temp_str = lineptr;
		while(1) {
			token = strtok_r(temp_str, ", ", &saveptr);
			if (!token) break;

			if(element_idx >= dwSize) {
				fprintf(stderr, "[%s, %u]: The size of the string of the homography matrix is larger than the size of matrix.\n", __func__, __LINE__);
				break;
			}

			matrix[element_idx] = atof(token);
			printf("[%s] matrix[%zu] : %.6f\n", __func__, element_idx, matrix[element_idx]);
			++element_idx;

			temp_str = NULL;
		}		
	}

	free(lineptr);
	fclose(fd);
	printf("Number of matrix values: %zu\n", element_idx);
}

void get_lut_lens_curve(const char* filename, unsigned int *pdwOut)
{
	char acStr[300] = {0};
	unsigned int dwIdx = 0;
	unsigned int dwX, dwA, dwB, dwC, dwD;
	FILE *pfInput = fopen(filename, "r");

	if(pfInput == NULL)
	{
		printf("Unable to open %s.\n", filename);
		return;
	}

	for (dwIdx = 0; dwIdx < 128; dwIdx++) {
		/* X */
		if (fscanf(pfInput, "%299s", acStr) != 1)
			break ;
		dwX = strtoul(acStr, NULL, 16);
		pdwOut[5 * dwIdx + 0] = dwX;
		/* A */
		if (fscanf(pfInput, "%299s", acStr) != 1)
			break ;
		dwA = strtoul(acStr, NULL, 16);
		pdwOut[5 * dwIdx + 1] = dwA;
		/* B */
		if (fscanf(pfInput, "%299s", acStr) != 1)
			break ;
		dwB = strtoul(acStr, NULL, 16);
		pdwOut[5 * dwIdx + 2] = dwB;
		/* C */
		if (fscanf(pfInput, "%299s", acStr) != 1)
			break ;
		dwC = strtoul(acStr, NULL, 16);
		pdwOut[5 * dwIdx + 3] = dwC;
		/* D */
		if (fscanf(pfInput, "%299s", acStr) != 1)
			break ;
		dwD = strtoul(acStr, NULL, 16);
		pdwOut[5 * dwIdx + 4] = dwD;
	}
	fclose(pfInput);
}

size_t get_lens_curve_nodes(const char* filename, float* nodes_x, float* nodes_y)
{
	FILE *fd = fopen(filename, "r");
	if(fd == NULL)
	{
		printf("Unable to open %s.\n", filename);
		return 0;
	}

	char *lineptr = NULL;
	size_t buf_size = 0;
	ssize_t strlen;
	size_t element_idx = 0;
	char *token, *saveptr;
	char *temp_str;

	while((strlen = getline(&lineptr, &buf_size, fd)) != -1)
	{
		if(strlen != 0)
		{
			lineptr[strlen - 1] = '\0';
			temp_str = lineptr;

			token = strtok_r(temp_str, ",", &saveptr);
			if (token == NULL)
			{
				printf("No ',' in line %zu \n", element_idx + 1);
				continue;
			}
			nodes_x[element_idx] = atof(token);
			nodes_y[element_idx] = atof(saveptr);
			element_idx++;
			if(element_idx >= 64) break;			
		}
	}

	free(lineptr);
	fclose(fd);
	printf("Number of valid nodes: %zu\n", element_idx);
	return element_idx;
}

void get_point_value(char* pcStr, unsigned int* pdwX, unsigned int* pdwY)
{
	char *pcToken, *pcRemainPtr;

	pcToken = strtok_r(pcStr, ",", &pcRemainPtr);
	if (pcToken == NULL)
	{
		printf("No ',' in line in string: %s \n", pcStr);
		return;
	}
	*pdwX = (unsigned int)atoi(pcToken);
	*pdwY = (unsigned int)atoi(pcRemainPtr);
}

void get_dual_config() 
{
	dictionary* ini = NULL;
	dictionary* cal_ini = NULL;
	struct stat info;
	char search_str[50] = {0};	

	if (!((0 == stat(fec_calibrate_path, &info)) && (info.st_mode & S_IFREG) 
		&& (0 == stat(FEC_CONFIG_PATH, &info)) && (info.st_mode & S_IFREG)) ) {
		printf("[Streamer] load fec config file fail! \n");
		return ;
	}

	
	ini = iniparser_load(FEC_CONFIG_PATH);
	cal_ini = iniparser_load(fec_calibrate_path);
	
	gFecDefValue.output_type = iniparser_getint(ini, "dual:output_type", 0);
	gFecDefValue.blending_width = iniparser_getint(ini, "dual:blending_width", 64);
	gFecDefValue.dynamic_width = iniparser_getint(ini, "dual:dynamic_width", 192);
	gFecDefValue.search_width = iniparser_getint(ini, "dual:search_width", 256);
    gFecDefValue.search_height = iniparser_getint(ini, "dual:search_height", 400);
	gFecDefValue.search_start_x = iniparser_getint(ini, "dual:search_start_x", -75);
    gFecDefValue.search_start_y = iniparser_getint(ini, "dual:search_start_y", 300);
	gFecDefValue.search_range = iniparser_getint(ini, "dual:search_range", 100);
	gFecDefValue.compare_width = iniparser_getint(ini, "dual:compare_width", 64);
	gFecDefValue.flat_threshold = (float)iniparser_getdouble(ini, "dual:flat_threshold", 0.05);
	
	if(32 != gFecDefValue.blending_width && 64 != gFecDefValue.blending_width && 128 != gFecDefValue.blending_width && VMF_FEC_DUAL_VIDEO_P180_UP_DOWN != gFecDefValue.output_type)
		gFecDefValue.blending_width = 32;
	gFecDefValue.bSensorCompensation = iniparser_getint(ini, "dual:sensor_info", 0);

	for(int i=0;i<2;i++)
	{
		snprintf(search_str, 50, "dual_lens%d:pan", i);
		gFecDefValue.dual_pan[i] = (float)iniparser_getdouble(ini, search_str, 0);
		snprintf(search_str, 50, "dual_lens%d:tilt", i);
		gFecDefValue.dual_tilt[i] = (float)iniparser_getdouble(ini, search_str, 0);
        snprintf(search_str, 50, "dual_lens%d:spin", i);
		gFecDefValue.dual_spin[i] = (float)iniparser_getdouble(ini, search_str, 0);
		snprintf(search_str, 50, "dual_lens%d:zoom", i);
		gFecDefValue.dual_zoom[i] = (float)iniparser_getdouble(ini, search_str, 0);
		snprintf(search_str, 50, "dual_lens%d:focal_length", i);
		gFecDefValue.dual_focal_length[i] = (float)iniparser_getdouble(ini, search_str, 0);
		snprintf(search_str, 50, "dual_lens%d:dst_offset_x", i);
		gFecDefValue.dst_offset_x[i] = (float)iniparser_getdouble(ini, search_str, 0);
		snprintf(search_str, 50, "dual_lens%d:dst_offset_y", i);
		gFecDefValue.dst_offset_y[i] = (float)iniparser_getdouble(ini, search_str, 0);
		snprintf(search_str, 50, "dual_lens%d:dst_xy_ratio", i);
		gFecDefValue.dst_xy_ratio[i] = (float)iniparser_getdouble(ini, search_str, 0);
		snprintf(search_str, 50, "dual_lens%d:convex_ratio_v", i);
		gFecDefValue.dual_convex_ratio_v[i] = (float)iniparser_getdouble(ini, search_str, 0.0);
		snprintf(search_str, 50, "dual_lens%d:convex_ratio_h", i);
		gFecDefValue.dual_convex_ratio_h[i] = (float)iniparser_getdouble(ini, search_str, 0.0);
		snprintf(search_str, 50, "dual_lens%d:depth_ratio", i);
		gFecDefValue.dual_depth_ratio[i] = (float)iniparser_getdouble(ini, search_str, 0.0);
		snprintf(search_str, 50, "dual_lens%d:lens_type", i);
		gFecDefValue.dual_lens_type[i] = iniparser_getint(ini, search_str, 0);
		snprintf(search_str, 50, "dual_lens%d:fec_mode", i);
		gFecDefValue.fec_mode[i] = iniparser_getint(ini, search_str, 9);
		snprintf(search_str, 50, "dual_lens%d:dst_radius", i);
		gFecDefValue.dual_dst_radius[i] = iniparser_getint(ini, search_str, 0);
		snprintf(search_str, 50, "dual_lens%d:src_radius", i);
		gFecDefValue.dual_src_radius[i] = iniparser_getint(ini, search_str, 0);
		snprintf(search_str, 50, "dual_lens%d:homography_matrix", i);
		get_matrix_val( iniparser_getstring(ini, search_str, NULL), gFecDefValue.dual_homography_matrix[i], 16);
		snprintf(search_str, 50, "dual_lens%d:perspective_matrix_en", i);
		gFecDefValue.dual_perspective_matrix_en[i] = iniparser_getint(ini, search_str, 0);
		snprintf(search_str, 50, "dual_lens%d:perspective_matrix", i);
		get_matrix_val( iniparser_getstring(ini, search_str, NULL), gFecDefValue.dual_perspective_matrix[i], 8);

		//! center offset
		/*
		snprintf(search_str, 50, "lens%d:center_offset_x", i);
		gFecDefValue.fSrcOffX[i] = (float)iniparser_getdouble(cal_ini, search_str, 0);
		snprintf(search_str, 50, "lens%d:center_offset_y", i);
		gFecDefValue.fSrcOffY[i] = (float)iniparser_getdouble(cal_ini, search_str, 0);
		snprintf(search_str, 50, "lens%d:radius_offset", i);
		gFecDefValue.fSrcRadiusOffset[i] = (float)iniparser_getdouble(cal_ini, search_str, 0);
        snprintf(search_str, 50, "lens%d:src_radius", i);
		gFecDefValue.dwSrcRadius[i] = (float)iniparser_getdouble(cal_ini, search_str, 0);
		*/
	}

	iniparser_freedict(ini);
	iniparser_freedict(cal_ini);
}

void set_gtr_dual_lens_cfg(VMF_ISP_GTR_CONFIG_T dual_config[2])
{
	memset(dual_config, 0, sizeof(VMF_ISP_GTR_CONFIG_T)*2);

	for(int i=0;i<2;i++)
	{
		dual_config[i].fPan = gFecDefValue.dual_pan[i];
		dual_config[i].fTilt = gFecDefValue.dual_tilt[i];
        dual_config[i].fSpin = gFecDefValue.dual_spin[i];
		dual_config[i].fZoom = gFecDefValue.dual_zoom[i];
		dual_config[i].fFocal = gFecDefValue.dual_focal_length[i];
		dual_config[i].fDstOffX = gFecDefValue.dst_offset_x[i];
		dual_config[i].fDstOffY = gFecDefValue.dst_offset_y[i];
		dual_config[i].fDstXYRatio = gFecDefValue.dst_xy_ratio[i];
		dual_config[i].eCGELens = gFecDefValue.dual_lens_type[i];
		dual_config[i].dwBlendingWidth = gFecDefValue.blending_width;
		dual_config[i].dwSrcRadius = gFecDefValue.dual_src_radius[i];
		dual_config[i].dwDstRadius = gFecDefValue.dual_dst_radius[i];
		dual_config[i].fVerCvxRatio = gFecDefValue.dual_convex_ratio_v[i];
		dual_config[i].fHorCvxRatio = gFecDefValue.dual_convex_ratio_h[i];
		dual_config[i].fDepthRatio = gFecDefValue.dual_depth_ratio[i];

		if (gFecDefValue.output_type == 0 || gFecDefValue.output_type == 1 || gFecDefValue.output_type == 4)
			dual_config[i].eCGEMode = (i == 0)?VMF_FEC_MODE_DUAL_LENS_0:VMF_FEC_MODE_DUAL_LENS_1;
		else if (gFecDefValue.output_type == 5)
			dual_config[i].eCGEMode = VMF_FEC_MODE_PANO_180_CYLINDER;
		else
			dual_config[i].eCGEMode = gFecDefValue.fec_mode[i] ;
			
		//! calibration
		/*
		dual_config[i].fSrcOffX = gFecDefValue.fSrcOffX[i];
		dual_config[i].fSrcOffY = gFecDefValue.fSrcOffY[i];
		dual_config[i].fSrcRadiusOffset = gFecDefValue.fSrcRadiusOffset[i];
		*/
	}
}

void get_extra_pt(dictionary* ini, const char* pre, Extra_PT* patExtra_PT, int dwCount)
{
	char pcSearchStr[64] = {0};
	const char* pcValueStr = NULL;
	Extra_PT* ptExtra_PT = NULL;

	for(int i = 0; i < dwCount; ++i) {
		ptExtra_PT = patExtra_PT + i;
		snprintf(pcSearchStr, 64, "%s:extra_pt_%d_en", pre, i);
		ptExtra_PT->bExtraPtEn = (unsigned int)iniparser_getint(ini, pcSearchStr, 0);
		for(int j = 0; j < 4; ++j) {
			snprintf(pcSearchStr, 64, "%s:extra_pt_%d_%d", pre, i, j);
			pcValueStr = iniparser_getstring(ini, pcSearchStr, NULL);
			if(pcValueStr) {
				snprintf(pcSearchStr, 64, "%s", pcValueStr);
				get_point_value(pcSearchStr, &ptExtra_PT->dwX[j], &ptExtra_PT->dwY[j]);
			}
		}
	}
}

void fec_load_config(VMF_VSRC_FRONTEND_CONFIG_T* front_config, unsigned int app_mode)
{
	VMF_VSRC_FEC_INIT_CONFIG_T* fec_init_config = NULL;
	dictionary* ini = NULL;
	struct stat info;
	int i = 0;
	char search_str[50] = {0};	
	const char* tmp = NULL;

	fec_init_config = &(front_config[0].tFecInitConfig);
	memset(&gFecDefValue, 0, sizeof(FECDefValue));
	//! conf
	{ 	
		//! check file
		if (0 != stat(FEC_CONFIG_PATH, &info))
			return;
		
		if (!(info.st_mode & S_IFREG))
			return;
	}
	
	ini = iniparser_load(FEC_CONFIG_PATH);
	
	gFecDefValue.lens_type = (VMF_FEC_LENS_TYPE)iniparser_getint(ini, "fec:lens_type", VMF_FEC_LENS_EQUISOLIDANGLE);
	const char* tmp_nodes_path = iniparser_getstring(ini, "fec:user_define_lens_curve_nodes", NULL);
	if(VMF_FEC_LENS_LUT == gFecDefValue.lens_type) {
		gFecDefValue.pdwCurveLut = calloc(1, LUT_CRV_SIZE*sizeof(unsigned int));
		if(gFecDefValue.pdwCurveLut){
			get_lut_lens_curve(tmp_nodes_path, gFecDefValue.pdwCurveLut);
		}
		else
			gFecDefValue.lens_type = 1;
	} else {
		fec_init_config->dwLensCurveNodeNum = get_lens_curve_nodes(tmp_nodes_path,
			fec_init_config->afLensCurveNodeX, fec_init_config->afLensCurveNodeY);
	}

	gFecDefValue.orig_zoom = (float)iniparser_getdouble(ini, "ori:zoom", 1.0);
	gFecDefValue.orig_src_radius = iniparser_getint(ini, "ori:src_radius", 0);
	gFecDefValue.orig_dst_radius = iniparser_getint(ini, "ori:dst_radius", 0);
	get_extra_pt(ini, "ori", &gFecDefValue.orig_extra_pt, 1);
	gFecDefValue.orig_convex_ratio_v = (float)iniparser_getdouble(ini, "ori:convex_ratio_v", 0.0);
	gFecDefValue.orig_convex_ratio_h = (float)iniparser_getdouble(ini, "ori:convex_ratio_h", 0.0);
	gFecDefValue.orig_depth_ratio = (float)iniparser_getdouble(ini, "ori:depth_ratio", 0.0);
	
	gFecDefValue.m4r_pan[0]  = (float)iniparser_getdouble(ini, "mode_4r:pan_0", 0.0);
	gFecDefValue.m4r_tilt[0]  = (float)iniparser_getdouble(ini, "mode_4r:tilt_0", 0.0);
	gFecDefValue.m4r_zoom[0]  = (float)iniparser_getdouble(ini, "mode_4r:zoom_0", 1.0);
	gFecDefValue.m4r_pan[1]  = (float)iniparser_getdouble(ini, "mode_4r:pan_1", 0.0);
	gFecDefValue.m4r_tilt[1]  = (float)iniparser_getdouble(ini, "mode_4r:tilt_1", 0.0);
	gFecDefValue.m4r_zoom[1]  = (float)iniparser_getdouble(ini, "mode_4r:zoom_1", 1.0);
	gFecDefValue.m4r_pan[2]  = (float)iniparser_getdouble(ini, "mode_4r:pan_2", 0.0);
	gFecDefValue.m4r_tilt[2]  = (float)iniparser_getdouble(ini, "mode_4r:tilt_2", 0.0);
	gFecDefValue.m4r_zoom[2]  = (float)iniparser_getdouble(ini, "mode_4r:zoom_2", 1.0);
	gFecDefValue.m4r_pan[3]  = (float)iniparser_getdouble(ini, "mode_4r:pan_3", 0.0);
	gFecDefValue.m4r_tilt[3]  = (float)iniparser_getdouble(ini, "mode_4r:tilt_3", 0.0);
	gFecDefValue.m4r_zoom[3]  = (float)iniparser_getdouble(ini, "mode_4r:zoom_3", 1.0);
	gFecDefValue.m4r_focal = (float)iniparser_getdouble(ini, "mode_4r:focal", 0.63);
	gFecDefValue.m4r_pan_wall[0]  = (float)iniparser_getdouble(ini, "mode_4r:wall_pan_0", 0);
	gFecDefValue.m4r_tilt_wall[0] = (float)iniparser_getdouble(ini, "mode_4r:wall_tilt_0", 0);
	gFecDefValue.m4r_pan_wall[1]  = (float)iniparser_getdouble(ini, "mode_4r:wall_pan_1", 0);
	gFecDefValue.m4r_tilt_wall[1] = (float)iniparser_getdouble(ini, "mode_4r:wall_tilt_1", 0);
	gFecDefValue.m4r_pan_wall[2]  = (float)iniparser_getdouble(ini, "mode_4r:wall_pan_2", 0);
	gFecDefValue.m4r_tilt_wall[2] = (float)iniparser_getdouble(ini, "mode_4r:wall_tilt_2", 0);
	gFecDefValue.m4r_pan_wall[3]  = (float)iniparser_getdouble(ini, "mode_4r:wall_pan_3", 0);
	gFecDefValue.m4r_tilt_wall[3] = (float)iniparser_getdouble(ini, "mode_4r:wall_tilt_3", 0);
	gFecDefValue.m4r_eis_enable[0] = (unsigned int)iniparser_getint(ini, "mode_4r:eis_enable_0", 1);
	gFecDefValue.m4r_eis_enable[1] = (unsigned int)iniparser_getint(ini, "mode_4r:eis_enable_1", 1);
	gFecDefValue.m4r_eis_enable[2] = (unsigned int)iniparser_getint(ini, "mode_4r:eis_enable_2", 1);
	gFecDefValue.m4r_eis_enable[3] = (unsigned int)iniparser_getint(ini, "mode_4r:eis_enable_3", 1);
	get_extra_pt(ini, "mode_4r", gFecDefValue.m4r_extra_pt, 4);

	gFecDefValue.m2r_pan[0]  = (float)iniparser_getdouble(ini, "mode_2r:pan_0", 0.0);
	gFecDefValue.m2r_tilt[0]  = (float)iniparser_getdouble(ini, "mode_2r:tilt_0", 0.0);
	gFecDefValue.m2r_zoom[0]  = (float)iniparser_getdouble(ini, "mode_2r:zoom_0", 1.0);
	gFecDefValue.m2r_pan[1]  = (float)iniparser_getdouble(ini, "mode_2r:pan_1", 0.0);
	gFecDefValue.m2r_tilt[1]  = (float)iniparser_getdouble(ini, "mode_2r:tilt_1", 0.0);
	gFecDefValue.m2r_zoom[1]  = (float)iniparser_getdouble(ini, "mode_2r:zoom_1", 1.0);
	gFecDefValue.m2r_focal = (float)iniparser_getdouble(ini, "mode_2r:focal", 0.63);
	gFecDefValue.m2r_pan_wall[0]  = (float)iniparser_getdouble(ini, "mode_2r:wall_pan_0", 0);
	gFecDefValue.m2r_tilt_wall[0] = (float)iniparser_getdouble(ini, "mode_2r:wall_tilt_0", 0);
	gFecDefValue.m2r_pan_wall[1]  = (float)iniparser_getdouble(ini, "mode_2r:wall_pan_1", 0);
	gFecDefValue.m2r_tilt_wall[1] = (float)iniparser_getdouble(ini, "mode_2r:wall_tilt_1", 0);
	gFecDefValue.m2r_eis_enable[0] = (unsigned int)iniparser_getint(ini, "mode_2r:eis_enable_0", 1);
	gFecDefValue.m2r_eis_enable[1] = (unsigned int)iniparser_getint(ini, "mode_2r:eis_enable_1", 1);
	get_extra_pt(ini, "mode_2r", gFecDefValue.m2r_extra_pt, 2);

	gFecDefValue.p360_tilt = (float)iniparser_getdouble(ini, "mode_p360:tilt", 0.0);
	gFecDefValue.p360_zoom = (float)iniparser_getdouble(ini, "mode_p360:zoom", 1.0);
	gFecDefValue.p360_focal = (float)iniparser_getdouble(ini, "mode_p360:focal", 0.7);
	gFecDefValue.p360_convex_ratio_v = (float)iniparser_getdouble(ini, "mode_p360:convex_ratio_v", 0.0);
	gFecDefValue.p360_convex_ratio_h = (float)iniparser_getdouble(ini, "mode_p360:convex_ratio_h", 0.0);
	gFecDefValue.p360_depth_ratio = (float)iniparser_getdouble(ini, "mode_p360:depth_ratio", 0.0);
	gFecDefValue.p360_dst_radius = (unsigned int)iniparser_getint(ini, "mode_p360:dst_radius", 0);

	gFecDefValue.p360fe_tilt = (float)iniparser_getdouble(ini, "mode_p360fe:tilt", 0.0);
	gFecDefValue.p360fe_zoom = (float)iniparser_getdouble(ini, "mode_p360fe:zoom", 1.0);
	gFecDefValue.p360fe_focal = (float)iniparser_getdouble(ini, "mode_p360fe:focal", 0.7);
	gFecDefValue.p360fe_convex_ratio_v = (float)iniparser_getdouble(ini, "mode_p360fe:convex_ratio_v", 0.0);
	gFecDefValue.p360fe_convex_ratio_h = (float)iniparser_getdouble(ini, "mode_p360fe:convex_ratio_h", 0.0);
	gFecDefValue.p360fe_depth_ratio = (float)iniparser_getdouble(ini, "mode_p360fe:depth_ratio", 0.0);
	
    gFecDefValue.p180a_tilt  = (float)iniparser_getdouble(ini, "mode_p180a:tilt", 0.0);
    gFecDefValue.p180a_zoom  = (float)iniparser_getdouble(ini, "mode_p180a:zoom", 1.0);
    gFecDefValue.p180a_focal = (float)iniparser_getdouble(ini, "mode_p180a:focal", 0.7);
    gFecDefValue.p180a_spin = (float)iniparser_getdouble(ini, "mode_p180a:spin", 0.0);
    get_extra_pt(ini, "mode_p180a", &gFecDefValue.p180a_extra_pt, 1);

    gFecDefValue.p180o_tilt  = (float)iniparser_getdouble(ini, "mode_p180o:tilt", 0.0);
    gFecDefValue.p180o_zoom  = (float)iniparser_getdouble(ini, "mode_p180o:zoom",  0.93);
    gFecDefValue.p180o_focal = (float)iniparser_getdouble(ini, "mode_p180o:focal", 0.7);
    gFecDefValue.p180o_spin = (float)iniparser_getdouble(ini, "mode_p180o:spin", 0.0);
    get_extra_pt(ini, "mode_p180o", &gFecDefValue.p180o_extra_pt, 1);

	gFecDefValue.p180m_tilt  = (float)iniparser_getdouble(ini, "mode_p180m:tilt", 0.0);
	gFecDefValue.p180m_zoom  = (float)iniparser_getdouble(ini, "mode_p180m:zoom",  1.0);
	gFecDefValue.p180m_focal = (float)iniparser_getdouble(ini, "mode_p180m:focal", 0.7);
	gFecDefValue.p180m_spin = (float)iniparser_getdouble(ini, "mode_p180m:spin", 0.0);

	gFecDefValue.p180c_tilt  = (float)iniparser_getdouble(ini, "mode_p180c:tilt", 0.0);
	gFecDefValue.p180c_zoom  = (float)iniparser_getdouble(ini, "mode_p180c:zoom",  0.93);
	gFecDefValue.p180c_focal = (float)iniparser_getdouble(ini, "mode_p180c:focal", 0.7);
	gFecDefValue.p180c_spin = (float)iniparser_getdouble(ini, "mode_p180c:spin", 0.0);

	gFecDefValue.p180one_line_dst_xy_ratio  = (float)iniparser_getdouble(ini, "mode_p180one_line:dst_xy_ratio", 1.0);
	gFecDefValue.p180one_line_convex_ratio_h  = (float)iniparser_getdouble(ini, "mode_p180one_line:convex_ratio_h",  0.0);

	gFecDefValue.p180w_tilt  = (float)iniparser_getdouble(ini, "mode_p180w:tilt", 0.0);
	gFecDefValue.p180w_zoom  = (float)iniparser_getdouble(ini, "mode_p180w:zoom",  0.93);
	gFecDefValue.p180w_focal = (float)iniparser_getdouble(ini, "mode_p180w:focal", 0.7);
	gFecDefValue.p180w_curvature = (float)iniparser_getdouble(ini, "mode_p180w:curvature", 0.64);
	gFecDefValue.p180w_slope = (float)iniparser_getdouble(ini, "mode_p180w:slope", 0.65);
	gFecDefValue.p180w_spin = (float)iniparser_getdouble(ini, "mode_p180w:spin", 0.0);

	gFecDefValue.p180_dst_offset_x = (float)iniparser_getdouble(ini, "mode_p180:dst_offset_x", 0.0);
	gFecDefValue.p180_dst_offset_y = (float)iniparser_getdouble(ini, "mode_p180:dst_offset_y", 0.0);
	gFecDefValue.p180_dst_xy_ratio = (float)iniparser_getdouble(ini, "mode_p180:dst_xy_ratio", 1.0);
	gFecDefValue.p180_src_radius = (unsigned int)iniparser_getint(ini, "mode_p180:src_radius", 0);
	gFecDefValue.p180_dst_radius = (unsigned int)iniparser_getint(ini, "mode_p180:dst_radius", 0);
	gFecDefValue.p180_convex_ratio_v = (float)iniparser_getdouble(ini, "mode_p180:convex_ratio_v", 0.0);
	gFecDefValue.p180_convex_ratio_h = (float)iniparser_getdouble(ini, "mode_p180:convex_ratio_h", 0.0);
	gFecDefValue.p180_depth_ratio = (float)iniparser_getdouble(ini, "mode_p180:depth_ratio", 0.0);

	gFecDefValue.m1r_tilt  = (float)iniparser_getdouble(ini, "mode_1r:tilt", 30);
	gFecDefValue.m1r_zoom  = (float)iniparser_getdouble(ini, "mode_1r:zoom", 1.0);
	gFecDefValue.m1r_focal = (float)iniparser_getdouble(ini, "mode_1r:focal", 0.7);
	gFecDefValue.m1r_pan_wall  = (float)iniparser_getdouble(ini, "mode_1r:wall_pan", 0);
	gFecDefValue.m1r_tilt_wall = (float)iniparser_getdouble(ini, "mode_1r:wall_tilt", 0);
	gFecDefValue.m1r_dst_rotate = (float)iniparser_getdouble(ini, "mode_1r:dst_rotate", 0.0);
	get_extra_pt(ini, "mode_1r", &gFecDefValue.m1r_extra_pt, 1);
	gFecDefValue.m1r_convex_ratio_v = (float)iniparser_getdouble(ini, "mode_1r:convex_ratio_v", 0.0);
	gFecDefValue.m1r_convex_ratio_h = (float)iniparser_getdouble(ini, "mode_1r:convex_ratio_h", 0.0);
	gFecDefValue.m1r_depth_ratio = (float)iniparser_getdouble(ini, "mode_1r:depth_ratio", 0.0);
	gFecDefValue.m1r_src_radius = iniparser_getint(ini, "mode_1r:src_radius", 0);
	gFecDefValue.m1r_dst_radius = iniparser_getint(ini, "mode_1r:dst_radius", 0);

	Video360P360FE* ptV360_360fe = &(gFecDefValue.video360_p360fe);
	ptV360_360fe->pan = (float)iniparser_getdouble(ini, "mode_360video_p360fe:pan", 0.0);
	ptV360_360fe->tilt = (float)iniparser_getdouble(ini, "mode_360video_p360fe:tilt", 45.0);
	ptV360_360fe->zoom = (float)iniparser_getdouble(ini, "mode_360video_p360fe:zoom", 1.0);
	ptV360_360fe->focal = (float)iniparser_getdouble(ini, "mode_360video_p360fe:focal", 0.7);

	ptV360_360fe->customize_layout[0] = iniparser_getboolean(ini, "mode_360video_p360fe:main_customize_layout", 0);
	if(ptV360_360fe->customize_layout[0])
	{
		printf("[%s]: Use customize layout for main channel (360video_p360fe).\n", __func__);
		ptV360_360fe->top_x[0] = iniparser_getint(ini, "mode_360video_p360fe:main_top_x", 0);
		ptV360_360fe->top_y[0] = iniparser_getint(ini, "mode_360video_p360fe:main_top_y", 0);
		ptV360_360fe->top_width[0] = iniparser_getint(ini, "mode_360video_p360fe:main_top_width", 0);
		ptV360_360fe->top_height[0] = iniparser_getint(ini, "mode_360video_p360fe:main_top_height", 0);
		ptV360_360fe->bottom_x[0] = iniparser_getint(ini, "mode_360video_p360fe:main_bottom_x", 0);
		ptV360_360fe->bottom_y[0] = iniparser_getint(ini, "mode_360video_p360fe:main_bottom_y", 0);
		ptV360_360fe->bottom_width[0] = iniparser_getint(ini, "mode_360video_p360fe:main_bottom_width", 0);
		ptV360_360fe->bottom_height[0] = iniparser_getint(ini, "mode_360video_p360fe:main_bottom_height", 0);
		printf("top_x = %u, top_y = %u, top_width = %u, top_height = %u, bottom_x = %u, bottom_y = %u, bottom_width = %u, bottom_height = %u\n",
				ptV360_360fe->top_x[0], ptV360_360fe->top_y[0], ptV360_360fe->top_width[0], ptV360_360fe->top_height[0],
				ptV360_360fe->bottom_x[0], ptV360_360fe->bottom_y[0], ptV360_360fe->bottom_width[0], ptV360_360fe->bottom_height[0]);
	}

	ptV360_360fe->customize_layout[1] = iniparser_getboolean(ini, "mode_360video_p360fe:sub_customize_layout", 0);
	if(ptV360_360fe->customize_layout[1])
	{
		printf("[%s]: Use customize layout for sub channel (360video_p360fe).\n", __func__);
		ptV360_360fe->top_x[1] = iniparser_getint(ini, "mode_360video_p360fe:sub_top_x", 0);
		ptV360_360fe->top_y[1] = iniparser_getint(ini, "mode_360video_p360fe:sub_top_y", 0);
		ptV360_360fe->top_width[1] = iniparser_getint(ini, "mode_360video_p360fe:sub_top_width", 0);
		ptV360_360fe->top_height[1] = iniparser_getint(ini, "mode_360video_p360fe:sub_top_height", 0);
		ptV360_360fe->bottom_x[1] = iniparser_getint(ini, "mode_360video_p360fe:sub_bottom_x", 0);
		ptV360_360fe->bottom_y[1] = iniparser_getint(ini, "mode_360video_p360fe:sub_bottom_y", 0);
		ptV360_360fe->bottom_width[1] = iniparser_getint(ini, "mode_360video_p360fe:sub_bottom_width", 0);
		ptV360_360fe->bottom_height[1] = iniparser_getint(ini, "mode_360video_p360fe:sub_bottom_height", 0);
		printf("top_x = %u, top_y = %u, top_width = %u, top_height = %u, bottom_x = %u, bottom_y = %u, bottom_width = %u, bottom_height = %u\n",
				ptV360_360fe->top_x[1], ptV360_360fe->top_y[1], ptV360_360fe->top_width[1], ptV360_360fe->top_height[1],
				ptV360_360fe->bottom_x[1], ptV360_360fe->bottom_y[1], ptV360_360fe->bottom_width[1], ptV360_360fe->bottom_height[1]);
	}

	Video360P180V* ptV360_180v = &(gFecDefValue.video360_p180v);
	ptV360_180v->tilt = (float)iniparser_getdouble(ini, "mode_360video_p180v:tilt", 0.0);
	ptV360_180v->zoom = (float)iniparser_getdouble(ini, "mode_360video_p180v:zoom", 0.95);
	ptV360_180v->focal = (float)iniparser_getdouble(ini, "mode_360video_p180v:focal", 0.7);
	ptV360_180v->dst_offset_x = (float)iniparser_getdouble(ini, "mode_360video_p180v:dst_offset_x", 0.0);
	ptV360_180v->dst_offset_y = (float)iniparser_getdouble(ini, "mode_360video_p180v:dst_offset_y", 0.0);
	ptV360_180v->dst_xy_ratio = (float)iniparser_getdouble(ini, "mode_360video_p180v:dst_xy_ratio", 1.0);

	ptV360_180v->customize_layout[0] = iniparser_getboolean(ini, "mode_360video_p180v:main_customize_layout", 0);
	if(ptV360_180v->customize_layout[0])
	{
		printf("[%s]: Use customize layout for main channel (360video_p180v).\n", __func__);
		ptV360_180v->left_x[0] = iniparser_getint(ini, "mode_360video_p180v:main_left_x", 0);
		ptV360_180v->left_y[0] = iniparser_getint(ini, "mode_360video_p180v:main_left_y", 0);
		ptV360_180v->left_width[0] = iniparser_getint(ini, "mode_360video_p180v:main_left_width", 0);
		ptV360_180v->left_height[0] = iniparser_getint(ini, "mode_360video_p180v:main_left_height", 0);
		ptV360_180v->right_x[0] = iniparser_getint(ini, "mode_360video_p180v:main_right_x", 0);
		ptV360_180v->right_y[0] = iniparser_getint(ini, "mode_360video_p180v:main_right_y", 0);
		ptV360_180v->right_width[0] = iniparser_getint(ini, "mode_360video_p180v:main_right_width", 0);
		ptV360_180v->right_height[0] = iniparser_getint(ini, "mode_360video_p180v:main_right_height", 0);
		printf("left_x = %u, left_y = %u, left_width = %u, left_height = %u, right_x = %u, right_y = %u, right_width = %u, right_height = %u\n",
				ptV360_180v->left_x[0], ptV360_180v->left_y[0], ptV360_180v->left_width[0], ptV360_180v->left_height[0],
				ptV360_180v->right_x[0], ptV360_180v->right_y[0], ptV360_180v->right_width[0], ptV360_180v->right_height[0]);
	}

	ptV360_180v->customize_layout[1] = iniparser_getboolean(ini, "mode_360video_p180v:sub_customize_layout", 0);
	if(ptV360_180v->customize_layout[1])
	{
		printf("[%s]: Use customize layout for sub channel (360video_p180v).\n", __func__);
		ptV360_180v->left_x[1] = iniparser_getint(ini, "mode_360video_p180v:sub_left_x", 0);
		ptV360_180v->left_y[1] = iniparser_getint(ini, "mode_360video_p180v:sub_left_y", 0);
		ptV360_180v->left_width[1] = iniparser_getint(ini, "mode_360video_p180v:sub_left_width", 0);
		ptV360_180v->left_height[1] = iniparser_getint(ini, "mode_360video_p180v:sub_left_height", 0);
		ptV360_180v->right_x[1] = iniparser_getint(ini, "mode_360video_p180v:sub_right_x", 0);
		ptV360_180v->right_y[1] = iniparser_getint(ini, "mode_360video_p180v:sub_right_y", 0);
		ptV360_180v->right_width[1] = iniparser_getint(ini, "mode_360video_p180v:sub_right_width", 0);
		ptV360_180v->right_height[1] = iniparser_getint(ini, "mode_360video_p180v:sub_right_height", 0);
		printf("left_x = %u, left_y = %u, left_width = %u, left_height = %u, right_x = %u, right_y = %u, right_width = %u, right_height = %u\n",
				ptV360_180v->left_x[1], ptV360_180v->left_y[1], ptV360_180v->left_width[1], ptV360_180v->left_height[1],
				ptV360_180v->right_x[1], ptV360_180v->right_y[1], ptV360_180v->right_width[1], ptV360_180v->right_height[1]);
	}

	//! PT mode
	tmp = iniparser_getstring(ini, "mode_pt:dat_path", NULL);
	if(tmp)
		gFecDefValue.pszDatFile = strdup(tmp);
	
	tmp = iniparser_getstring(ini, "mode_pt:complex_dat_path", NULL);
	if(tmp)
		gFecDefValue.pszComplexDatFile = strdup(tmp);
	
	tmp = iniparser_getstring(ini, "mode_pt:mrf_dat_path", NULL);
	if(tmp)
		gFecDefValue.pszMrfDatFile = strdup(tmp);

	//! Load Dual lens config
	if(2 == app_mode) {
		get_dual_config();
		for(i=0;i<2;i++) {
			fec_init_config = &(front_config[i].tFecInitConfig);
			snprintf(search_str, 50, "dual_lens%d:user_define_lens_curve_nodes", i);
			const char* nodes_path = iniparser_getstring(ini, search_str, NULL);

			if(VMF_FEC_LENS_LUT == gFecDefValue.dual_lens_type[i]) {
				if(NULL == gFecDefValue.pdwDualCurveLut[i])
					gFecDefValue.pdwDualCurveLut[i] = calloc(1, LUT_CRV_SIZE*sizeof(unsigned int));
				if(gFecDefValue.pdwDualCurveLut[i])
					get_lut_lens_curve(nodes_path, gFecDefValue.pdwDualCurveLut[i]);
				else
					gFecDefValue.dual_lens_type[i] = 1;
			} else {
				fec_init_config->dwLensCurveNodeNum = get_lens_curve_nodes(nodes_path,
					fec_init_config->afLensCurveNodeX, fec_init_config->afLensCurveNodeY);
			}
		}
	}

	//! 1P1R mode
	P180* pt1p1r_180 = &(gFecDefValue.m1p1r_p180);
	pt1p1r_180->type = (unsigned int)iniparser_getint(ini, "mode_1p1r_p180:type", 3);
	pt1p1r_180->zoom =  (float)iniparser_getdouble(ini, "mode_1p1r_p180:zoom", 1.0);
	pt1p1r_180->focal =  (float)iniparser_getdouble(ini, "mode_1p1r_p180:focal", 0.7);
	pt1p1r_180->curvature =  (float)iniparser_getdouble(ini, "mode_1p1r_p180:curvature", 0.0);
	pt1p1r_180->slope =  (float)iniparser_getdouble(ini, "mode_1p1r_p180:slope", 0.0);
	pt1p1r_180->dst_offset_x =  (float)iniparser_getdouble(ini, "mode_1p1r_p180:dst_offset_x", 0.0);
	pt1p1r_180->dst_offset_y =  (float)iniparser_getdouble(ini, "mode_1p1r_p180:dst_offset_y", 0.0);
	pt1p1r_180->dst_xy_ratio =  (float)iniparser_getdouble(ini, "mode_1p1r_p180:dst_xy_ratio", 1.0);

	PTZ_R* pt1p1r_1r = &(gFecDefValue.m1p1r_1r);
	pt1p1r_1r->pan =  (float)iniparser_getdouble(ini, "mode_1p1r_1r:pan", 0.0);
	pt1p1r_1r->tilt =  (float)iniparser_getdouble(ini, "mode_1p1r_1r:tilt", 0.0);
	pt1p1r_1r->zoom =  (float)iniparser_getdouble(ini, "mode_1p1r_1r:zoom", 1.0);
	pt1p1r_1r->focal =  (float)iniparser_getdouble(ini, "mode_1p1r_1r:focal", 0.7);
	pt1p1r_1r->dst_offset_x =  (float)iniparser_getdouble(ini, "mode_1p1r_1r:dst_offset_x", 0.0);
	pt1p1r_1r->dst_offset_y =  (float)iniparser_getdouble(ini, "mode_1p1r_1r:dst_offset_y", 0.0);
	get_extra_pt(ini, "mode_1p1r_1r", &pt1p1r_1r->extra_pt, 1);

	//! 2P180o mode
	P180* pt2p180o = &(gFecDefValue.m2p180o);
	pt2p180o->zoom = (float)iniparser_getdouble(ini, "mode_2p180o:zoom", 0.0);
	pt2p180o->focal = (float)iniparser_getdouble(ini, "mode_2p180o:focal", 0.7);
	pt2p180o->dst_offset_x =  (float)iniparser_getdouble(ini, "mode_2p180o:dst_offset_x", 0.0);
	pt2p180o->dst_offset_y =  (float)iniparser_getdouble(ini, "mode_2p180o:dst_offset_y", 0.0);
	pt2p180o->dst_xy_ratio =  (float)iniparser_getdouble(ini, "mode_2p180o:dst_xy_ratio", 1.0);

	//! EIS
	EIS_T* ptEis = &(gFecDefValue.tEis);
	tmp = iniparser_getstring(ini, "EIS:curve_nodes_path", NULL);
	if(tmp)
		ptEis->pszCurveNodesPath = strdup(tmp);
	ptEis->fGyroDataGain = (float)iniparser_getdouble(ini, "EIS:gyro_data_gain", 1.0);
	ptEis->dwGridSection = iniparser_getint(ini, "EIS:grid_section", 6);
	ptEis->fCropRatio =  (float)iniparser_getdouble(ini, "EIS:crop_ratio", 0.0);
	ptEis->dwImageType = iniparser_getint(ini, "EIS:image_type", 0);
	ptEis->dwProcessMode = iniparser_getint(ini, "EIS:project_mode", 0);
	ptEis->dwCoordinateTransform[0] = iniparser_getint(ini, "EIS:coord_trans_0", 0);
	ptEis->dwCoordinateTransform[1] = iniparser_getint(ini, "EIS:coord_trans_1", 0);
	ptEis->dwCoordinateTransform[2] = iniparser_getint(ini, "EIS:coord_trans_2", 0);
	ptEis->sqwTimeOffset = (long long)iniparser_getint(ini, "EIS:time_offset", 0);
	ptEis->bImageRotate180 = iniparser_getint(ini, "EIS:image_rotate_180", 0);
	ptEis->sdwReadoutTimeOffset = iniparser_getint(ini, "EIS:readout_time_offset", 0);
	ptEis->fReadoutTimeRatio =  (float)iniparser_getdouble(ini, "EIS:readout_time_ratio", 1.0);
	ptEis->bForceOriRs = iniparser_getint(ini, "EIS:force_ori_resize", 0);

	//! Gyro daemon
	VMF_VSRC_GYRO_CONFIG_T* ptGyroConfig = &(gFecDefValue.tEis.tGyroConfig);
	ptGyroConfig->ulDeviceNum = iniparser_getint(ini, "gyro_daemon:device_num", 1);
	ptGyroConfig->dwFrequency = iniparser_getint(ini, "gyro_daemon:frequency", 200);
	ptGyroConfig->sdwGyroFsr = iniparser_getint(ini, "gyro_daemon:gyro_fsr", 250);
	ptGyroConfig->sdwAccelFsr = iniparser_getint(ini, "gyro_daemon:accel_fsr", -1);
	ptGyroConfig->dwSampleCount = iniparser_getint(ini, "gyro_daemon:sample_count", 200);
	tmp = iniparser_getstring(ini, "gyro_daemon:scm_pin_name", NULL);
	if(tmp)
		ptGyroConfig->pszPinName = strdup(tmp);

	//! LDC
	LDC_T* ptLdc = &(gFecDefValue.tLdc);
	ptLdc->fZoom = (float)iniparser_getdouble(ini, "LDC:zoom", 1.0);
	ptLdc->afLDCCoef[0] = (float)iniparser_getdouble(ini, "LDC:ldc_a", 0.75);
	ptLdc->afLDCCoef[1] = (float)iniparser_getdouble(ini, "LDC:ldc_b", -0.5);
	ptLdc->afLDCCoef[2] = (float)iniparser_getdouble(ini, "LDC:ldc_c", 0.75);
	ptLdc->fLDCCurveMax = (float)iniparser_getdouble(ini, "LDC:ldc_max", 5.0);
	ptLdc->fConvxRatioV = (float)iniparser_getdouble(ini, "LDC:convex_ratio_v", 0.0);
	ptLdc->fConvxRatioH = (float)iniparser_getdouble(ini, "LDC:convex_ratio_h", 0.0);
	ptLdc->fDepthRatio  = (float)iniparser_getdouble(ini, "LDC:depth_ratio", 0.0);
	iniparser_freedict(ini);
}

unsigned int get_eis_image_type(void) {
	EIS_T* ptEis = &(gFecDefValue.tEis);
	return ptEis->dwImageType;
}
