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

#include <sys/types.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <signal.h>
#include <string.h>
#include <unistd.h>
#include <sched.h>
#include <pthread.h> 
#include <errno.h>
#include <math.h>
#include <float.h>

#include <mem_broker.h>
#include <mem_util.h>
#include "fec.h"
#include "fec_config.h"
#include <video_source.h>
#include <iniparser.h>
#include "streamer_msg_format.h"
#include <vmf_log.h>
#include <msg_video.h>

#define FEC_TILT_MAX 90.0
#define FEC_TILT_MIN 0.0
#define FEC_TILT_WALL_MIN -90.0
#define FEC_PAN_MAX 180.0
#define FEC_PAN_WALL_MAX 90.0
#define FEC_PAN_WALL_MIN -90.0
#define FEC_ZOOM_MAX 10.0
#define FEC_ZOOM_MIN 0.1
#define DEFAULT_FEC_FPS 25
#define FEC_FOCAL_MAX 1.0
#define FEC_FOCAL_MIN 0.3

#define FECCTRL_MAX_CELL_NUM 6

#define FEC_STAY_GRID VMF_FEC_GRID_8X8
#define FEC_MOVE_GRID VMF_FEC_GRID_32X32

#define FEC_HEIGHT_ALIGN(x) ((x) & (~(FEC_MOVE_GRID-1)))

extern FECDefValue gFecDefValue;

typedef struct
{
	VMF_VSRC_HANDLE_T*		ptSRCHandle;
	VMF_FEC_LYT_CONFIG_T* 	ptLytConfig; 
	VMF_FEC_CELL_CONFIG_T* 	ptCellConfig;
	int 					mode; //fisheye_layout_t
	int						app_type; //VMF_FEC_APP_TYPE
	unsigned int 			cellCount;
	bool 					terminate;
	pthread_mutex_t 		mutex;
	pthread_cond_t 			cond;
	pthread_t 				thread;	
	int 					process_cnt;
	bool 					new_msg;
	unsigned int            cell_cnt;
	bool 					bTerminate;

	unsigned int 			input_width;
	unsigned int 			input_height;
	unsigned int 			output_width;
	unsigned int 			output_height;

	msg_fec_t 				fec_msg_[2];
	msg_fec_t*				current_msg_;
	msg_fec_t*				next_msg_;
	
	msg_fec_t cell_msgs_[FECCTRL_MAX_CELL_NUM];
	int       cell_steps_[FECCTRL_MAX_CELL_NUM];
	unsigned int            bEisEnable;	
}FECHandle;

static VMF_FEC_CELL_CONFIG_T* 	gptDefCell[FEC_LAYOUT_MAX_NUM];

int fec_get_mode(HANDLE fec_handle)
{
	if(NULL == fec_handle)
		return -1;
	return ((FECHandle*)fec_handle)->mode;
}

unsigned int get_cell_count(int mode)
{
	switch (mode) {
		case FEC_LAYOUT_ORI: return 1;
		case FEC_LAYOUT_P360: return 1;
		case FEC_LAYOUT_P360_SEPE: return 1;
		case FEC_LAYOUT_P360_HALF: return 1;
		case FEC_LAYOUT_P180_A: return 1;
		case FEC_LAYOUT_P180_O: return 1;
		case FEC_LAYOUT_P180_M: return 1;
		case FEC_LAYOUT_P180_C: return 1;
		case FEC_LAYOUT_P180_W: return 1;
		case FEC_LAYOUT_4R_HCUT: return 4;
		case FEC_LAYOUT_4R: return 4;
		case FEC_LAYOUT_2R: return 2;
		case FEC_LAYOUT_1P2R: return 3;
		case FEC_LAYOUT_1O3R: return 4;
		case FEC_LAYOUT_1R: return 1;
		case FEC_LAYOUT_360VIDEO_PANO_360FE: return 1;
		case FEC_LAYOUT_360VIDEO_PANO_180V: return 1;
		case FEC_LAYOUT_P360FE: return 1;
		case FEC_LAYOUT_1O1R1P: return 3;
		case FEC_LAYOUT_PT: return 1;
		case FEC_LAYOUT_1P1R: return 2;
		case FEC_LAYOUT_2P180_O: return 2;
		case FEC_LAYOUT_LDC: return 1;
		case FEC_LAYOUT_P180_ONELINE: return 1;
		default:
			return 0;
	}	
}

bool check_app_legal(int app_type, int mode)
{
	switch (mode) {
		case FEC_LAYOUT_P180_A: 
		case FEC_LAYOUT_P180_O:
		case FEC_LAYOUT_P180_M: 	
		case FEC_LAYOUT_P180_C: 	
		case FEC_LAYOUT_P180_W:
		case FEC_LAYOUT_1P2R: 
		case FEC_LAYOUT_360VIDEO_PANO_180V: 
		case FEC_LAYOUT_1O1R1P:
		case FEC_LAYOUT_P180_ONELINE:
		case FEC_LAYOUT_2P180_O:	{
			if (VMF_FEC_APP_WALL != app_type) {
				printf("[%s] Warning: app_type %d should be VMF_FEC_APP_WALL (2)\n", __func__, app_type);
			}
			return (VMF_FEC_APP_WALL == app_type);
		}
		case FEC_LAYOUT_P360: 
		case FEC_LAYOUT_P360_SEPE:
		case FEC_LAYOUT_P360_HALF:
		case FEC_LAYOUT_360VIDEO_PANO_360FE: 			
		case FEC_LAYOUT_P360FE: {
			if (VMF_FEC_APP_WALL == app_type) {
				printf("[%s] Warning: app_type %d should NOT be VMF_FEC_APP_WALL (2)\n", __func__, app_type);
			}
			return (VMF_FEC_APP_WALL != app_type);
		}
		case FEC_LAYOUT_ORI:
		case FEC_LAYOUT_4R_HCUT:
		case FEC_LAYOUT_4R:
		case FEC_LAYOUT_2R:
		case FEC_LAYOUT_1O3R: 		
		case FEC_LAYOUT_1R: 
		case FEC_LAYOUT_PT:
		case FEC_LAYOUT_1P1R:
		case FEC_LAYOUT_LDC:
			return true;
		default: 
			return false;
	}	
}

int set_fec_layout(FECHandle *ptctx)
{
	printf("[set_fec_layout] Mode = %d\n", ptctx->mode);
/*
	printf("[set_fec_layout] dwCanvasWidth(%u), dwCanvasHeight(%u), dwVideoWidth(%u), dwVideoHeight(%u), dwVideoPosX(%u), dwVideoPosY(%u) \n", 
		ptctx->ptLytConfig->tLayout.dwCanvasWidth, ptctx->ptLytConfig->tLayout.dwCanvasHeight,
		ptctx->ptLytConfig->tLayout.dwVideoWidth, ptctx->ptLytConfig->tLayout.dwVideoHeight,
		ptctx->ptLytConfig->tLayout.dwVideoPosX, ptctx->ptLytConfig->tLayout.dwVideoPosY);
*/
	
	switch (ptctx->mode) {
		case FEC_LAYOUT_P360: 	
		case FEC_LAYOUT_P360_HALF:
		case FEC_LAYOUT_P360FE:
		case FEC_LAYOUT_ORI:	
		case FEC_LAYOUT_P180_A: 
		case FEC_LAYOUT_P180_O: 
		case FEC_LAYOUT_P180_M:
		case FEC_LAYOUT_P180_C:
		case FEC_LAYOUT_P180_W:
		case FEC_LAYOUT_PT: 
		case FEC_LAYOUT_1R:
		case FEC_LAYOUT_LDC:
		case FEC_LAYOUT_P180_ONELINE:
			ptctx->ptLytConfig[0].dwClearBackColor = 0;
			return VMF_FEC_LYT_Single(ptctx->ptSRCHandle, ptctx->ptLytConfig, ptctx->ptCellConfig);
		case FEC_LAYOUT_P360_SEPE:
			ptctx->ptLytConfig[0].dwClearBackColor = 0;
			return VMF_FEC_LYT_P360_Separated(ptctx->ptSRCHandle, ptctx->ptLytConfig, ptctx->ptCellConfig);
		case FEC_LAYOUT_4R: 
		case FEC_LAYOUT_1O3R:
		{
			int ret;
			ptctx->ptLytConfig[0].dwClearBackColor = 0;
			printf("[set_fec_layout]: FEC_LAYOUT_4R or FEC_LAYOUT_1O3R\n"); 
			ret = VMF_FEC_LYT_Quad(ptctx->ptSRCHandle, ptctx->ptLytConfig, ptctx->ptCellConfig);
			return ret;
		}
		case FEC_LAYOUT_1P2R: 
			ptctx->ptLytConfig[0].dwClearBackColor = 0;
			return VMF_FEC_LYT_Triple_Major_Top(ptctx->ptSRCHandle, ptctx->ptLytConfig, ptctx->ptCellConfig);
		case FEC_LAYOUT_360VIDEO_PANO_360FE: {
			unsigned int rectangle[2] = {0};
			unsigned int offset[2] = {0};
			VMF_FEC_P360_CONFIG_T *config = (VMF_FEC_P360_CONFIG_T*)(ptctx->ptCellConfig->pFecConfig);
			rectangle[0] = ptctx->ptLytConfig[0].tLayout.dwVideoWidth;
			if(VMF_FEC_APP_TABL == config->eAppType) {
				rectangle[1] = ptctx->ptLytConfig[0].tLayout.dwVideoHeight >> 1;				
			}
			else {
				rectangle[1] = offset[1] = ptctx->ptLytConfig[0].tLayout.dwVideoHeight >> 1;				
			}
			ptctx->ptLytConfig[0].dwClearBackColor = 1 | (0<<8) | (128<<16) | (128<<24);
			return VMF_FEC_LYT_Single_Ext(ptctx->ptSRCHandle, ptctx->ptLytConfig, ptctx->ptCellConfig, rectangle, offset);
			//return set_layout_360video_pano_360fe(ptctx->ptSRCHandle, ptctx->ptLytConfig, ptctx->ptCellConfig);
		}
		case FEC_LAYOUT_360VIDEO_PANO_180V: {
			unsigned int rectangle[2] = {0};
			unsigned int offset[2] = {0};
			rectangle[0] = ptctx->ptLytConfig[0].tLayout.dwVideoWidth >> 1;
			rectangle[1] = ptctx->ptLytConfig[0].tLayout.dwVideoHeight;
			ptctx->ptLytConfig[0].dwClearBackColor = 1 | (0<<8) | (128<<16) | (128<<24);
			
			return VMF_FEC_LYT_Single_Ext(ptctx->ptSRCHandle, ptctx->ptLytConfig, ptctx->ptCellConfig, rectangle, offset);
			//return set_layout_360video_pano_180v(ptctx->ptSRCHandle, ptctx->ptLytConfig, ptctx->ptCellConfig);
		}
		
		case FEC_LAYOUT_1O1R1P:
			ptctx->ptLytConfig[0].dwClearBackColor = 0; 
			return VMF_FEC_LYT_Triple_Major_Bottom(ptctx->ptSRCHandle, ptctx->ptLytConfig, ptctx->ptCellConfig);
		case FEC_LAYOUT_4R_HCUT: 
			ptctx->ptLytConfig[0].dwClearBackColor = 0;
			printf("[set_fec_layout]: FEC_LAYOUT_4R_HCUT \n"); 
			return VMF_FEC_LYT_Quad_Hcut(ptctx->ptSRCHandle, ptctx->ptLytConfig, ptctx->ptCellConfig);
		case FEC_LAYOUT_1P1R:
		case FEC_LAYOUT_2P180_O:
			ptctx->ptLytConfig[0].dwClearBackColor = 0;
			return VMF_FEC_LYT_Double_Horizontal(ptctx->ptSRCHandle, ptctx->ptLytConfig, ptctx->ptCellConfig);
		case FEC_LAYOUT_2R:
			ptctx->ptLytConfig[0].dwClearBackColor = 0;
			return VMF_FEC_LYT_Double_Vertical(ptctx->ptSRCHandle, ptctx->ptLytConfig, ptctx->ptCellConfig);
		default: 
			return -1;
	}		
		//! setup layout	
}

static inline void set_focal(float* org_focal, float new_focal)
{
	if(FLT_MAX != new_focal) {
		if(FEC_FOCAL_MAX < new_focal)
			*org_focal = FEC_FOCAL_MAX;
		else if(FEC_FOCAL_MIN > new_focal)
			*org_focal = FEC_FOCAL_MIN;
		else
			*org_focal = new_focal;	
	}
}

static inline void set_zoom(float* org_zoom, float new_zoom)
{
	if(FLT_MAX != new_zoom) {	
		if(FEC_ZOOM_MAX < new_zoom)
			*org_zoom = FEC_ZOOM_MAX;
		else if(FEC_ZOOM_MIN > new_zoom)
			*org_zoom = FEC_ZOOM_MIN;
		else
			*org_zoom = new_zoom;
	}
}

static inline float set_ceil_tabl_pan(float new_pan)
{
	//! pan rule: 0 > 180 > -180 > 0 > 180
	if (new_pan > FEC_PAN_MAX) {
		return (360 - new_pan) * -1;
	} else if (new_pan < FEC_PAN_MAX * -1) {
		return 360 + new_pan;
	}	
	else
		return new_pan;
}

static inline float set_ceil_tabl_tilt(float new_tilt)
{
	if (new_tilt > FEC_TILT_MAX) {
		return FEC_TILT_MAX;
	} else if (new_tilt < FEC_TILT_MIN) {
		return FEC_TILT_MIN;
	}	
	else
		return new_tilt;
}

static inline float set_wall_pan(float new_pan)
{	
	if (new_pan > FEC_PAN_WALL_MAX) {
		return FEC_PAN_WALL_MAX;
	} else if (new_pan < FEC_PAN_WALL_MIN) {
		return FEC_PAN_WALL_MIN;
	}	
	else
		return new_pan;		
}

static inline float set_wall_tilt(float new_tilt)
{
	if (new_tilt > FEC_TILT_MAX) {
		return FEC_TILT_MAX;
	} else if (new_tilt < FEC_TILT_WALL_MIN) {
		return FEC_TILT_WALL_MIN;
	}	
	else
		return new_tilt;		
}

void update_PTZ_PTZ(VMF_FEC_PTZ_CONFIG_T* config, msg_fec_t *ptmsg)
{
	//if pan != FLT_MAX, set absolute value to pan.
	if (FLT_MAX != ptmsg->pan) {
		printf("set absolute pan = %f \n", ptmsg->pan);
		config->fPan = (VMF_FEC_APP_WALL != ptmsg->app_type)?set_ceil_tabl_pan(ptmsg->pan):set_wall_pan(ptmsg->pan);
		ptmsg->pan = FLT_MAX; //only do it one time in once command.	
	}

	if (FLT_MAX != ptmsg->tilt) {
		printf("set absolute tilt = %f \n", ptmsg->tilt);
		//! tile rule: 0 > 90 > 0 > -90 > 0 > 90
		config->fTilt = (VMF_FEC_APP_WALL != ptmsg->app_type)?set_ceil_tabl_tilt(ptmsg->tilt):set_wall_tilt(ptmsg->tilt);
		ptmsg->tilt = FLT_MAX;	//only do it one time in once command.
	}

	if (FLT_MAX != ptmsg->zoom) {
		printf("set absolute zoom = %f \n", ptmsg->zoom);
		set_zoom(&config->fZoom, ptmsg->zoom);
		ptmsg->zoom = FLT_MAX;	//only do it one time in once command.
	}
	
	if (FLT_MAX != ptmsg->pan_step) {
		float nextPan = config->fPan + ptmsg->pan_step;
		
		if (VMF_FEC_APP_WALL != ptmsg->app_type) {
			config->fPan = set_ceil_tabl_pan(nextPan);		
		}
		else {
			config->fPan = set_wall_pan(nextPan);
			if ( (FEC_PAN_WALL_MAX == fabsf(config->fPan)) && (-1 == ptmsg->step) ) {
				ptmsg->pan_step *= -1;	
			}
		}
	}
	
	if (FLT_MAX != ptmsg->tilt_step) {					
		float nextTilt = config->fTilt + ptmsg->tilt_step;

		if (VMF_FEC_APP_WALL != ptmsg->app_type) {
			config->fTilt = set_ceil_tabl_tilt(nextTilt);
			if ( (-1 == ptmsg->step) && ((FEC_TILT_MAX == config->fTilt) || (FEC_TILT_MIN == config->fTilt))  ) {
				ptmsg->tilt_step *= -1;	
			}		
		}
		else {
			config->fTilt = set_wall_tilt(nextTilt);
			if ( (FEC_TILT_MAX == fabsf(config->fTilt)) && (-1 == ptmsg->step) ) {
				ptmsg->tilt_step *= -1;	
			}
		}		
	}
	
	if (FLT_MAX != ptmsg->zoom_step) {
		set_zoom(&config->fZoom, config->fZoom + ptmsg->zoom_step);
		if ( (-1 == ptmsg->step) && ((FEC_ZOOM_MAX == config->fZoom) || (FEC_ZOOM_MIN == config->fZoom))  ) {
			ptmsg->zoom_step *= -1;	
		}				
	}	
}

void update_PTZ_360(VMF_FEC_P360_CONFIG_T* config, msg_fec_t *ptmsg)
{	
	if (FLT_MAX != ptmsg->pan) {
		printf("set absolute pan = %f \n", ptmsg->pan);
		config->fPan = set_ceil_tabl_pan(ptmsg->pan);
		ptmsg->pan = FLT_MAX; //only do it one time in once command.	
	}	

	if (FLT_MAX != ptmsg->tilt) {
		printf("set absolute tilt = %f \n", ptmsg->tilt);
		//! tile rule: 0 > 90 > 0 > -90 > 0 > 90
		config->fTilt = set_ceil_tabl_tilt(ptmsg->tilt);
		ptmsg->tilt = FLT_MAX;	//only do it one time in once command.
	}

	if (FLT_MAX != ptmsg->zoom) {
		printf("set absolute zoom = %f \n", ptmsg->zoom);
		set_zoom(&config->fZoom, ptmsg->zoom);
		ptmsg->zoom = FLT_MAX;	//only do it one time in once command.
	}
	
	if (FLT_MAX != ptmsg->pan_step) {
		config->fPan = set_ceil_tabl_pan(config->fPan + ptmsg->pan_step);					
	}
	
	if (FLT_MAX != ptmsg->tilt_step) {					
		config->fTilt = set_ceil_tabl_tilt(config->fTilt + ptmsg->tilt_step);
		if ( (-1 == ptmsg->step) && ((FEC_TILT_MAX == config->fTilt) || (FEC_TILT_MIN == config->fTilt))  ) {
			ptmsg->tilt_step *= -1;	
		}	
	}
	
	if (FLT_MAX != ptmsg->zoom_step) {
		set_zoom(&config->fZoom, config->fZoom + ptmsg->zoom_step);
		if ( (-1 == ptmsg->step) && ((FEC_ZOOM_MAX == config->fZoom) || (FEC_ZOOM_MIN == config->fZoom))  ) {
			ptmsg->zoom_step *= -1;	
		}	
	}		
}

void update_PTZ_180(VMF_FEC_P180_CONFIG_T* config, msg_fec_t *ptmsg)
{
	if (FLT_MAX != ptmsg->pan) {
		printf("set absolute pan = %f \n", ptmsg->pan);
		config->fPan = set_wall_pan(ptmsg->pan);
		ptmsg->pan = FLT_MAX; //only do it one time in once command.	
	}
	
	if (FLT_MAX != ptmsg->tilt) {
		printf("set absolute tilt = %f \n", ptmsg->tilt);
		//! tile rule: 0 > 90 > 0 > -90 > 0 > 90
		config->fTilt = set_wall_tilt(ptmsg->tilt);
		ptmsg->tilt = FLT_MAX;	//only do it one time in once command.
	}
					
	if (FLT_MAX != ptmsg->zoom) {
		printf("set absolute zoom = %f \n", ptmsg->zoom);
		set_zoom(&config->fZoom, ptmsg->zoom);
		ptmsg->zoom = FLT_MAX;	//only do it one time in once command.
	}
	
	if (FLT_MAX != ptmsg->pan_step) {
		config->fPan = set_wall_pan(config->fPan + ptmsg->pan_step);
		if ( (FEC_PAN_WALL_MAX == fabsf(config->fPan)) && (-1 == ptmsg->step) ) {
			ptmsg->pan_step *= -1;	
		}
	}
	
	if (FLT_MAX != ptmsg->tilt_step) {
		config->fTilt = set_wall_tilt(config->fTilt + ptmsg->tilt_step);
		if ( (FEC_TILT_MAX == fabsf(config->fTilt)) && (-1 == ptmsg->step) ) {
			ptmsg->tilt_step *= -1;	
		}
	}
	
	if (FLT_MAX != ptmsg->zoom_step) {
		set_zoom(&config->fZoom, config->fZoom + ptmsg->zoom_step);
		if ( (-1 == ptmsg->step) && ((FEC_ZOOM_MAX == config->fZoom) || (FEC_ZOOM_MIN == config->fZoom))  ) {
			ptmsg->zoom_step *= -1;	
		}
	}			
}

void update_PTZ_ORI(VMF_FEC_ORIG_CONFIG_T* config, msg_fec_t *ptmsg)
{
	if (FLT_MAX != ptmsg->zoom) {
		printf("set absolute zoom = %f \n", ptmsg->zoom);
		set_zoom(&config->fZoom, ptmsg->zoom);
		ptmsg->zoom = FLT_MAX;	//only do it one time in once command.
	}
}

void change_default_config(FECHandle *ptctx, int next_mode)
{
	printf("change_default_config()\n");
	switch (next_mode) {
		/*case FEC_LAYOUT_6R:
			load_fec_cell_6r(ptctx->ptCellConfig, ptctx->ptCellConfig[0].pFecConfig, ptctx->current_msg_->app_type);
			break;*/
		case FEC_LAYOUT_4R_HCUT: {
			load_fec_cell_4r(ptctx->ptCellConfig, ptctx->current_msg_->app_type, ptctx->bEisEnable);
			break;
		}
		case FEC_LAYOUT_4R: {
			load_fec_cell_4r(ptctx->ptCellConfig, ptctx->current_msg_->app_type, ptctx->bEisEnable);
			break;
		}
		case FEC_LAYOUT_1O3R: {
			load_fec_cell_1o3r(ptctx->ptCellConfig, ptctx->current_msg_->app_type);
			break;
		}
		case FEC_LAYOUT_1R: {
			load_fec_cell_1r(ptctx->ptCellConfig, ptctx->current_msg_->app_type, ptctx->bEisEnable);
			break;
		}
		case FEC_LAYOUT_2R: {
			load_fec_cell_2r(ptctx->ptCellConfig, ptctx->current_msg_->app_type, ptctx->bEisEnable);
			break;
		}
	}	
}

void fec_do_ptz_step(FECHandle *ptctx)
{
	// ===================== FishEyeController::FEC_State_Move::update(bool new_cmd)
	/* Do PTZ */
	printf("fec_update_parameter(), Do PTZ\n");
	unsigned int          i = 0;
	msg_fec_t * ptptz = NULL;
	unsigned int cell_cnt = get_cell_count(ptctx->mode);
	//! update ptz
	for (i = 0; i < cell_cnt; i++) {
		ptptz = &ptctx->cell_msgs_[i];
		
		if (0 != ptctx->cell_steps_[i])	{
			ptctx->ptCellConfig[i].dwFlag = 0;
			
			switch (ptctx->ptCellConfig[i].eFecMode) {
				case VMF_FEC_COEF_MODE_PTZ: {
					VMF_FEC_PTZ_CONFIG_T *config = (VMF_FEC_PTZ_CONFIG_T*)(ptctx->ptCellConfig[i].pFecConfig);
					update_PTZ_PTZ(config, ptptz);
					printf("[fec] cell_idx=%d, p: %2.2f, t:%2.2f, z:%2.2f \n", 
						i, config->fPan, config->fTilt, config->fZoom); 		
					//update_PTZ_PTZ()	
					break;
				}
				case VMF_FEC_COEF_MODE_P360: {
					VMF_FEC_P360_CONFIG_T *config = (VMF_FEC_P360_CONFIG_T*)(ptctx->ptCellConfig[i].pFecConfig);
					update_PTZ_360(config, ptptz);		
					break;
				}
				case VMF_FEC_COEF_MODE_P180: {
					VMF_FEC_P180_CONFIG_T *config = (VMF_FEC_P180_CONFIG_T*)(ptctx->ptCellConfig[i].pFecConfig);
					update_PTZ_180(config, ptptz);
					/*if (ptmsg->focal >= 0.1 && ptmsg->focal <= 1.5 ) {
						config->fFocalLength = ptmsg->focal;
					}	*/	
					break;
				}
				case VMF_FEC_COEF_MODE_ORIG: {
					VMF_FEC_ORIG_CONFIG_T *config = (VMF_FEC_ORIG_CONFIG_T*)(ptctx->ptCellConfig[i].pFecConfig);
					update_PTZ_ORI(config, ptptz);
					break;
				}
				default: {
					//ptctx->ptCellConfig[i].dwFlag = 0x01; //! skip when update coeff_only
					ptctx->process_cnt = 1;
				}
			}
		}
		else {
			//ptctx->ptCellConfig[i].dwFlag = 0x01;      //! skip when update coeff_only
			ptctx->cell_steps_[i] = 0; //! need not to move
		}
		
		//! update left steps
		if (0 < ptctx->cell_steps_[i]) ptctx->cell_steps_[i]--;
	}
	
}

void update_P180_config(VMF_FEC_P180_CONFIG_T *config, msg_fec_t *ptmsg) 
{
	set_focal(&config->fFocalLength, ptmsg->focal);	
	config->fDstOffsetX = (FLT_MAX != ptmsg->dst_offset_x)?ptmsg->dst_offset_x:config->fDstOffsetX;
	config->fDstOffsetY = (FLT_MAX != ptmsg->dst_offset_y)?ptmsg->dst_offset_y:config->fDstOffsetY;
	config->fDstXYRatio = (FLT_MAX != ptmsg->dst_xy_ratio)?ptmsg->dst_xy_ratio:config->fDstXYRatio;	
	config->eLensType = (UNSET_INT != ptmsg->lens)?(VMF_FEC_LENS_TYPE)ptmsg->lens:config->eLensType;
	config->fSpin = (FLT_MAX != ptmsg->spin)?ptmsg->spin:config->fSpin;
	if(VMF_FEC_MODE_PANO_180_WPERS == config->eModeType) {
		config->fRectCurvature = (FLT_MAX != ptmsg->curvature)?ptmsg->curvature:config->fRectCurvature;
		config->fRectSlope = (FLT_MAX != ptmsg->slope)?ptmsg->slope:config->fRectSlope;
	}	
}

void fec_update_parameter(FECHandle *ptctx)
{
	msg_fec_t *ptmsg = ptctx->current_msg_;
	bool bMountChanged = false;

	if(ptmsg->app_type != ptctx->app_type)
		bMountChanged = true;	

	if( ptctx->mode != ptmsg->mode ) {
		VMF_FEC_CELL_CONFIG_T* next_config = gptDefCell[ptmsg->mode];
		//! change layout mode
		if (next_config && (next_config != ptctx->ptCellConfig)) {
			
			ptctx->ptCellConfig = next_config;
			ptctx->ptLytConfig->bCoeffOnly = 0;
			memset(ptctx->cell_steps_, 0, sizeof(int) * FECCTRL_MAX_CELL_NUM);
		}
	}
	else
		ptctx->ptLytConfig->bCoeffOnly = 0;
	//! update msg and steps
	printf("fec_update_parameter(), update msg and steps\n");
	unsigned int cell_cnt = get_cell_count(ptmsg->mode);

	if(UNSET_INT != ptmsg->cell_idx && 0 <= ptmsg->cell_idx && ptmsg->cell_idx < (int)cell_cnt) {
		memcpy(&ptctx->cell_msgs_[ptmsg->cell_idx], ptmsg, sizeof(msg_fec_t));
		ptctx->cell_steps_[ptmsg->cell_idx] = ptctx->process_cnt;
	}
	//printf("up steps %d %d %d %d\n", ptctx->cell_steps_[0], ptctx->cell_steps_[1], ptctx->cell_steps_[2], ptctx->cell_steps_[3]);

	int nextMode = ptmsg->mode;
	if(bMountChanged || (ptctx->mode != ptmsg->mode) )
		change_default_config(ptctx, nextMode);

	switch(nextMode) {
		case FEC_LAYOUT_ORI : {
			VMF_FEC_ORIG_CONFIG_T *config = (VMF_FEC_ORIG_CONFIG_T*)(ptctx->ptCellConfig->pFecConfig);
			config->fDstOffsetX = (FLT_MAX != ptmsg->dst_offset_x) ? ptmsg->dst_offset_x : config->fDstOffsetX;
			config->fDstOffsetY = (FLT_MAX != ptmsg->dst_offset_y) ? ptmsg->dst_offset_y : config->fDstOffsetY;
			config->fDstXYRatio = (FLT_MAX != ptmsg->dst_xy_ratio) ? ptmsg->dst_xy_ratio : config->fDstXYRatio;
			config->eAppType = ptmsg->app_type;
			break;	
		}
		case FEC_LAYOUT_P360 :
		case FEC_LAYOUT_P360_HALF :
		case FEC_LAYOUT_P360_SEPE :
		case FEC_LAYOUT_360VIDEO_PANO_360FE :
		case FEC_LAYOUT_P360FE : {				
			VMF_FEC_P360_CONFIG_T *config = (VMF_FEC_P360_CONFIG_T*)(ptctx->ptCellConfig->pFecConfig);
			set_focal(&config->fFocalLength, ptmsg->focal);
			config->eLensType = (UNSET_INT != ptmsg->lens)?(VMF_FEC_LENS_TYPE)ptmsg->lens:config->eLensType;
			config->eAppType = ptmsg->app_type;
			break;			
		}
		case FEC_LAYOUT_P180_A :
		case FEC_LAYOUT_P180_O : 
		case FEC_LAYOUT_P180_M :
		case FEC_LAYOUT_P180_C :
		case FEC_LAYOUT_P180_W :
		case FEC_LAYOUT_P180_ONELINE:
		case FEC_LAYOUT_360VIDEO_PANO_180V: {
			update_P180_config((VMF_FEC_P180_CONFIG_T*)(ptctx->ptCellConfig->pFecConfig), ptmsg);
			break;
		}
		//case FEC_LAYOUT_6R :
		case FEC_LAYOUT_4R_HCUT :
		case FEC_LAYOUT_4R :
		case FEC_LAYOUT_2R :
		case FEC_LAYOUT_1R : {
			if(UNSET_INT != ptmsg->cell_idx && 0 <= ptmsg->cell_idx && ptmsg->cell_idx < (int)cell_cnt) {
				VMF_FEC_PTZ_CONFIG_T *config = (VMF_FEC_PTZ_CONFIG_T*)(ptctx->ptCellConfig[ptmsg->cell_idx].pFecConfig);
				set_focal(&config->fFocalLength, ptmsg->focal);	
				config->eLensType = (UNSET_INT != ptmsg->lens)?(VMF_FEC_LENS_TYPE)ptmsg->lens:config->eLensType;
				config->eAppType = ptmsg->app_type;
			}
			break;
		}
		case FEC_LAYOUT_1P2R :{
			if(UNSET_INT != ptmsg->cell_idx && 0 <= ptmsg->cell_idx && ptmsg->cell_idx < (int)cell_cnt) {
				if(ptmsg->cell_idx == 0) {
					update_P180_config((VMF_FEC_P180_CONFIG_T*)(ptctx->ptCellConfig[0].pFecConfig), ptmsg);
				} else {
					VMF_FEC_PTZ_CONFIG_T *config = (VMF_FEC_PTZ_CONFIG_T*)(ptctx->ptCellConfig[ptmsg->cell_idx].pFecConfig);
					set_focal(&config->fFocalLength, ptmsg->focal);				
					config->eLensType = (UNSET_INT != ptmsg->lens)?(VMF_FEC_LENS_TYPE)ptmsg->lens:config->eLensType;	
				}	
			}
			break;
		}
		case FEC_LAYOUT_1O3R :{
			if(UNSET_INT != ptmsg->cell_idx && 0 <= ptmsg->cell_idx && ptmsg->cell_idx < (int)cell_cnt) {
				if(ptmsg->cell_idx > 0) {
					VMF_FEC_PTZ_CONFIG_T *config = (VMF_FEC_PTZ_CONFIG_T*)(ptctx->ptCellConfig[ptmsg->cell_idx].pFecConfig);
					set_focal(&config->fFocalLength, ptmsg->focal);			
					config->eLensType = (UNSET_INT != ptmsg->lens)?(VMF_FEC_LENS_TYPE)ptmsg->lens:config->eLensType;					
					config->eAppType = ptmsg->app_type;
				}	
			}
			break;
		}
		case FEC_LAYOUT_1O1R1P : {
			if(UNSET_INT != ptmsg->cell_idx && 0 <= ptmsg->cell_idx && ptmsg->cell_idx < (int)cell_cnt) {
				if(ptmsg->cell_idx == 2) {
					update_P180_config((VMF_FEC_P180_CONFIG_T*)(ptctx->ptCellConfig[2].pFecConfig), ptmsg);		
				} else if(ptmsg->cell_idx == 1) {
					VMF_FEC_PTZ_CONFIG_T *config = (VMF_FEC_PTZ_CONFIG_T*)(ptctx->ptCellConfig[1].pFecConfig);
					set_focal(&config->fFocalLength, ptmsg->focal);	
					config->eLensType = (UNSET_INT != ptmsg->lens)?(VMF_FEC_LENS_TYPE)ptmsg->lens:config->eLensType;							
				}	
			}
			break;
		}
		case FEC_LAYOUT_1P1R :{
			if(UNSET_INT != ptmsg->cell_idx && 0 <= ptmsg->cell_idx && ptmsg->cell_idx < (int)cell_cnt) {
				if(ptmsg->cell_idx == 0) {
					update_P180_config((VMF_FEC_P180_CONFIG_T*)(ptctx->ptCellConfig[0].pFecConfig), ptmsg);
				} else {
					VMF_FEC_PTZ_CONFIG_T *config = (VMF_FEC_PTZ_CONFIG_T*)(ptctx->ptCellConfig[ptmsg->cell_idx].pFecConfig);
					set_focal(&config->fFocalLength, ptmsg->focal);				
					config->eLensType = (UNSET_INT != ptmsg->lens)?(VMF_FEC_LENS_TYPE)ptmsg->lens:config->eLensType;
					config->fDstOffsetX = (FLT_MAX != ptmsg->dst_offset_x)?ptmsg->dst_offset_x:config->fDstOffsetX;
					config->fDstOffsetY = (FLT_MAX != ptmsg->dst_offset_y)?ptmsg->dst_offset_y:config->fDstOffsetY;	
				}	
			}
			break;
		}
		case FEC_LAYOUT_2P180_O :{
			if(UNSET_INT != ptmsg->cell_idx && 0 <= ptmsg->cell_idx && ptmsg->cell_idx < (int)cell_cnt) {
				update_P180_config((VMF_FEC_P180_CONFIG_T*)(ptctx->ptCellConfig[0].pFecConfig), ptmsg);
                update_P180_config((VMF_FEC_P180_CONFIG_T*)(ptctx->ptCellConfig[1].pFecConfig), ptmsg);
			}
			break;
		}
	}

	printf("[%s]Next type: %d, next mode: %d\n", __func__, ptmsg->app_type, ptmsg->mode);
	ptctx->app_type = ptmsg->app_type;
	ptctx->mode = ptmsg->mode;
}

void fec_check_steps(FECHandle *ptctx)
{
	msg_fec_t *ptmsg = ptctx->current_msg_;
	unsigned int cell_cnt = get_cell_count(ptctx->mode);
	unsigned int i = 0;
	//! check max steps and update process_cnt
	printf("check max steps and update process_cnt = %d\n", ptctx->process_cnt);	

	if ((UNSET_INT != ptmsg->cell_idx) && (0 == ptctx->cell_steps_[ptmsg->cell_idx]) 
		 && (-1 == ptctx->process_cnt)) 
	{
		ptctx->process_cnt = 0;
	}
	else if (-1 != ptctx->process_cnt) {
		for (i = 0; i < cell_cnt; i++) {
			if (-1 == ptctx->cell_steps_[i]) {
				ptctx->process_cnt = -1;
				break;
			}
			else if (ptctx->process_cnt < ptctx->cell_steps_[i])
				ptctx->process_cnt = ptctx->cell_steps_[i];
		}
	}	
}

void* fec_control(void* handle)
{
	//pthread_detach(pthread_self());
	FECHandle *ptctx = (FECHandle*)handle;
	bool new_cmd = false;
	struct timespec now;
	struct timespec fec_wait_time;
	long temp_sec, temp_usec = 0;
	//int fps_counter = 0;
	//struct timeval tv_last;
	//struct timeval tv_fps;

	//gettimeofday(&tv_last, NULL);
	//tv_fps.tv_sec = 0;
	//tv_fps.tv_usec = ptctx->fps_duration;
	memset(&fec_wait_time, 0, sizeof(struct timespec));
	do {
		pthread_mutex_lock(&(ptctx->mutex));
		clock_gettime(CLOCK_MONOTONIC, &now);
		temp_usec = now.tv_nsec/1000 + 100000;
		temp_sec = temp_usec / 1000000;
		fec_wait_time.tv_sec = now.tv_sec + temp_sec;
		fec_wait_time.tv_nsec = (temp_usec - (temp_sec ? 1000000 : 0) ) * 1000;
		if ((0 == ptctx->process_cnt) && !(ptctx->new_msg) && !(ptctx->bTerminate)) {
			pthread_cond_timedwait(&ptctx->cond, &ptctx->mutex, &fec_wait_time);
			pthread_mutex_unlock(&(ptctx->mutex));
			continue;
		}
		if (ptctx->new_msg) {
			msg_fec_t *tmp = ptctx->current_msg_;
			ptctx->current_msg_ = ptctx->next_msg_;
			ptctx->next_msg_ = tmp;		
			new_cmd = true;
			ptctx->new_msg = false;
			fec_update_parameter(ptctx);
		}
		ptctx->ptLytConfig->eGridSize = VMF_FEC_GRID_8X8;
		if(0 == ptctx->process_cnt)
		{			
			memset(ptctx->cell_steps_, 0, sizeof(int) * FECCTRL_MAX_CELL_NUM);
		}
		else
		{			
			/* Do PTZ step*/
			fec_do_ptz_step(ptctx);	
			if(new_cmd)
				fec_check_steps(ptctx);
		}

		if (0 < ptctx->process_cnt) {
			--ptctx->process_cnt;
		}

		set_fec_layout(ptctx);
		new_cmd = false;
		pthread_mutex_unlock(&(ptctx->mutex));
		/*{
			++fps_counter;
			if (ptctx->process_cnt == -1) {
				struct timeval tv_now;
				gettimeofday(&tv_now, NULL);
				uint32_t elapsed_t = ((tv_now.tv_sec - tv_last.tv_sec) * 1000000 + tv_now.tv_usec) - tv_last.tv_usec;
				uint32_t target_elapsed = ptctx->fps_duration * fps_counter;
				//! do fps ctrl after 0.2 sec
				if (target_elapsed > 200000 && elapsed_t < target_elapsed - 25000) {
					tv_fps.tv_usec = ptctx->fps_duration*fps_counter - 25000 - elapsed_t;
					select(0, NULL, NULL, NULL, &tv_fps);
				}

				if (tv_last.tv_sec != tv_now.tv_sec) {
					fps_counter = 0;
					tv_last.tv_sec = tv_now.tv_sec;
					tv_last.tv_usec = tv_now.tv_usec;
				}
			}
		}*/
	} while (!ptctx->bTerminate);
	return NULL;
}

/*void init_def_fec_layout()
{
	memset(&gptLyt, 0, sizeof(VMF_FEC_LYT_CONFIG_T)*FEC_LAYOUT_MAX_NUM );
	// Ori
	gptLyt[FEC_LAYOUT_ORI].dwClearBackColor = 1 | (25<<8) | (100<<16) | (200<<24);
	//P360
	gptLyt[FEC_LAYOUT_P360].dwClearBackColor = 1 | (25<<8) | (100<<16) | (200<<24);
}*/
int check_lens_mode(int lens_type, int layout_mode)
{
	switch (lens_type) {
		case VMF_FEC_LENS_STEREOGRAPHIC: 
		case VMF_FEC_LENS_EQUISOLIDANGLE: 
		case VMF_FEC_LENS_EQUIDISTANT: 	
		case VMF_FEC_LENS_ORTHOGRAPHIC:
		case VMF_FEC_LENS_USER_DEF:
			break;
		case VMF_FEC_LENS_VERT:
			if(FEC_LAYOUT_P180_O != layout_mode && FEC_LAYOUT_P180_M != layout_mode
				&& FEC_LAYOUT_P180_C != layout_mode && FEC_LAYOUT_P180_W != layout_mode) {
				printf("[streamer] Lens type(%d) does not support layout mode(%d). \n", lens_type, layout_mode);
				return -1;
			}
			break;
		case VMF_FEC_LENS_LUT:
			if(FEC_LAYOUT_P180_A != layout_mode && FEC_LAYOUT_4R != layout_mode
				&& FEC_LAYOUT_1R != layout_mode && FEC_LAYOUT_4R_HCUT != layout_mode) {
				printf("[streamer] Lens type(%d) does not support layout mode(%d). \n", lens_type, layout_mode);
				return -1;
			}
			break;
		case VMF_FEC_LENS_NODISTORT: {
			if(FEC_LAYOUT_ORI != layout_mode && FEC_LAYOUT_4R != layout_mode 
				&& FEC_LAYOUT_1R != layout_mode && FEC_LAYOUT_4R_HCUT != layout_mode 
				&& FEC_LAYOUT_1O3R != layout_mode && FEC_LAYOUT_P180_ONELINE != layout_mode) {
				printf("[streamer] Lens type(%d) does not support layout mode(%d). \n", lens_type, layout_mode);
				return -1;
			}				
			break;
		}		
		default: 
			printf("[streamer] Lens type(%d) and layout mode(%d) is not supported. \n", lens_type, layout_mode);
			return -1;
	}
	return 0;
}

int fec_init(HANDLE* fec_handle, fec_init_option* init_opt)
{
	if(NULL == fec_handle || NULL == init_opt)
		return -1;
	FECHandle* handle = *fec_handle = calloc(1, sizeof(FECHandle));

	if(!handle)
		return -1;

	handle->mode = init_opt->init_fec_mode;
	handle->app_type = init_opt->init_fec_app_type;
	handle->ptLytConfig = init_opt->lyt_config;
	handle->current_msg_ = &(handle->fec_msg_[0]);
	handle->next_msg_ = &(handle->fec_msg_[1]); 
	handle->ptCellConfig = gptDefCell[init_opt->init_fec_mode];
	handle->input_width = init_opt->input_width;
	handle->input_height = init_opt->input_height;
	handle->ptSRCHandle = init_opt->vsrc_handle;
	handle->current_msg_->output_index = init_opt->isp_index;	
	handle->current_msg_->mode = init_opt->init_fec_mode;			
	handle->current_msg_->pan = FLT_MAX;			
	handle->current_msg_->tilt = FLT_MAX;			
	handle->current_msg_->zoom = FLT_MAX;			
	handle->current_msg_->focal = FLT_MAX;		

	handle->current_msg_->cell_idx = UNSET_INT;		
	handle->current_msg_->step = UNSET_INT;     	
	handle->current_msg_->pan_step = FLT_MAX;		
	handle->current_msg_->tilt_step = FLT_MAX;	
	handle->current_msg_->zoom_step = FLT_MAX;	
	handle->current_msg_->curvature = FLT_MAX;	
	handle->current_msg_->slope = FLT_MAX;		
	handle->current_msg_->app_type = init_opt->init_fec_app_type;		
	handle->current_msg_->lens = gFecDefValue.lens_type;			
	handle->current_msg_->dst_offset_x = FLT_MAX;	
	handle->current_msg_->dst_offset_y = FLT_MAX; 
	handle->current_msg_->dst_xy_ratio = FLT_MAX;
	handle->bEisEnable = init_opt->bEisEnable;

	if(check_lens_mode(handle->current_msg_->lens, handle->current_msg_->mode)) {
		free(handle);
		*fec_handle = NULL;
		return -1;
	}

	pthread_mutex_init(&(handle->mutex), NULL); 
	pthread_cond_init(&(handle->cond), NULL);	

	pthread_mutex_lock(&(handle->mutex));
	set_fec_layout(handle);

	handle->bTerminate = false;
	pthread_attr_t SchedAttr;  
	struct sched_param SchedParam;	
	pthread_attr_init(&SchedAttr);  
	//! SCHED_OTHER   the standard round-robin time-sharing policy
	SchedParam.sched_priority = sched_get_priority_min(SCHED_OTHER);  
	pthread_attr_setschedparam(&SchedAttr, &SchedParam);  
	pthread_attr_setinheritsched(&SchedAttr, PTHREAD_EXPLICIT_SCHED);  
	pthread_attr_setschedpolicy(&SchedAttr, SCHED_OTHER);  
	int rnt = pthread_create(&handle->thread, &SchedAttr, fec_control, handle);
	pthread_attr_destroy(&SchedAttr);
	if(rnt) {
		printf("[streamer] fec_control thread create fail.(ret: %d)\n", rnt);
		handle->thread = 0; //! handle->thread is not defined if pthread_create fail.
	}
	pthread_mutex_unlock(&handle->mutex);
	return rnt;
}

void fec_init_def_cell(void* front_config, unsigned int app_mode, unsigned int fec_app_type, unsigned int bEisEnable)
{
	fec_load_config((VMF_VSRC_FRONTEND_CONFIG_T*)front_config, app_mode);
	init_def_cell(gptDefCell, fec_app_type, bEisEnable);
}

void fec_release_def_cell()
{
	int i, j, cells;

	for(i=0;i<FEC_LAYOUT_MAX_NUM;i++) {
		if(gptDefCell[i]) {
			cells = get_cell_count(i);
			for(j=0;j<cells;j++) {				
				if(gptDefCell[i][j].pFecConfig) {
					if(VMF_FEC_COEF_MODE_PT == gptDefCell[i][j].eFecMode) {
						VMF_FEC_PT_CONFIG_T* pPt_cfg = (VMF_FEC_PT_CONFIG_T*)(gptDefCell[i][j].pFecConfig);
						if(pPt_cfg->pCoeffData) {
							free(pPt_cfg->pCoeffData);
							pPt_cfg->pCoeffData = NULL;
						}
						if(pPt_cfg->pComplexCoeffData) {
							free(pPt_cfg->pComplexCoeffData);
							pPt_cfg->pComplexCoeffData = NULL;
						}
						
						if(pPt_cfg->pMrfCoeffData) {
							free(pPt_cfg->pMrfCoeffData);
							pPt_cfg->pMrfCoeffData = NULL;
						}
					}                    
                    free(gptDefCell[i][j].pFecConfig);
				}
			}            
			free(gptDefCell[i]);
		}
	}

	if(gFecDefValue.pszDatFile) {
		free(gFecDefValue.pszDatFile);
		gFecDefValue.pszDatFile = NULL;
	}
	
	if(gFecDefValue.pszComplexDatFile) {
		free(gFecDefValue.pszComplexDatFile);
		gFecDefValue.pszComplexDatFile = NULL;
	}

	if(gFecDefValue.pszMrfDatFile) {
		free(gFecDefValue.pszMrfDatFile);
		gFecDefValue.pszMrfDatFile = NULL;
	}
	
	if(gFecDefValue.tEis.pszCurveNodesPath)
		free(gFecDefValue.tEis.pszCurveNodesPath);

	if(gFecDefValue.tEis.tGyroConfig.pszPinName)
		free(gFecDefValue.tEis.tGyroConfig.pszPinName);

	if(gFecDefValue.pdwCurveLut) {
		free(gFecDefValue.pdwCurveLut);
		gFecDefValue.pdwCurveLut = NULL;
	}
	for(i = 0; i < 2; i++) {
		if(gFecDefValue.pdwDualCurveLut[i])
			free((void*)gFecDefValue.pdwDualCurveLut[i]);
		gFecDefValue.pdwDualCurveLut[i] = NULL;
	}
}

int fec_do_msg(HANDLE fec_handle, void* data)
{
	if(NULL == data || NULL == fec_handle)
		return -1;

	FECHandle* handle = (FECHandle*)fec_handle;
	msg_fec_t * new_fec = (msg_fec_t *)data;

	pthread_mutex_lock(&(handle->mutex));
	int next_type = (UNSET_INT == new_fec->app_type)?handle->app_type:new_fec->app_type;
	int next_layout_mode = ( UNSET_INT == new_fec->mode)?handle->mode:new_fec->mode;
	int next_lens_type = ( UNSET_INT == new_fec->lens)?handle->current_msg_->lens:new_fec->lens;
	printf("[New Msg] Next type: %d, Next mode: %d\n", next_type, next_layout_mode);
	if( !check_app_legal(next_type, next_layout_mode) || check_lens_mode(next_lens_type, next_layout_mode) ) {
		pthread_cond_signal(&(handle->cond));
		pthread_mutex_unlock(&(handle->mutex));
		return -1;	
	}

	new_fec->app_type = next_type;
	new_fec->mode = next_layout_mode;
	new_fec->lens = next_lens_type;
	memcpy((char *)(handle->next_msg_), (char *)data, sizeof(msg_fec_t));
	handle->new_msg = true;
	if(UNSET_INT != new_fec->step) {
		handle->process_cnt = (-1 == new_fec->step) ? -1 : (handle->process_cnt + new_fec->step);
	}
	pthread_cond_signal(&(handle->cond));
	pthread_mutex_unlock(&(handle->mutex));
	return 0;	
}

int fec_set_output_size(HANDLE fec_handle)
{
	if(NULL == fec_handle)
		return -1;	

	FECHandle* handle = (FECHandle*)fec_handle;
	pthread_mutex_lock(&(handle->mutex));
	set_fec_layout(handle);
	pthread_mutex_unlock(&(handle->mutex));
	return 0;
}

void fec_release(HANDLE fec_handle)
{
	if(NULL == fec_handle) return;

	FECHandle* handle = (FECHandle*)fec_handle;
	//pthread_mutex_lock(&(handle->mutex));
	handle->bTerminate = true;
	pthread_cond_signal(&(handle->cond));
	//pthread_mutex_unlock(&(handle->mutex));
	if(handle->thread && pthread_join(handle->thread, NULL))
		printf("[streamer] fec thread join failed!\n");
	pthread_mutex_destroy(&(handle->mutex));
	pthread_cond_destroy(&(handle->cond));	

	free(handle);
}

void fec_dual_sensor_compensation(unsigned int* bSenComp)
{
	*bSenComp = gFecDefValue.bSensorCompensation;
}

int fec_check_pt()
{
	FILE *fd = NULL;
	if(!gFecDefValue.pszDatFile) {
		printf("[streamer][PT mode] Dat file doesn't exist!!\n");
		return -1;
	}
	fd = fopen(gFecDefValue.pszDatFile, "r");
	if(fd) {
		fclose(fd);
	} else {
		printf("[streamer][PT mode] Unable to open dat file: %s.\n", gFecDefValue.pszDatFile);
		return -1;
	}

	if(gFecDefValue.pszComplexDatFile) {
		fd = fopen(gFecDefValue.pszComplexDatFile, "r");
		if(fd) {
			fclose(fd); 
		} else {
			printf("[streamer][PT mode] Unable to open Complex Dat file: %s.\n", gFecDefValue.pszComplexDatFile);
		}
	} else {
		printf("[streamer][PT mode] Warning: No Complex Dat file in PT mode.\n");
	}
	
	if(gFecDefValue.pszMrfDatFile) {
		fd = fopen(gFecDefValue.pszMrfDatFile, "r");
		if(fd) {
			fclose(fd); 
		} else {
			printf("[streamer][PT mode] Unable to open MRF Dat file : %s.\n", gFecDefValue.pszMrfDatFile);
		}
	} else {
		printf("[streamer][PT mode] Warning: No MRF Dat file in PT mode.\n");
	}	
	return 0;
}

int update_fec_pt( char* dat_path )
{
	int cells, j;
	int ret =0;
	if(NULL == dat_path){
		printf("[streamer][PT mode] Invalid dat file \n");
		return -1;
	}
	//Update dat file
	if(gFecDefValue.pszDatFile) {
		free(gFecDefValue.pszDatFile);
	}
	gFecDefValue.pszDatFile = strdup(dat_path);
	if(!gFecDefValue.pszDatFile) {
		printf(" [%s:%d] Cant copy DAT file \n",__func__,__LINE__);
		return -1;
	}

	//Update VMF_FEC_PT_CONFIG_T
	if(gptDefCell[FEC_LAYOUT_PT]) {
		cells = get_cell_count(FEC_LAYOUT_PT);
		for(j=0;j<cells;j++) {
			if(gptDefCell[FEC_LAYOUT_PT][j].pFecConfig) {
				if(VMF_FEC_COEF_MODE_PT == gptDefCell[FEC_LAYOUT_PT][j].eFecMode) {
					VMF_FEC_PT_CONFIG_T* pPt_cfg = (VMF_FEC_PT_CONFIG_T*)(gptDefCell[FEC_LAYOUT_PT][j].pFecConfig);
					if(pPt_cfg->pCoeffData){
						free(pPt_cfg->pCoeffData);
						pPt_cfg->pCoeffData = NULL;
					}					
					struct stat st;
					FILE *fpDat = fopen(gFecDefValue.pszDatFile, "r");
					if (fpDat) {
						if (fstat(fileno(fpDat), &st) < 0) {
							fprintf(stderr, "Cannot determine size of %s: %s\n", gFecDefValue.pszDatFile, strerror(errno));
							ret =-1;
						}
						else {
							pPt_cfg->dwCoeffDataSize=st.st_size;
							pPt_cfg->pCoeffData = malloc(st.st_size);
							if (fread(pPt_cfg->pCoeffData, pPt_cfg->dwCoeffDataSize, 1, fpDat) != 1) {
								fprintf(stderr, "Read %s failed: %s\n", gFecDefValue.pszDatFile, strerror(errno));
								ret =-1;
							}
						}
						fclose(fpDat);
					}
					else {
						fprintf(stderr, "Open %s failed: %s\n", gFecDefValue.pszDatFile, strerror(errno));
						ret = -1;
					}
				}
			}
		}
	}

	return ret;
}

void set_eis(VMF_EIS_INIT_T* ptEisInit)
{
	EIS_T* ptEis = &gFecDefValue.tEis;
	ptEisInit->pszLensCurveNodesPath = ptEis->pszCurveNodesPath;
	ptEisInit->pszLogPath = NULL;
	ptEisInit->fGyroDataGain = ptEis->fGyroDataGain;
	ptEisInit->dwGridSection = ptEis->dwGridSection;
	ptEisInit->dwMaxGridSection = (ptEis->dwMaxGridSection >= ptEis->dwGridSection)?ptEis->dwMaxGridSection:ptEis->dwGridSection;
	ptEisInit->fCropRatio = ptEis->fCropRatio;
	ptEisInit->dwImageType = ptEis->dwImageType;
	ptEisInit->dwProcessMode = ptEis->dwProcessMode;
	ptEisInit->dwCoordinateTransform[0] = ptEis->dwCoordinateTransform[0];
	ptEisInit->dwCoordinateTransform[1] = ptEis->dwCoordinateTransform[1];
	ptEisInit->dwCoordinateTransform[2] = ptEis->dwCoordinateTransform[2];
	ptEisInit->sqwTimeOffset = ptEis->sqwTimeOffset;
	ptEisInit->bImageRotate180 = ptEis->bImageRotate180;
	ptEisInit->sdwReadoutTimeOffset = ptEis->sdwReadoutTimeOffset;
	ptEisInit->fReadoutTimeRatio = ptEis->fReadoutTimeRatio;
	ptEisInit->bForceOriRs = ptEis->bForceOriRs;
	memcpy(&ptEisInit->tGyroConfig, &ptEis->tGyroConfig, sizeof(VMF_VSRC_GYRO_CONFIG_T));
}
