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
#ifndef CONFIG_VI_H
#define CONFIG_VI_H

#include <video_buf.h>

#define VMF_VI_MAX_CHN_NUM 14
#define VMF_VI_MAX_SEN_NUM 6
#define VMF_VI_MAX_FUS_NUM 3

#ifdef __cplusplus
extern "C" {
#endif

/*
 * video option flag
 */
typedef enum
{
	VI_OPTION_RESET = 1,

	//! video option: input source control
	VI_OPTION_INPUT_SOURCE = 2,

	//! video option: video size information
	VI_OPTION_SIZE = 3,

	//! video option: frame rate control
	VI_OPTION_FRAME_RATE = 4,

	//! video option: video mirror flip control
	VI_OPTION_MIRROR_FLIP = 5,

	//! video option: power frequency control
	VI_OPTION_FREQUENCY = 6,

	//! video option: HDR mode control
	VI_OPTION_WDR = 7,

	//! video option: auto exposure info
	VI_OPTION_AUTO_EXPOSURE = 8,

	//! video option: white balance gain control
	VI_OPTION_AUTO_WHITE_BALANCE = 9,

	//! video option: ISP control
	VI_OPTION_ISP = 10,

	//! video option: decompanding control
	VI_OPTION_DECOMPANDING = 11,

	//! video option: companding control
	VI_OPTION_COMPANDING = 12,

	//! video option: black clamp control
	VI_OPTION_BLACK_CLAMP = 13,

	//! video option: luma map control
	VI_OPTION_LMAP = 14,

	//! video option: luma map histogram control
	VI_OPTION_LMAP_HIST = 15,

	//! video option: luma map LSC control
	VI_OPTION_LMAP_LSC = 16,

	//! video option: sensor direct access (Set only)
	VI_OPTION_SENSOR_DIRECT_ACCESS = 17,

	//! video option: detect standard control (Get only)
	VI_OPTION_AUTO_DETECT_STD = 18,

	//! video option: sensor information (Get only)
	VI_OPTION_SENSOR_INFO = 19,

	//! video option: reserved
	VI_OPTION_RESERVED,

	//! video option: get video frame format (Get only)
	VI_OPTION_GET_VIDEO_FRAME_FORMAT,

	//! video option: video size config (VMF_VI_SIZE_CONFIG_T)
	VI_OPTION_SIZE_CONFIG,

	//! video option: interface (VMF_VI_INTERFACE_INFO_T) (Get only)
	VI_OPTION_INTERFACE,

	//! video option: binning (VMF_VI_BINNING_INFO_T)
	VI_OPTION_BINNING,

	//! video option: reserved max
	VI_OPTION_RESERVED_MAX
} VMF_VI_OPTION_FLAG_T;

/*
 * Video signal format enumeration
 */
typedef enum
{
    VMF_VI_SIGNAL_FORMAT_PROGRESSIVE_RAW = 1,
    VMF_VI_SIGNAL_FORMAT_INTERLACE_CCIR656 = 2,
    VMF_VI_SIGNAL_FORMAT_PROGRESSIVE_CCIR656 = 3,
    VMF_VI_SIGNAL_FORMAT_BAYER_PATTERN = 4,
    VMF_VI_SIGNAL_FORMAT_PROGRESSIVE_RAW_16BITS = 5,
    VMF_VI_SIGNAL_FORMAT_PROGRESSIVE_BT1120 = 6,
    VMF_VI_SIGNAL_FORMAT_INTERLACE_BT1120 = 7,
	VMF_VI_SIGNAL_FORMAT_RGB24 = 8,
	VMF_VI_SIGNAL_FORMAT_INTERLACE_RAW = 9,
	VMF_VI_SIGNAL_FORMAT_INTERLACE_RAW_16BITS = 10,
	VMF_VI_SIGNAL_FORMAT_RGB16 = 11,
	VMF_VI_SIGNAL_FORMAT_INTERLEAVE_RGB16 = 12,
	VMF_VI_SIGNAL_FORMAT_INTERLEAVE_RGB24 = 13
} VMF_VI_SIGNAL_FORMAT;

/*
 * A data structure for video size information
 */
typedef struct
{
	unsigned int dwSensorStartPixel;
	unsigned int dwSensorStartLine;
	unsigned int dwInWidth;
	unsigned int dwInHeight;
	unsigned int dwStartPixel;
	unsigned int dwStartLine;
	unsigned int dwCapWidth;
	unsigned int dwCapHeight;
	unsigned int bByrBinEn;
	unsigned int dwByrBinSize;
} VMF_VI_SIZE_INFO_T;

typedef int (*VMF_VI_BINNING_FUNC)(void *); 

/*
 * A data structure for video size option ( sensor -> (cap_in) -> vic -> (cap_out))
 */
typedef struct
{
	//! A data for max width (max width of the output buffer, also be the stride, CANNOT be changed by SetOption)
	unsigned int dwMaxWidth;

	//! A data for max height (max height of the output buffer, CANNOT be changed by SetOption)
	unsigned int dwMaxHeight;

	//! A data for capture width (input frame width)
	unsigned int dwCapInWidth;

	//! A data for capture height (input frame height)
	unsigned int dwCapInHeight;

	//! A data for capture out width (capture width, must be multiple of 16)
	unsigned int dwCapOutWidth;

	//! A data for capture out height (capture height)
	unsigned int dwCapOutHeight;

	//! A data for start x (capture x-offset at sensor side)
	unsigned int dwCapInStartX;

	//! A data for start y (capture y-offset at sensor side)
	unsigned int dwCapInStartY;

	//! A data for start x (capture x-offset on cap_out frame, must be even number)
	unsigned int dwCapOutStartX;

	//! A data for start y (capture y-offset on cap_out frame)
	unsigned int dwCapOutStartY;

	//! A data of Bayer binning enable
	unsigned int bByrBinEn;

	//! A data of binning callback func
	VMF_VI_BINNING_FUNC fnViBinCallBack;
} VMF_VI_SIZE_CONFIG_T;

/*
 * A data structure for video option
 */
typedef struct
{
	//! A data for the index of target vi channel.
	unsigned int dwIndex;

	//! A data for option flag, which decides the type of data
	VMF_VI_OPTION_FLAG_T eOptionFlag;

	//! A pointer data for config data
	void* pData;
} VMF_VI_OPTION_T;

/*
 * A data structure for auto exposure info
 */
typedef struct
{
	//! A data for shutter
	unsigned int dwShutter;

	//! A data for gain
	unsigned int dwGain;

	//! A data for HDRratio
	unsigned int dwHDRratio;

	unsigned int adwReseved[8];
} VMF_VI_AE_SET_INFO_T;

/*
 * A data structure for video mirror flip control
 */
typedef struct
{
	//! A data for mirror enable
	unsigned int bMirrorEn;

	//! A data for flip enable
	unsigned int bFlipEn;
} VMF_VI_MIRROR_FLIP_CTRL_T;

/*
 * A data structure for white balance gain
 */
typedef struct
{
	//! A data for gain in gr channel
	unsigned int dwGainGr;

	//! A data for gain in r channel
	unsigned int dwGainR;

	//! A data for gain in b channel
	unsigned int dwGainB;

	//! A data for gain in gb channel
	unsigned int dwGainGb;
} VMF_VI_WHITE_BALANCE_GAIN_OPTION_T;


/*
 * A data structure for white balance gain control
 */
typedef struct
{
	//! A data for vic expose count
	unsigned int dwExposeCount;
	//! A point for multi white balance gain table buffer
	VMF_VI_WHITE_BALANCE_GAIN_OPTION_T* pWbGainTables;
	//! reserved point
	unsigned int *pdwOptInfo;
} VMF_VI_WB_GAIN_T;

/*
 * A data structure for companding/decompanding control
 */
typedef struct
{
	unsigned int bEnable;
	unsigned int adwOut[15];
	unsigned int adwIn[15];
	unsigned int dwInBit;
	unsigned int dwOutBit;
} VMF_VI_COMPAND_T;

/*
 * A data structure for black clamp control
 */
typedef struct
{
	unsigned int bEnable;
	unsigned int dwObGr;
	unsigned int dwObR;
	unsigned int dwObB;
	unsigned int dwObGb;
} VMF_VI_BLACK_CLAMP_T;

/*
 * A data structure for ISP control
 */
typedef struct
{
	VMF_VI_COMPAND_T tDecompanding;
	VMF_VI_BLACK_CLAMP_T tBlackClamp;
	VMF_VI_COMPAND_T tCompanding;
} VMF_VI_ISP_T;

typedef struct 
{
	int asdwRCoef[8];
	int asdwGCoef[8];
	int asdwBCoef[8];
	unsigned int adwShiftBit[3];
} VMF_IFP_RLSC_T;

typedef struct
{
	unsigned int dwRadius;
} VMF_IFP_LSC_T;

/*
 * A data structure for luma map LSC control in VIC
 */
typedef struct
{
	unsigned int bLscEn;
	unsigned int brLscEn;
	unsigned int dwLscSrc;
	unsigned int dwLscBlendWgt;
	unsigned int dwLscMapWidth;
	unsigned int dwLscMapHeight;
	unsigned int dwLscAmp;
	unsigned int dwLscRadius;
	unsigned int dwLscRadGain;
	unsigned int dwRlscCentX;
	unsigned int dwRlscCentY;
	int asdwrLscRCoef[8];
	int asdwrLscGCoef[8];
	int asdwrLscBCoef[8];
	unsigned int adwrLscSftBit[3];
	void* pbyLscTblBuf;
	unsigned int bLoadLscTbl;

	unsigned char abyPadding[4];

	VMF_IFP_RLSC_T tIFPrLSC;
	VMF_IFP_LSC_T tIFPLSC;
} VMF_VI_LMAP_LSC_T;

/*
 * A data structure for luma map control in VIC
 */
typedef struct
{
	unsigned int dwNormBit;
	unsigned int dwObR;
	unsigned int dwObG;
	unsigned int dwObB;
	unsigned int dwDgR;
	unsigned int dwDgG;
	unsigned int dwDgB;

	VMF_VI_LMAP_LSC_T tLscCtrl;
} VMF_VI_LMAP_T;

/*
 * A data structure for power frequency control
 */
typedef struct
{
	VMF_VIDEO_SIGNAL_FREQUENCY eSignalFreq;
} VMF_VI_FREQ_T;

/*
 * A data structure for frame rate control
 */
typedef struct
{
	unsigned int dwFPS;
} VMF_VI_FPS_T;

/*
 * A data structure for luma map histogram control
 */
typedef struct
{
	unsigned int dwOffsetX;
	unsigned int dwOffsetY;
	unsigned int dwInWidth;
	unsigned int dwInHeight;
	unsigned int bHistEn;
	unsigned int bHistWgtEn;
	unsigned int bMeanWgtEn;
	unsigned int dwLumaMode;
	unsigned int adwHistWgt[32];
} VMF_VI_LMAP_HIST_T;

/*
 * A data structure for input source control
 */
typedef struct
{
	VMF_VI_SIGNAL_FORMAT eInPixelFormat;
	VMF_VI_MIRROR_FLIP_CTRL_T tMirrorFlip;
	VMF_VI_SIZE_INFO_T tSizeInfo;
	unsigned int bTwoFieldEn;
	VMF_VI_FPS_T tFPS;
} VMF_VI_INPUT_SRC_T;


/*
 * A data structure for HDR mode control
 */
typedef struct
{
	unsigned int bEnable;
} VMF_VI_HDR_T;

/*
 * Enumeration for TW2866 standard
 */
typedef enum
{
	VMF_VI_TV_STD_NTSC = 0,
	VMF_VI_TV_STD_PAL	= 1,
	VMF_VI_TV_STD_UNKNOWN = 2,
} VMF_VI_TV_STD;

/*
 * A data structure for detect standard control
 */
typedef struct
{
	unsigned int bDataLost;
	VMF_VI_TV_STD eDetectStd;
} VMF_VI_DETECT_STD_T;

/*
 * A data structure for sensor information
 */
typedef struct
{
	//! A pointer for register data buffer address
	unsigned int *pdwDataBuf;
} VMF_VI_SENSOR_INFO_T;

/*
 * A data structure for sensor direct access
 */
typedef struct
{
	//! A data for register number
	unsigned int dwRegNum;
	//! A pointer for register buffer address
	unsigned int *pdwRegAddrBuf;
	//! A pointer for register data buffer address
	unsigned int *pdwRegDataBuf;
} VMF_VI_SENSOR_ACCESS_T;

/*
 * A data structure for binning info
 */
typedef struct {
	//! Note: 
	//! Sensor binning: The VIC input width must match the binning input width, 
	//!  				and the VIC input height must match the binning height. 
	//! VIC binning: The VIC width must differ from the binning width,
	//! 				and the VIC height must differ from the binning height.
	//! A data of VIC input Width
	unsigned int dwVicInWidth;
	//! A data of VIC input height
	unsigned int dwVicInHeight;
	//! A data of Binning width
	unsigned int dwBinningWidth;
	//! A data of Binning height
	unsigned int dwBinningHeight;
	//! A data of Binning stride
	unsigned int adwBinningStride[3];
	//! A data of Binning buffer size 
	unsigned int adwBinningSize[3];
	//! A data of Binning virtual buffer address
	unsigned char *pbyBinningVirBuf;
	//! A data of Binning physical buffer address
	unsigned char *pbyBinningPhyBuf;
	//! A data of Binning drop frame 
	//! Since binning could cause sensor in unstable state, 
	//! we need to drop frames until it stabilizes. 
	unsigned int dwDropFrame;
	//! A data of Binning Ifp resource folder
	char *pcIfpCfg;
	//! A data of vi binning callback 
	VMF_VI_BINNING_FUNC fnViBinningCallBack;
	//! A function address of Setting binning option
	void *pvCallingFuncAddr;
	//! A data of PQ mode (0:mode0, 1:mode1, 2:mode2, 3:mode3, range:0~3 default:0)
	unsigned int dwPQMode;
} VMF_VI_BINNING_CONTROL_T;

#ifdef __cplusplus
}
#endif

#endif

