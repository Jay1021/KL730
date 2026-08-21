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

#ifndef FEC_LAYOUT_LOCAL_H
#define FEC_LAYOUT_LOCAL_H

#include <stdlib.h>
#include <video_source.h>
#include <fec_layout.h>

///////////////////////////////////////////////////////////////////////////////

/**
 * @enum      fisheye_layout_t
 * @brief       The layout type supported by the engine of the fisheye.
 */
typedef enum
{
	FEC_LAYOUT_ORI = 0,		/*!< Original  */
	FEC_LAYOUT_P360,		/*!< Panorama 360 full view mode.  */
    FEC_LAYOUT_P360_SEPE,   /*!< Panorama 360 full separated views mode. */
    FEC_LAYOUT_P360_HALF,   /*!< Panorama 360 full half view mode. */
	FEC_LAYOUT_P180_A,		/*!< Panorama 180 perspective mode(all direction).  For wall allpication.*/ 
	FEC_LAYOUT_P180_O,		/*!< Panorama 180 vertical mode(one direction).     For wall allpication.*/	    
	FEC_LAYOUT_P180_W,		/*!< Panorama 180 wide angle perspective mode       For wall allpication.*/ 
	FEC_LAYOUT_4R,			/*!< 4 Regions */
	FEC_LAYOUT_1P2R,		/*!< 1 Panorama 180 and 2 Regions. */
	FEC_LAYOUT_1O3R,		/*!< 1 Original and 3 Regions. */

	FEC_LAYOUT_1R,			/*!<  1 Region */
	FEC_LAYOUT_360VIDEO_PANO_360FE,		/*!< PANO_360_FULL_EQUIRECT for youtube */
	FEC_LAYOUT_360VIDEO_PANO_180V,		/*!< PANO_180_VERT for youtube */
	FEC_LAYOUT_P360FE,		/*!< PANO_360_FULL_EQUIRECT for F&B dewarpping */
	FEC_LAYOUT_1O1R1P,

	FEC_LAYOUT_4R_HCUT,
	FEC_LAYOUT_PT,			/*!< Projection transformation */
	FEC_LAYOUT_1P1R,		/*!< 1 Panorama 180 and 1 Region. */
	FEC_LAYOUT_2R,          /*!< 2 Regions */
	FEC_LAYOUT_2P180_O,     /*!< 2 Panorama 180 */
	FEC_LAYOUT_P180_M,		/*!< Panorama 180 mercator mode*/
	FEC_LAYOUT_P180_C,		/*!< Panorama 180 cylindrical mode*/
	FEC_LAYOUT_LDC,    		/*!< LDC mode*/
	FEC_LAYOUT_P180_ONELINE,	/*!< P180 One line mode */
	FEC_LAYOUT_MAX_NUM		/*!< The maximum supported layout number of the fisheye */
} fisheye_layout_t;


int set_layout_360video_pano_360fe(VMF_VSRC_HANDLE_T* handle, VMF_FEC_LYT_CONFIG_T* lyt_config, VMF_FEC_CELL_CONFIG_T* cell_configs);
int set_layout_360video_pano_180v(VMF_VSRC_HANDLE_T* handle, VMF_FEC_LYT_CONFIG_T* lyt_config, VMF_FEC_CELL_CONFIG_T* cell_configs);
int get_default_dual360(VMF_VSRC_FEC_INIT_CONFIG_T* ptFecInitCfg, unsigned int index, VMF_FEC_DUAL_OUTPUT_TYPE* pDualOutputType);

#endif
