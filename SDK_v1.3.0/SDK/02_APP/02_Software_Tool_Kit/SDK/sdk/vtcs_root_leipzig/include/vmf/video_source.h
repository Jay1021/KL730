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
#ifndef VIDEO_SOURCE_H
#define VIDEO_SOURCE_H

#include <config_isp.h>
#include <config_vsrc.h>
#include <config_fec.h>
#include <config_osd.h>
#include <config_asc.h>
#include <config_ae.h>
#include <text_render.h>
#include <gyro_daemon.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct vmf_vsrc_handle_t VMF_VSRC_HANDLE_T;
/**
 * An enumeration for VSRC application mode
 */
typedef enum
{
	VMF_VSRC_APP_MODE_NORMAL = 0,   //! VSRC application normal mode
	VMF_VSRC_APP_MODE_FUSION,       //! VSRC application fusion mode
	VMF_VSRC_APP_MODE_360,          //! VSRC application dual lens mode
	VMF_VSRC_APP_MODE_14BIT, 	    //! VSRC application 14BIT mode
	VMF_VSRC_APP_MODE_DMA422TO420,	//! Using alpha blending (YUV422 to YUV420) to replace IFP processing. (For IT6604)
	VMF_VSRC_APP_MODE_MULTI,        //! VSRC application multi sensor mode
	VMF_VSRC_APP_MODE_MAX,
} VMF_VSRC_APP_MODE;

/**
 * An enumeration for ISP mode
 */
typedef enum
{
	VMF_ISP_MODE_DISABLE = 0,   //! ISP mode disable
	VMF_ISP_MODE_FEC,      	    //! ISP FEC mode
	VMF_ISP_MODE_DI,            //! ISP DI mode
	VMF_ISP_MODE_RT,            //! ISP RT mode
	VMF_ISP_MODE_EIS            //! ISP EIS mode
} VMF_ISP_MODE;

typedef struct
{
	unsigned long long int qwTimeStamp;
	float afAccel[3];
	float afGyro[3];
} VMF_GYRO_DATA_T;


/**
 * An enumeration for ADC mode
 */
typedef enum
{
	VMF_ADC_2X8_MODE = 0,		//! ADC 2x8 mode
	VMF_ADC_2X7_MODE = 1,      	//! ADC 2x7 mode
} VMF_ADC_MODE;

/**
 * A structure for EIS initial configuration
 */
typedef struct
{
	char* pszLensCurveNodesPath;           //! Path to lens curve nodes file.
	char* pszLogPath;                      //! Path to record IMU data. (For debugging)
	float fGyroDataGain;                   //! Gyro data gain
	unsigned int dwGridSection;            //! Grid section 
	unsigned int dwMaxGridSection;         //! Maximun grid section
	float fCropRatio;                      //! Ratio of cropping the viewable frame for compensation. (Unit: %)
	unsigned int dwImageType;              //! 0:Full frame, 1:Circular, 2:Cropped circle
	unsigned int dwProcessMode;            //! 0:PTZ, 1:360, 2:180, 3:Original
	unsigned int dwCoordinateTransform[3]; //! 0:Positive X-Axis, 1:Positive Y-Axis, 2:Positive Z-Axis
	                                       //! 3:Negative X-Axis, 4:Negative Y-Axis, 5:Negative Z-Axis
	long long sqwTimeOffset;               //! Offset between VIC and Gyro sensor.(nanoseconds)
	VMF_VSRC_EIS_STATUS_CALLBACK_FUNC fnEisStatusCallback;  //! The callback function to show if EIS is out of boundary now.
	unsigned int bImageRotate180;          //! Input image rotate 180 degree
	int sdwReadoutTimeOffset;              //! Offset of VIC readout time
	float fReadoutTimeRatio;               //! Ratio of fusion readout time. Default: 1.0
	unsigned int bForceOriRs;              //! 0: Auto select resize method, 1: Force using original resize method
	VMF_VSRC_GYRO_CONFIG_T tGyroConfig;    //! Gyro daemon configurations
} VMF_EIS_INIT_T;

/**
 * A structure for VSRC fisheye initial config
 */
typedef struct
{
	VMF_FEC_COEF_MODE eCoeffMode;       //! FEC transformation mode
	VMF_FEC_METHOD eFecMethod;          //! FEC transformation method
	void *ptFecConfig;                  //! FEC transformation config according to eCoeffMode
	VMF_FEC_GRID_SIZE_TYPE eGridSize;   //! FEC transformation grid size
	unsigned int dwClearBackColor;      //! Stream background color, Byte 0: on-off flag, 1: y color, 2:u color, 3:v color

	float fFecCenterOffsetX;            //! FEC center horizontal offset
	float fFecCenterOffsetY;            //! FEC center vertical offset
	float fFecRadiusOffset;             //! FEC radius offset

	//! A data for user-defined lens curve node number, should not exceed VMF_FEC_CRV_FIT_NODE_MAX_NUM
	unsigned int dwLensCurveNodeNum;
	//! A data ayyay for curve fit nodes x
	float afLensCurveNodeX[VMF_FEC_CRV_FIT_NODE_MAX_NUM];
	//! A data array for curve fit nodes y
	float afLensCurveNodeY[VMF_FEC_CRV_FIT_NODE_MAX_NUM];
	VMF_EIS_INIT_T *ptEisInit;          //! EIS initial configuration
} VMF_VSRC_FEC_INIT_CONFIG_T;

typedef struct VMF_VSRC_IFP_OUTPUT_CONFIG_T {
	//! pri 
	unsigned int dwFourCCPriFmt;   //! primary fourCC format
	//! sub0
	unsigned int dwSub0Width;       //! sub0 width
	unsigned int dwSub0Height;      //! sub0 height
	//! sub1
	unsigned int dwSub1Width;       //! sub1 width
	unsigned int dwSub1Height;      //! sub1 height
	unsigned int dwFourCCSub1Fmt;   //! sub1 fourCC format 
	//! irsub
	unsigned int dwIrSubWidth;      //! irsub width
	unsigned int dwIrSubHeight;     //! irsub height
	//! md
	unsigned int dwMdWidth;         //! md width
	unsigned int dwMdHeight;        //! md height
} VMF_VSRC_IFP_OUTPUT_CONFIG_T;

/**
 * A structure for VSRC thermal config. Now it is only used in pico640 thermal sensor.
 */
typedef struct {
	unsigned int bVtempCorrectionEn;    //! A data of Vtemp Correction enable flag
	unsigned int dwThrVtempOffset;      //! A data of Vtemp offfset of thermal sensor (default: 658)
	unsigned int dwThrVtempColumnNum;   //! A data of Vtemp line number of thermal sensor (default: 2)
	unsigned int dwThrVtempUpdateNum;   //! A data of Vtemp update counts. (0: disable vtemp correction) 
} VMF_VSRC_THR_VTMP_CONFIG_T;

/**
 * A structure for VSRC thermal config.
 */
typedef struct {
	//! A data of ADC mode
	VMF_ADC_MODE eAdcMode;
	//! A data of thermal width
	unsigned int dwThrWidth;
	//! A data of thermal height 
	unsigned int dwThrHeight;
	//! A data of vtemp config
	VMF_VSRC_THR_VTMP_CONFIG_T *ptVtempCfg;
	//! the VI Raw call back function 
	VMF_VSRC_VI_RAWDATA_FUNC fnViRawCallBack;
} VMF_VSRC_THR_CONFIG_T;

enum {
	VMF_LMAP_SENSOR_G, //! GAIN
	VMF_LMAP_SENSOR_S, //! SHUTTER
	VMF_LMAP_SENSOR_R, //! HDR-RATIO
	VMF_LMAP_SENSOR_M, //! HDR-MODE
	VMF_LMAP_SENSOR_MAX,
};

/**
 * A structure for luma map information
 */
typedef struct vmf_vsrc_lmap_info_t
{
	unsigned dwSec; //! The timestamp (second)
	unsigned dwUSec; //! The timestamp (microsecond)

	void *aapLmap[VMF_VI_MAX_SEN_NUM][VMF_VI_MAX_FUS_NUM]; //! The luma map buffer
	void *aapLmapHist[VMF_VI_MAX_SEN_NUM][VMF_VI_MAX_FUS_NUM]; //! The luma map histogram buffer
	unsigned aadwSensorInfo[VMF_VI_MAX_SEN_NUM][VMF_LMAP_SENSOR_MAX];
} VMF_VSRC_LMAP_INFO_T;

/**
 * A structure for luma map initial config
 */
typedef struct
{
	VMF_VSRC_LMAP_CORE_FUNC fnCoreCallback; //! The core callback function to process luma-map

	VMF_VSRC_LMAP_PROC_FUNC fnPreCallback; //! The preprocess callback function before core function
	VMF_VSRC_LMAP_PROC_FUNC fnPostCallback; //!The postprocess callback function after core function

	VMF_VSRC_LMAP_PROC_FUNC fnEntryCallback; //! The entry callback function at startup
	VMF_VSRC_LMAP_PROC_FUNC fnExitCallback; //! The exit callback function at the end

	VMF_VSRC_LMAP_PROC_FUNC fnDozeCallback; //! The doze callback function before sleep

	void *pData; //! The user specified data
} VMF_VSRC_LMAP_CONFIG_T;

/**
 * A structure for VSRC frontend initial config
 */
typedef struct
{
	unsigned int dwSensorConfigCount;           //! VIC sensor config count, range: 1 ~ VMF_IFP_FUSION_MAX_CHANNEL
	const char* apszSensorConfig[VMF_VI_MAX_CHN_NUM];   //! VIC sensor config file path.
	VMF_VSRC_IFP_OUTPUT_CONFIG_T tIfpOutConfig;                 //! ifp output config
	VMF_VSRC_FEC_INIT_CONFIG_T tFecInitConfig;                  //! fec initial config
	unsigned int bBinningEn;                                    //! 0: Disable binning, 1: Enable binning
	unsigned int bIfpEngCropEn;                                 //! 0: Disable ifp crop, 1: Enable ifp crop.
} VMF_VSRC_FRONTEND_CONFIG_T;

/**
 * A structure for Video 360 mode initial config
 */
typedef struct
{
    VMF_FEC_DUAL_OUTPUT_TYPE eDualOutputType;   //! The layout of dual type
	unsigned int dwBlendingWidth;               //! The blending width for V360 mode
	unsigned int dwSkipBlendingWidth;           //! The skip blending width for V360 mode on CPU blending
	unsigned int dwBlendingMode;                //! Weighted blending mode, 0: no blending, 1: blend by DMA, 2: blend by CPU.
	unsigned int dwDynamicWidth;                //! The dynamic width for V360 mode
	unsigned int dwSearchWidth;                 //! The search width for V360 mode
	unsigned int dwSearchHeight;                //! The search height for V360 mode
	unsigned int bMultiSsm;                     //! The flag to control using multiSsm on pipeline flow or single SSM on straight flow
	unsigned int bDualCamSync;                  //! 0: autoscene sync off, 1: autoscene sync on
	unsigned int bSensorCompensation;           //! 0: disable sensor compensation, 1: enable sensor compensation
	const char* pszSecondAutoSceneConfig;	    //! Second Autoscene config file path (For different sensor input)
	const char* pszSecondResourceDir;           //! Second resource directory

	//! Dynamic stitching using
	int sdwSearchStartX;    
	int sdwSearchStartY;
	int sdwSearchRange;
	int sdwCmpWidth;
	float fFlatThershold;
} VMF_VSRC_V360_INIT_CONFIG_T;

/**
 * A structure for Multi-VI mode initial config
 */
typedef struct
{
	const char *apszAutoSceneConfig[VMF_VI_MAX_SEN_NUM];
	const char *apszResourceDir[VMF_VI_MAX_SEN_NUM];
	unsigned int adwSyncGroup[VMF_VI_MAX_SEN_NUM];
} VMF_VSRC_MULTI_INIT_CONFIG_T;

/**
 * A structure for determine inside engine setting of VSRC
 */
typedef struct
{
    //! Buffer setting
	unsigned int dwReducingSSMUsage;	//! 0: Auto allocate SSM buffers
										//! 1: Restrict IFPE SSM buffer count to 1 and ISPE SSM buffer count to 2
										//! 2: Set maximun amount of IFPE SSM and ISPE SSM buffer up to ifp_buffer_count and isp_buffer_count
										//! 3: Allocate IFP and ISP SSM buffers up to ifp_buffer_count and isp_buffer_count at start time.
	unsigned int dwIfpeBufCount;        //! IFPE output buffer count. This value is valid while dwReducingSSMUsage is 2
								        //! 0: Auto allocate SSM buffers, 1~: IFPE buffer count
	unsigned int dwIspeBufCount;        //! ISPE output buffer count. This value is valid while dwReducingSSMUsage is 2
								        //! 0: Auto allocate SSM buffers, 2~: ISPE buffer count

    //! Output type
    unsigned int dwIfpOutDataType;       //! Set IFP output data type 0: auto 1: non-compress 2: compress               
    unsigned int dwIspOutDataType;       //! Set ISP output data type 0: auto 1: non-compress 2: compress     

    //! IFP
    unsigned int bOsdOnIFP;             //! Show text overlay on IFPE output    
	unsigned int dwEnlargeIfp;          //! 0: Disabled, 1: twice width and height of IFPE output	
	
    //! ISP
	VMF_ISP_MODE dwIspMode;             //! Determine ISP mode	

    //! Only for DI mode with MIPI interface
    unsigned int bYUV422Plane2Interlace;//! For YUV422 DI plane to interlace layout  
} VMF_VSRC_ENG_CONFIG_T;

/**
 * A structure for VMF video source initial config
 */
typedef struct
{
	VMF_VSRC_APP_MODE eAppMode;                     //! The application mode
	unsigned int dwFrontConfigCount;                //! The number of front config
	VMF_VSRC_FRONTEND_CONFIG_T* ptFrontConfig;      //! The pointer to front config array
	VMF_LAYOUT_T tMainLayout;                       //! Initial layout config of primary output
	VMF_VSRC_INIT_FUNC fnInitCallback;              //! The callback funcion after initialize sucessfully or failed
	VMF_VSRC_VI_SIGNAL_FUNC fnViSignalCallback;     //! The callback funcion to feedback VI signal
	VMF_VSRC_VI_RAWDATA_FUNC fnViRawDataCallback;   //! The callback funcion to dump VI raw data buffer
	                                                //! Before dumping VI raw data, user needs to call MemBroker_CacheInvalidate function
	                                                //! for VI raw data buffer to invalidate CPU cache.
	VMF_VSRC_ENG_CONFIG_T tEngConfig;               //! Inside engine IFP/ISP config

	const char* pszOutPinPrefix;	                //! SyncShareMemory writer prefix which length should not exceed VMF_MAX_SSM_NAME_PREFIX
	const char* pszAutoSceneConfig;	                //! Autoscene config file path
	const char* pszResourceDir;		                //! The path to resource directory

	unsigned int dwLinearFps;                       //! Setting linear fps after switching fusion to linear. 0: same as fusion fps, others: assigned fps
	unsigned int dwSkipFrames;                      //! Skip continues frames while switching Linear/Fusion
	unsigned int dwResumeAeStable;                  //! 0: Disable, 1~: Discard 1~ frames before AE stable (Maximun: 1~ frames)
	unsigned int dwResumeSkipFrames;                //! 0: No skip frame, 1~: Discard 1~ frames then do checking dwResumeAeStable
    void *ptCustomConfig;                           //! used by VMF_VSRC_THR_CONFIG_T/VMF_VSRC_V360_INIT_CONFIG_T

	VMF_VSRC_LMAP_CONFIG_T tLMCfg;                  //! Lmap init info
	unsigned int dwRsRateCtrl;                      //! 0: major rate 1: 1/2 major rate
} VMF_VSRC_INITOPT_T;

/**
 * A structure for FEC detail output config within VMF_VSRC_OUTPUT_CONFIG_T
 */
typedef struct
{
	VMF_FEC_INFO_T  *ptFecInfo;  //! The pointer to VMF_FEC_INFO_T
	VMF_FEC_COEF_MODE eFecMode;  //! Fec transformation mode
	unsigned int dwOffsetX;      //! Output horizontal offset in output stream
	unsigned int dwOffsetY;      //! Output vertical offset in output stream
} VMF_VSRC_OUTPUT_T;

/**
 * A struct for VMF video source FEC output config for multi-dewarp effect
 */
typedef struct
{
	VMF_LAYOUT_T tLayout;        //! layout of VSRC stream output
	unsigned int dwBackColor;    //! background color for VSRCbuffer output
	VMF_FEC_METHOD eFecMethod;   //! 0: Fec Gtr mode, 1: Fec coeffgen mode
	unsigned int dwOutputLength; //! the number of ptOutput
	VMF_VSRC_OUTPUT_T* ptOutput; //! the array of VMF_VSRC_OUTPUT_T
	unsigned int bDuplexMode;    //! 0: ISP duplex mode off, 1:ISP duplex mode on
	unsigned int bEisMode;       //! 0: EIS mode off, 1:EIS mode on
} VMF_VSRC_OUTPUT_CONFIG_T;

/**
 * @brief Function to initialize VMF video source.
 *
 * @param[in] ptInitOpt A pointer to the VMF_VSRC_INITOPT_T structure.
 * @return The handle of VMF video source.
 */
VMF_VSRC_HANDLE_T* VMF_VSRC_Init(const VMF_VSRC_INITOPT_T* ptInitOpt);

/**
 * @brief Function to re-initialize VMF video source.
 *
 * @param[in] ptHandle The handle of VMF video source.
 * @param[in] ptInitOpt A pointer to the VMF_VSRC_INITOPT_T structure.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VSRC_ReInit(VMF_VSRC_HANDLE_T* ptHandle, const VMF_VSRC_INITOPT_T* ptInitOpt);

/**
 * @brief Function to release VMF video source.
 *
 * @param[in] ptHandle The handle of VMF video source.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VSRC_Release(VMF_VSRC_HANDLE_T* ptHandle);

/**
 * @brief Function to start VMF video source.
 *
 * @param[in] ptHandle The handle of VMF video source.
 * @param[in] ptConfig A pointer to the VMF_VSRC_CONFIG_T structure.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VSRC_Start(VMF_VSRC_HANDLE_T* ptHandle, const VMF_VSRC_CONFIG_T* ptConfig);

/**
 * @brief Function to stop VMF video source.
 *
 * @param[in] ptHandle The handle of VMF video source.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VSRC_Stop(VMF_VSRC_HANDLE_T* ptHandle);

/**
 * @brief Function to resume VMF video source.
 *
 * @param[in] ptHandle The handle of VMF video source.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VSRC_Resume(VMF_VSRC_HANDLE_T* ptHandle);

/**
 * @brief Function to suspend VMF video source.
 *
 * @param[in] ptHandle The handle of VMF video source.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VSRC_Suspend(VMF_VSRC_HANDLE_T* ptHandle);

/**
 * @brief Function to configure video capture device.
 *
 * @param[in] ptHandle The handle of VMF video source.
 * @param[in] ptOptions An array of configurations.
 * @param[in] dwOptionNum The size of 'ptOption' array.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VSRC_SetVIOptions(VMF_VSRC_HANDLE_T* ptHandle, VMF_VI_OPTION_T* ptOptions, unsigned int dwOptionNum);

/**
 * @brief Function to get the current configuration of video capture device.
 *
 * @param[in] ptHandle The handle of VMF video source.
 * @param[out] ptOptions A pointer of VMF_VI_OPTION_T structure.
 * @param[in] dwOptionNum The size of 'ptOptions' array.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VSRC_GetVIOptions(VMF_VSRC_HANDLE_T* ptHandle, VMF_VI_OPTION_T* ptOptions, unsigned int dwOptionNum);

/**
 * @brief Function to configure video capture device asynchronously.
 *
 * @param[in] ptHandle The handle of VMF video source.
 * @param[in] aptOption An array of pointer of VMF_VI_OPTION_T structure.
 * @param[in] dwOptionNum The size of 'aptOption' array.
 * @param[in] asdwStatus An array of integer to store each option setting status, which could be NULL.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VSRC_SetVIOptions_Async(VMF_VSRC_HANDLE_T *ptHandle, VMF_VI_OPTION_T *aptOption[], unsigned int dwOptionNum, int asdwStatus[]);

/**
 * @brief Function to configure image frontend processing device.
 *
 * @param[in] ptHandle The handle of VMF video source.
 * @param[in] ptOptions A pointer of VMF_IFP_OPTION_T structure.
 * @param[in] dwOptionNum The size of 'ptOptions' array.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VSRC_SetIFPOptions(VMF_VSRC_HANDLE_T* ptHandle, VMF_IFP_OPTION_T* ptOptions, unsigned int dwOptionNum);

/**
 * @brief Function to get the current configuration of image frontend processing device.
 *
 * @param[in] ptHandle The handle of VMF video source.
 * @param[out] ptOptions A pointer of VMF_IFP_OPTION_T structure.
 * @param[in] dwOptionNum The size of 'ptOptions' array.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VSRC_GetIFPOptions(VMF_VSRC_HANDLE_T* ptHandle, VMF_IFP_OPTION_T* ptOptions, unsigned int dwOptionNum);

/**
 * @brief Function to configure image frontend processing device asynchronously.
 *
 * @param[in] ptHandle The handle of VMF video source.
 * @param[in] aptOption A array of pointer of VMF_IFP_OPTION_T structure.
 * @param[in] dwOptionNum The size of 'aptOptions' array.
 * @param[in] asdwStatus An array of integer to store each option setting status, which could be NULL.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VSRC_SetIFPOptions_Async(VMF_VSRC_HANDLE_T *ptHandle, VMF_IFP_OPTION_T *aptOption[], unsigned int dwOptionNum, int asdwStatus[]);

/**
 * @brief Function to get the VSRC information.
 *
 * @param[in] ptHandle The handle of VMF video source.
 * @param[in] ptInfo The pointer VMF_VSRC_QUERY_INFO_T.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VSRC_GetInfo(VMF_VSRC_HANDLE_T* ptHandle, VMF_VSRC_QUERY_INFO_T* ptInfo);

/**
 * @brief Function to set the FEC offset information.
 *
 * @param[in] ptHandle The handle of VMF video source.
 * @param[in] dwIndex  The index of VSRC front end stream.
 * @param[in] fOffsetX The value of fec center horizontal offset.
 * @param[in] fOffsetY The value of fec center vertical offset.
 * @param[in] fOffsetR The value of fec radius offset.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VSRC_SetFecOffset(VMF_VSRC_HANDLE_T* ptHandle, unsigned int dwIndex, float iOffsetX, float iOffsetY, float iOffsetR);

/**
 * @brief Function to config ISP engine in VSRC.
 *
 * @param[in] ptHandle The handle of VMF video source.
 * @param[in] dwIndex The index of VSRC stream.
 * @param[in] iIspIndex The index of ISP handle in stream, -1 for all ISP handle in stream.
 * @param[in] ptOption The pointer of VMF_ISP_OPTION_T.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VSRC_ConfigISP(VMF_VSRC_HANDLE_T *ptHandle, unsigned int dwIndex,
	int iIspIndex, const VMF_ISP_OPTION_T *ptOption);

/**
 * @brief Function to config FEC multi-dewarping effect in VSRC.
 *
 * @param[in] ptHandle The handle of VMF video source.
 * @param[in] dwIndex The index of VSRC stream.
 * @param[in] ptOutput The pointer of VMF_VSRC_OUTPUT_CONFIG_T.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VSRC_SetOutput(VMF_VSRC_HANDLE_T *ptHandle, unsigned int dwIndex, const VMF_VSRC_OUTPUT_CONFIG_T *ptOutput);

/**
 * @brief Function to update FEC config in VSRC.
 *
 * @param[in] ptHandle The handle of VMF video source.
 * @param[in] dwIndex The index of VSRC stream.
 * @param[in] dwCount The fec update area count.
 * @param[in] apdwIspIndex A pointer to the specific index of ISP engine array.
 * @param[in] aptFecInfo A pointer to the fec info array.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VSRC_UpdateFec(VMF_VSRC_HANDLE_T *ptHandle, unsigned int dwIndex, unsigned int dwCount,
	unsigned int* apdwIspIndex, VMF_FEC_INFO_T* aptFecInfo);

/**
 * @brief Function to configure font of text overlay in VSRC ISP.
 *
 * @param[in] ptHandle The handle of VMF video source.
 * @param[in] dwStreamIdx The index of VSRC stream.
 * @param[in] dwSubIdx 0: main stream, 1~4: resize stream index.
 * @param[in] ptFontInfo The pointer of FONT_INFO_T.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VSRC_SetFont(VMF_VSRC_HANDLE_T* ptHandle, unsigned int dwStreamIdx, unsigned int dwSubIdx, const FONT_INFO_T* ptFontInfo);

/**
 * @brief Function to configure font of text overlay in VSRC IFP.
 *
 * @param[in] ptHandle The handle of VMF video source.
 * @param[in] ptFontInfo The pointer of FONT_INFO_T.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VSRC_SetFont_IFP(VMF_VSRC_HANDLE_T* ptHandle, const FONT_INFO_T* ptFontInfo);

/**
 * @brief Function to configure text overlay of VSRC ISP.
 *
 * @param[in] ptHandle The handle of VMF video source.
 * @param[in] dwStreamIdx The index of VSRC stream.
 * @param[in] dwSubIdx 0: main stream, 1~4: resize stream index.
 * @param[in] ptConfig The pointer of VMF_OVERLAY_CONFIG_T.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VSRC_ConfigOverlay(VMF_VSRC_HANDLE_T* ptHandle, unsigned int dwStreamIdx, unsigned int dwSubIdx, const VMF_OVERLAY_CONFIG_T* ptConfig);

/**
 * @brief Function to configure text overlay of VSRC IFP.
 *
 * @param[in] ptHandle The handle of VMF video source.
 * @param[in] ptConfig The pointer of VMF_OVERLAY_CONFIG_T.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VSRC_ConfigOverlay_IFP(VMF_VSRC_HANDLE_T* ptHandle, const VMF_OVERLAY_CONFIG_T* ptConfig);

/**
 * @brief Function to configure autoscene task options, includes AE and AWB options.
 *
 * @param[in] ptHandle The handle of VMF video source.
 * @param[in] ptOptions The pointer of VMF_ASC_TSK_OPTION_T.
 * @param[in] dwOptionNum The number of options.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VSRC_ASC_SetOptions(VMF_VSRC_HANDLE_T* ptHandle, VMF_ASC_TSK_OPTION_T* ptOptions, unsigned int dwOptionNum);

/**
 * @brief Function to get autoscene task options, includes AE and AWB options.
 *
 * @param[in] ptHandle The handle of VMF video source.
 * @param[in] ptOptions The pointer of VMF_ASC_TSK_OPTION_T.
 * @param[in] dwOptionNum The number of options.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VSRC_ASC_GetOptions(VMF_VSRC_HANDLE_T* ptHandle, VMF_ASC_TSK_OPTION_T* ptOptions, unsigned int dwOptionNum);

/**
 * @brief Function to reinit video capture.
 *
 * @param[in] pptHandle The handle of VMF video source.
 * @param[in] ptInitOpt A pointer to the VMF_VSRC_INITOPT_T structure.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VSRC_ReInitVI(VMF_VSRC_HANDLE_T** pptHandle, const VMF_VSRC_INITOPT_T* ptInitOpt);

/**
 * @brief Function to calibrate the center of circle.
 *
 * @param[in] ptHandle The handle of VMF video source.
 * @param[in] ptInitOpt A pointer to the VMF_FEC_CALIBRATE_OUTPUT_T structure.
 * @param[in] bApply 0: Do not apply to video source, 1: Apply to video source.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VSRC_Calibrate(VMF_VSRC_HANDLE_T* ptHandle, VMF_FEC_CALIBRATE_OUTPUT_T* ptOutput, unsigned int bApply);

/**
 * @brief Function to configure video source setting.
 *
 * @param[in] ptHandle The handle of VMF video source.
 * @param[in] ptOptions A pointer of VMF_VSRC_OPTION_T structure.
 * @param[in] dwOptionNum The size of 'ptOptions' array.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VSRC_SetOptions(VMF_VSRC_HANDLE_T* ptHandle, VMF_VSRC_OPTION_T* ptOptions, unsigned int dwOptionNum);

/**
 * @brief Function to get the current configuration of video source setting.
 *
 * @param[in] ptHandle The handle of VMF video source.
 * @param[out] ptOptions A pointer of VMF_VSRC_OPTION_T structure.
 * @param[in] dwOptionNum The size of 'ptOptions' array.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VSRC_GetOptions(VMF_VSRC_HANDLE_T* ptHandle, VMF_VSRC_OPTION_T* ptOptions, unsigned int dwOptionNum);

#ifdef __cplusplus
}
#endif

#endif
