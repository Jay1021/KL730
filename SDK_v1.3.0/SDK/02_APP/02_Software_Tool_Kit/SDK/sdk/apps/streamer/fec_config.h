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
#include <stdlib.h>
#include <stdint.h>
#include <gyro_daemon.h>

typedef struct
{
	float tilt;
	float zoom;
	float focal;
	float dst_offset_x;
	float dst_offset_y;
	float dst_xy_ratio;

	int customize_layout[2];
	unsigned int left_x[2];
	unsigned int left_y[2];
	unsigned int left_width[2];
	unsigned int left_height[2];
	unsigned int right_x[2];
	unsigned int right_y[2];
	unsigned int right_width[2];
	unsigned int right_height[2];	
}Video360P180V;

typedef struct
{
	float pan;
	float tilt;
	float zoom;
	float focal;

	int customize_layout[2];
	unsigned int top_x[2];
	unsigned int top_y[2];
	unsigned int top_width[2];
	unsigned int top_height[2];
	unsigned int bottom_x[2];
	unsigned int bottom_y[2];
	unsigned int bottom_width[2];
	unsigned int bottom_height[2];
}Video360P360FE;

typedef struct
{
	unsigned int bExtraPtEn;
	unsigned int dwX[4];
	unsigned int dwY[4];
}Extra_PT;

typedef struct
{
	float pan;
	float tilt;
	float zoom;
	float focal;
	float dst_offset_x;
	float dst_offset_y;
	Extra_PT extra_pt;
}PTZ_R;

typedef struct
{
	unsigned int type;
	float tilt;
	float zoom;
	float focal;
	float curvature;
	float slope;
	float spin;	
	float dst_offset_x;
	float dst_offset_y;
	float dst_xy_ratio;
	float convex_ratio_v;
	float convex_ratio_h;
	float depth_ratio;
}P180;

typedef struct
{
	char* pszCurveNodesPath;
	float fGyroDataGain;
	unsigned int dwGridSection;
	unsigned int dwMaxGridSection;
	float fCropRatio;
	unsigned int dwImageType;
	unsigned int dwProcessMode;
	unsigned int dwCoordinateTransform[3];
	long long sqwTimeOffset;
	unsigned int bImageRotate180;
	int sdwReadoutTimeOffset;              //! Offset of VIC readout time
	float fReadoutTimeRatio;               //! Ratio of fusion readout time. Default: 1.0
	unsigned int bForceOriRs;
	VMF_VSRC_GYRO_CONFIG_T tGyroConfig;
}EIS_T;

typedef struct {
	float fZoom;
	float afLDCCoef[3];
	float fLDCCurveMax;
	float fConvxRatioV;
	float fConvxRatioH;
	float fDepthRatio;
} LDC_T;

#define LUT_CRV_SIZE 640   //! 128*5 = 640
typedef struct
{
	//! FEC default parameters
	unsigned int lens_type;
	unsigned int *pdwCurveLut;

	float orig_focal;
	float orig_zoom;
	unsigned int orig_src_radius;
	unsigned int orig_dst_radius;
	float orig_convex_ratio_v;
	float orig_convex_ratio_h;
	float orig_depth_ratio;
    Extra_PT orig_extra_pt;

	float m4r_pan[4];
	float m4r_tilt[4];
	float m4r_zoom[4];
	float m4r_focal;
	float m4r_pan_wall[4];
	float m4r_tilt_wall[4];
	unsigned int m4r_eis_enable[4];
	Extra_PT m4r_extra_pt[4];

	float m2r_pan[2];
	float m2r_tilt[2];
	float m2r_zoom[2];
	float m2r_focal;
	float m2r_pan_wall[2];
	float m2r_tilt_wall[2];
	unsigned int m2r_eis_enable[2];
	Extra_PT m2r_extra_pt[2];

	//! p360 mode
	float p360_tilt;
	float p360_zoom;
	float p360_focal;
	float p360_convex_ratio_v;
	float p360_convex_ratio_h;
	float p360_depth_ratio;
	unsigned int p360_dst_radius;

	float p360fe_tilt;
	float p360fe_zoom;
	float p360fe_focal;
	float p360fe_convex_ratio_v;
	float p360fe_convex_ratio_h;
	float p360fe_depth_ratio;

	//! p180 mode
    float p180a_tilt;
	float p180a_zoom;
	float p180a_focal;
	float p180a_spin;
    Extra_PT p180a_extra_pt;

    float p180o_tilt;
	float p180o_zoom;
	float p180o_focal;
	float p180o_spin;
    Extra_PT p180o_extra_pt;

	float p180m_tilt;
	float p180m_zoom;
	float p180m_focal;
	float p180m_spin;

	float p180c_tilt;
	float p180c_zoom;
	float p180c_focal;
	float p180c_spin;

	float p180w_tilt;
	float p180w_zoom;
	float p180w_focal;
	float p180w_curvature;
	float p180w_slope;
	float p180w_spin;

	float p180one_line_dst_xy_ratio;
	float p180one_line_convex_ratio_h;

	float p180_dst_offset_x;
	float p180_dst_offset_y;
	float p180_dst_xy_ratio; //! range:  0.1 ~ 2
	unsigned int p180_src_radius;
	unsigned int p180_dst_radius;
	float p180_convex_ratio_v;
	float p180_convex_ratio_h;
	float p180_depth_ratio;

	//! 1r mode
	float m1r_tilt;
	float m1r_zoom;
	float m1r_focal;
	float m1r_pan_wall;
	float m1r_tilt_wall;
	float m1r_dst_rotate;
	Extra_PT m1r_extra_pt;
	float m1r_convex_ratio_v;
	float m1r_convex_ratio_h;
	float m1r_depth_ratio;
	unsigned int m1r_src_radius;
	unsigned int m1r_dst_radius;

	//! 360 video p360fe mode
	Video360P360FE video360_p360fe;

	//! 360 video p180v mode
	Video360P180V video360_p180v;

	int offsetX;
	int offsetY;
	int offsetRadius;	

	//[dual]
	unsigned int output_type;  //0: Video 360, 1: Resized original video
	unsigned int blending_width;
    unsigned int dynamic_width;
    unsigned int search_width;
    unsigned int search_height;
	int search_start_x;
    int search_start_y;
	int search_range;
	int compare_width;
	float flat_threshold;
	unsigned int bSensorCompensation;

	float dual_pan[2];
	float dual_tilt[2];
    float dual_spin[2];
	float dual_zoom[2];
	float dual_focal_length[2];
	float dst_offset_x[2];
	float dst_offset_y[2];
	float dst_xy_ratio[2];
	unsigned int dual_dst_radius[2];
	unsigned int dual_src_radius[2];
	unsigned int fec_mode[2];
	unsigned int dual_lens_type[2];
	unsigned int *pdwDualCurveLut[2];
	float dual_homography_matrix[2][16];
	float dual_convex_ratio_v[2];
	float dual_convex_ratio_h[2];
	float dual_depth_ratio[2];
	unsigned int dual_perspective_matrix_en[2];
	float dual_perspective_matrix[2][8]; 
    /*
	float fSrcOffX[2];
	float fSrcOffY[2];
	float fSrcRadiusOffset[2];
    */
	//! PT mode
	char* pszDatFile;
	char* pszComplexDatFile;
	char* pszMrfDatFile;

	//! 1P1R mode
	P180 m1p1r_p180;
	PTZ_R m1p1r_1r;

	//! 2P180o mode
	P180 m2p180o;

	//! EIS 
	EIS_T tEis;
	//! LDC
	LDC_T tLdc;
} FECDefValue;

void init_def_cell(void* cell_all, unsigned int fec_app_type, unsigned int bEisEnable);
void load_fec_cell_4r(void* cells, int app_type, unsigned int bEisEnable);
void load_fec_cell_1o3r(void* cells, int app_type);
void load_fec_cell_1r(void* cells, int app_type, unsigned int bEisEnable);
void load_fec_cell_2r(void* cells, int app_type, unsigned int bEisEnable);
