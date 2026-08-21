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
#ifndef CONFIG_ASC_H
#define CONFIG_ASC_H

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Autoscene task option flag enumeration
 */
typedef enum
{
	//! ASC task option flag: asc
	VMF_ASC_TASK_OPTION_ASC,

	//! ASC task option flag: ae
	VMF_ASC_TASK_OPTION_AE,

	//! ASC task option flag: awb
	VMF_ASC_TASK_OPTION_AWB,

	VMF_ASC_TASK_OPTION_MAX,
} VMF_ASC_TASK_OPTION_FLAG_T;

/*
 * A data structure for autoscene task general option
 */
typedef struct
{
	//! A data for ASC Task option flag
    VMF_ASC_TASK_OPTION_FLAG_T eOptionFlags;
   	
   	//! A pointer to user data
    void* pData; 
} VMF_ASC_TSK_OPTION_T;

/*
 * Auto scene option flag enumeration
 */
typedef enum
{
	//! ASC option flag: set frequency
	ASC_OPTION_SET_FREQUENCY,

	//! ASC option flag: auto exposure mode
	ASC_OPTION_SET_AUTO_EXPOSURE_MODE,

	//! ASC option flag: set exposure level
	ASC_OPTION_SET_EXPOSURE_LEVEL,

	//! ASC option flag: set exposure min shutter
	ASC_OPTION_SET_AUTO_EXPOSURE_MIN_SHUTTER,

	//! ASC option flag: set exposure max shutter
	ASC_OPTION_SET_AUTO_EXPOSURE_MAX_SHUTTER,

	//! ASC option flag: set exposure min gain
	ASC_OPTION_SET_AUTO_EXPOSURE_MIN_GAIN,

	//! ASC option flag: set exposure max gain
	ASC_OPTION_SET_AUTO_EXPOSURE_MAX_GAIN,

	//! ASC option flag: set slow frame rate
	ASC_OPTION_SET_SLOW_FRAME_RATE,

	//! ASC option flag: set wdr ratio
	ASC_OPTION_SET_WDR_RATIO,

	//! ASC option flag: set iris mode
	ASC_OPTION_SET_IRIS_MODE,

	//! ASC option flag: set auto iris active time
	ASC_OPTION_SET_AUTO_IRIS_ACTIVE_TIME,

	//! ASC option flag: set auto exposure lock
	ASC_OPTION_SET_AUTO_EXPOSURE_LOCK,

	//! ASC option flag: set auto white balance mode 
	ASC_OPTION_SET_AUTO_WHITE_BALANCE_MODE,

	//! ASC option flag: set auto white balance lock
	ASC_OPTION_SET_AUTO_WHITE_BALANCE_LOCK,

	//! ASC option flag: set blight level
	ASC_OPTION_SET_BRIGHT_LEVEL,

	//! ASC option flag: set contrast level
	ASC_OPTION_SET_CONTRAST_LEVEL,

	//! ASC option flag: set saturation level
	ASC_OPTION_SET_SATURATION_LEVEL,

	//! ASC option flag: set 2d noise 0 reduction level
	ASC_OPTION_SET_BNR2D0_NOISE_REDUCTION,

	//! ASC option flag: set 2d noise 1 reduction level
	ASC_OPTION_SET_BNR2D1_NOISE_REDUCTION,

	//! ASC option flag: set 2d noise 2 reduction level
	ASC_OPTION_SET_BNR2D2_NOISE_REDUCTION,

	//! ASC option flag: set 3d noise reduction level
	ASC_OPTION_SET_BNR3D_NOISE_REDUCTION,

	//! ASC option flag: set 2d noise y reduction level
	ASC_OPTION_SET_YNR2D_NOISE_REDUCTION,

	//! ASC option flag: set 3d noise y reduction level
	ASC_OPTION_SET_YNR3D_NOISE_REDUCTION,

	//! ASC option flag: set sharpness level
	ASC_OPTION_SET_SHARPNESS_LEVEL,

	//! ASC option flag: set tm level
	ASC_OPTION_SET_TM_LEVEL,

	//! ASC option flag: set ccmr mode
	ASC_OPTION_SET_CCMR_MODE,

	//! ASC option flag: set mono
	ASC_OPTION_SET_MONO,

	//! ASC option flag: set hight light compress
	ASC_OPTION_SET_HIGH_LIGHT_COMPRESS,

	//! ASC option flag: set defog
	ASC_OPTION_SET_DEFOG,

	//! ASC option flag: set sgc ration
	ASC_OPTION_SET_SGC_RATIO,
	
	//! ASC option flag: set fas
	ASC_OPTION_SET_FAS,

	//! ASC option flag: reserved
	VMF_ASC_RESERVED,
	
	//! ASC option flag: set dualcam sync
	ASC_OPTION_SET_DUALCAM_SYNC,
	
	//! ASC option flag: set autoscene mode
	ASC_OPTION_SET_MODE,

	//! ASC option flag: set autoscene trigger time
	ASC_OPTION_SET_TRIGGER_TIME,

	//! ASC option flag: set camera sync
	ASC_OPTION_SET_CAMERA_SYNC,

	//! ASC option flag: set sync dominant
	ASC_OPTION_SET_SYNC_DOMINANT,

	VMF_ASC_RESERVED_MAX,
} VMF_ASC_OPTION_FLAG_T;

/*
 * A data structure for autoscene general option
 */
typedef struct
{
	//! A data for  ASC option flag
	VMF_ASC_OPTION_FLAG_T eOptionFlags;

	//! A data for ASC handle index (Available in dual lens 360 mode)
	unsigned int dwIndex;

	//! A pointer data to user data
	void *pData; 
} VMF_ASC_OPTION_T;

/*
 * A data structure for auto white balance mode option, ASC_OPTION_SET_AUTO_WHITE_BALANCE_MODE & ASC_OPTION_SET_AUTO_WHITE_BALANCE_LOCK
 */
typedef struct
{
	//! A data for AWB mode : DWORD (1: Full, 2: Customized, 3: Push hold)
	unsigned dwMode;

	//! A data for AWB lock : BOOL (1: AWB lock, 0: AWB unlock) 
	unsigned bLock;

  	//! A data for customized WB's R gain when dwMode = 2 : DWORD (range 1~8191,  1024 = 1x) 
	unsigned dwManualGainR;

  	//! A data for customized WB's G gain when dwMode = 2 : DWORD (range 1~8191,  1024 = 1x)
	unsigned dwManualGainG;

  	//! A data for customized WB's B gain when dwMode = 2 : DWORD (range 1~8191,  1024 = 1x) 	
	unsigned dwManualGainB;
} VMF_ASC_AWB_MODE_PARAM_T;

/*
 * A data structure for BNR2D option, ASC_OPTION_SET_BNR2D0_NOISE_REDUCTION & ASC_OPTION_SET_BNR2D1_NOISE_REDUCTION & ASC_OPTION_SET_BNR2D2_NOISE_REDUCTION
 */
typedef struct
{
	//! A data for BNR2D mode (0:Disable, 1:Enable, 2:Auto default:2)
	unsigned int dwMode;

	//! A data for BNR2D level (range:0~400, 100=1x, default:100)	
	unsigned int dwBNR2DLevel;
} VMF_ASC_BNR2D_PARAM_T;

/*
 * A data structure for BNR3D option, ASC_OPTION_SET_BNR3D_NOISE_REDUCTION
 */
typedef struct
{
	// A data for BNR3D mode (0:Disable, 1:Enable, 2:Auto default:2)
	unsigned int dwMode;
	// A data for BNR3D level (range:0~400, 100=1x, default:100)	
	unsigned int dwBNR3DLevel;
} VMF_ASC_BNR3D_PARAM_T;

/*
 * A data structure for YNR2D option, ASC_OPTION_SET_YNR2D_NOISE_REDUCTION
 */
typedef struct
{
	// A data for YNR2D mode (0:Disable, 1:Enable, 2:Auto default:2)
	unsigned int dwMode;
	// A data for YNR2D level (range:0~400, 100=1x, default:100)	
	unsigned int dwYNR2DLevel;
} VMF_ASC_YNR2D_PARAM_T;

/*
 * A data structure for YNR3D option, ASC_OPTION_SET_YNR3D_NOISE_REDUCTION
 */
typedef struct
{
	// A data for YNR3D mode (0:Disable, 1:Enable, 2:Auto default:2)
	unsigned int dwMode;
	// A data for YNR3D level (range:0~400, 100=1x, default:100)	
	unsigned int dwYNR3DLevel;
} VMF_ASC_YNR3D_PARAM_T;

/*
 * A data structure for high light compression option, ASC_OPTION_SET_HIGH_LIGHT_COMPRESS
 */
typedef struct
{
	//! A data for HLC enable : (1: enable, 0: disable)
	unsigned int bEnable;

	//! A data for HLC manual enable : (1: manual, 0: auto)
	unsigned int bManual;

	//! A data for HLC mask : (1: enable, 0: disable)
	unsigned int bMask;

	//! A data for HLC level : (range: 0~100)
	unsigned int dwLevel;

	/*! A data related to the Sensitivity of HLC Auto Mode  */
	unsigned int dwOverExpSensitivity;	

	/*! A data related to the HLC Auto Mode determine per frame   */
	unsigned int dwAutoCountTH;
} VMF_ASC_HLC_PARAM_T;

/*
 * A data structure for defog option, ASC_OPTION_SET_DEFOG
 */
typedef struct
{
	//! A data for defog enable : (1: enable, 0: disable)
	unsigned int bEnable;

	//! A data for defog level : (range: 0~100)
	unsigned int dwLevel;

	//! A data for defog sensitivity : (range: 0~31)
	unsigned int dwSensitivity;

	//!  A data for defog ShiftBit : (range: 1~15)
	unsigned int dwShiftBit;
} VMF_ASC_DEFOG_PARAM_T;

/*
 * A data structure for static gain control (SGC), ASC_OPTION_SET_SGC_RATIO
 */
typedef struct
{
	//! A data for SGC enable : (1: enable, 0: disable)
	unsigned int bEnable;

	//! A data array for SGC red color ratio : (range: 0~4096,  1024 = 1x) 
	unsigned int dwRedRatio[6];

	//! A data array for SGC green color ratio : (range: 0~4096,  1024 = 1x)
	unsigned int dwGreenRatio[6];

	//! A data array for SGC blue color ratio : (range: 0~4096,  1024 = 1x)
	unsigned int dwBlueRatio[6];
} VMF_ASC_SGC_PARAM_T;

/*
 *! A data structure for fusion auto switch (FAS)
 */
typedef struct
{
	/*!  A data for FAS enable : 0: disable, 1: enable */
	unsigned int bEnable;

	/*!  A data for FAS mode : 0: lock, 1: auto, 2: fix WDR, 3: fix linear, 4: fix gain and shutter */
	unsigned int dwMode;

	/*! A data For WDR gain threshold in FAS mode 4 */ 
	unsigned int dwWDRGainTH;

	/*! A data For WDR shutter threshold in FAS mode 4 */
	unsigned int dwWDRShutterTH;

	/*! A data For Linear gain threshold in FAS mode 4 */
	unsigned int dwLinearGainTH;

	/*! A data For Linear shutter threshold in FAS mode 4 */
	unsigned int dwLinearShutterTH;

	/*!  A data for number of skip frame while switching FAS mode */
	unsigned int dwSkipFrameNumber;
} VMF_ASC_FAS_PARAM_T;

#ifdef __cplusplus
}
#endif

#endif
