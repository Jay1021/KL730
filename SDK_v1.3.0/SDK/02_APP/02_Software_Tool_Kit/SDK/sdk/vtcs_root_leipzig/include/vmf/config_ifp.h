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
#ifndef CONFIG_IFP_H
#define CONFIG_IFP_H

#include <video_buf.h>

#define VMF_IFP_FUSION_MAX_CHANNEL (3)
#define MAX_IFP_SUBSAMPLE_CNT (2)
#define VMF_IFP_RD_DMA_NUMS (55)
#define VMF_IFP_WR_DMA_NUMS (41)

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Ifp option
 */
typedef enum
{
	//! Ifp option: min
	IFP_OPTION_RESERVED_MIN,
	//! Ifp option: top control
	IFP_OPTION_TOP_CONTROL,
	//! Ifp option: output control
	IFP_OPTION_OUTPUT_CONTROL,
	//! Ifp option: yuv2 bayer control
	IFP_OPTION_YUV2BAYER_CONTROL,			
	//! Ifp option: sub1 yuv2rgb control
	IFP_OPTION_SUB1_YUV2RGB_CONTROL,              
	//! Ifp option: decompanding control
	IFP_OPTION_DECOMPANDING_CONTROL,		 
	//! Ifp option: subir companding control
	IFP_OPTION_SUBIR_COMPANDING_CONTROL,             
	//! Ifp option: rgbir control
	IFP_OPTION_RGBIR_CONTROL,                         
	//! Ifp option: defect pixel correction 0 control
	IFP_OPTION_DEFECT_PIXEL_CORRECT_0_CONTROL,
	//! Ifp option: green balance 0 control
	IFP_OPTION_GREEN_BALANCE_0_CONTROL,		 
	//! Ifp option: defect pixel correction 1 control
	IFP_OPTION_DEFECT_PIXEL_CORRECT_1_CONTROL,        
	//! Ifp option: green balance 1 control
	IFP_OPTION_GREEN_BALANCE_1_CONTROL,               
	//! Ifp option: defect pixel correction 2 control
	IFP_OPTION_DEFECT_PIXEL_CORRECT_2_CONTROL,       
	//! Ifp option: green balance 2 control
	IFP_OPTION_GREEN_BALANCE_2_CONTROL,              
	//! Ifp option: bayer domain noise reduction2d 0 control
	IFP_OPTION_BAYER_NOISE_REDUCTION2D_0_CONTROL,       
	//! Ifp option: bayer domain noise reduction2d 1 control
	IFP_OPTION_BAYER_NOISE_REDUCTION2D_1_CONTROL,
	//! Ifp option: bayer domain noise reduction2d 2 control
	IFP_OPTION_BAYER_NOISE_REDUCTION2D_2_CONTROL,	 
	//! Ifp option: digital gain 0 control
	IFP_OPTION_DIGITAL_GAIN_0_CONTROL, 
	//! Ifp option: digital gain 1 control
	IFP_OPTION_DIGITAL_GAIN_1_CONTROL,		 
	//! Ifp option: digital gain 2 control
	IFP_OPTION_DIGITAL_GAIN_2_CONTROL,		 
	//! Ifp option: fusion control
	IFP_OPTION_FUSION_CONTROL, 			 
	//! Ifp option: bayer domain noise reduction 3d control
	IFP_OPTION_BAYER_NOISE_REDUCTION3D_CONTROL, 	 
	//! Ifp option: bayer domain noise reduction decompanding control
	IFP_OPTION_BAYER_NOISE_REDUCTION3D_DECOMPANDING_CONTROL, 
	//! Ifp option: bayer domain noise reduction companding control
	IFP_OPTION_BAYER_NOISE_REDUCTION3D_COMPANDING_CONTROL,
	//! Ifp option: optial black control
	IFP_OPTION_OPTICAL_BLACK_CONTROL,		
	//! Ifp option: digital gain control
	IFP_OPTION_DIGITAL_GAIN_CONTROL,			
	//! Ifp option: shading correct share control	
	IFP_OPTION_LENS_SHADING_CORRECT_SHARE_CONTROL,	
	//! Ifp option: lens shading correction 0 control
	IFP_OPTION_LENS_SHADING_CORRECT_0_CONTROL,
	//! Ifp option: lens shading correction 1 control
	IFP_OPTION_LENS_SHADING_CORRECT_1_CONTROL,
	//! Ifp option: lens shading correction 2 control
	IFP_OPTION_LENS_SHADING_CORRECT_2_CONTROL,
	//! Ifp option: white balance gain 0 control
	IFP_OPTION_WB_GAIN_0_CONTROL,		
	//! Ifp option: white balance gain 1 control
	IFP_OPTION_WB_GAIN_1_CONTROL,		
	//! Ifp option: white balance gain 2 control
	IFP_OPTION_WB_GAIN_2_CONTROL,		
	//! Ifp option: local tone mapping control
	IFP_OPTION_LOCAL_TONE_MAPPING_CONTROL,	
	//! Ifp option: color filer array control
	IFP_OPTION_COLOR_FILTER_ARRAY_CONTROL,	
	//! Ifp option: color correct 0 control
	IFP_OPTION_COLOR_CORRECTION_0_CONTROL,		
	//! Ifp option: local ton mapping gamma control
	IFP_OPTION_LTM_GAMMA_CONTROL,	
	//! Ifp option: ext gamma control
	IFP_OPTION_EXT_GAMMA_CONTROL,		
	//! Ifp option: color correct 1 control
	IFP_OPTION_COLOR_CORRECTION_1_CONTROL,		
	//! Ifp option: lut3d control
	IFP_OPTION_LUT3D_CONTROL,
	//! Ifp option: clear white control
	IFP_OPTION_CLEAR_WHITE_CONTROL,
	//! Ifp option: purple fringe correc control
	IFP_OPTION_PURPLE_FRINGE_CORRECTION_CONTROL,
	//! Ifp option: yuv domain noise reduction 2d control
	IFP_OPTION_YUV_NOISE_REDUCTION2D_CONTROL,	
	//! Ifp option: yuv domain noise reduction 3d control
	IFP_OPTION_YUV_NOISE_REDUCTION3D_CONTROL,		
	//! Ifp option: motion detection control
	IFP_OPTION_MOTION_DETECTION_CONTROL,	
	//! Ifp option: false: color surpress control
	IFP_OPTION_FALSE_COLOR_SUPRESS_CONTROL,		
	//! Ifp option: edge enhancement control
	IFP_OPTION_EDGE_ENHANCEMENT_CONTROL,
	//! Ifp option: bright contrast control
	IFP_OPTION_BRIGHT_CONTRAST_CONTROL,	
	//! Ifp option: saturation control
	IFP_OPTION_SATURATION_CONTROL,	
	//! Ifp option: privacy mask control
	IFP_OPTION_PRIVACY_MASK_CONTROL,
	//! Ifp option: statistic share control
	IFP_OPTION_STATISTIC_SHARE_CONTROL,     		
	//! Ifp option: focus value control
	IFP_OPTION_FOCUS_VALUE_CONTROL,		
	//! Ifp option: statistics 0 control
	IFP_OPTION_STATISTICS_0_CONTROL,		
	//! Ifp option: statistics 1 control
	IFP_OPTION_STATISTICS_1_CONTROL,		
	//! Ifp option: luma map fusion control
	IFP_OPTION_LMAPFS_CONTROL,	
	//! Ifp option: mrf control
	IFP_OPTION_IMAP_CONTROL,		
	//! Ifp option: gain map control 
	IFP_OPTION_GMAP_CONTROL,
	//! Ifp option: reserved
	IFP_OPTION_RESERVED_VMTK,
	//! Ifp option: out buffer info
	IFP_OPTION_OUT_BUFF_INFO,
	//! Ifp option: subsmaple control
	IFP_OPTION_SUBSAMPLE_CONTROL,
	//! Ifp option: sub ir control
	IFP_OPTION_SUB_IR_CONTROL,
	//! Ifp option: motion deteciton setting
	IFP_OPTION_MOTION_DETECTION_SETTING,
	//! Ifp option: pq set control
	IFP_OPTION_PQ_SET_CONTROL,
	//! Ifp option: pq get control
	IFP_OPTION_PQ_GET_CONTROL,
	//! Ifp option: format control
	IFP_OPTION_FORMAT_CONTROL,
	//! Ifp option: lsc control 
	IFP_OPTION_LSC_CONTROL,
	//! Ifp option: dma control
	IFP_OPTION_DMA_CONTROL, 
	//! Ifp option: Imap External buffer control
	IFP_OPTION_IMAP_EXT_BUF_CONTROL,
	//! Ifp option: Imap External Reference buffer control
	IFP_OPTION_IMAP_EXT_REF_BUF_CONTROL,
	//! Ifp option: Ifp crop output image control
	IFP_OPTION_CROP_IMAGE_CONTROL
} VMF_IFP_OPTION_FLAG_T;

/*
 * A data structure for ifp option
 */
typedef struct
{
	//! A data for ifp option index
	unsigned int dwIndex;

	//! A data for ifp option flag
	VMF_IFP_OPTION_FLAG_T eOptionFlag;

	//! A pointer data for ifp option config
	unsigned int* pdwData;
} VMF_IFP_OPTION_T;

/*
 * GRID block size
 */
typedef enum
{
	//! GRID block size: 16X16
	IFP_GRID_BLOCK_SIZE_16X16 = 0,

	//! GRID block size: 32X32
	IFP_GRID_BLOCK_SIZE_32X32 = 1,

	//! GRID block size: num
	IFP_GRID_BLOCK_SIZE_NUM = 2
} VMF_IFP_GRID_BLOCK_SIZE;

/*
 * A data structure for IFP_OPTION_TOP_CONTROL option
 */
typedef struct {
	unsigned int bByr16bEn;
	unsigned int bLmap16bEn;
	unsigned int bYnr3dRefCmprEn;
	unsigned int bIdcEn;
	unsigned int bSubIrEn;
	unsigned int bSubIrCdEn;
	unsigned int bDpc0En;
	unsigned int bGb0En;
	unsigned int bNr2d0En;
	unsigned int bDpc1En;
	unsigned int bGb1En;
	unsigned int bNr2d1En;
	unsigned int bDpc2En;
	unsigned int bGb2En;
	unsigned int bNr2d2En;
	unsigned int bDg0En;
	unsigned int bDg1En;
	unsigned int bDg2En;
	unsigned int bFsEn;
	unsigned int bNr3dEn;
	unsigned int bNr3dCdEn;
	unsigned int bBobEn;
	unsigned int bBdgEn;
	unsigned int bLsc0En;
	unsigned int bRlsc0En;
	unsigned int bLsc1En;
	unsigned int bRlsc1En;
	unsigned int bLsc2En;
	unsigned int bRlsc2En;
	unsigned int bWb0En;
	unsigned int bWb1En;
	unsigned int bWb2En;
	unsigned int bLtmToneEn;
	unsigned int bLtmGmaEn;
	unsigned int bLtmDfgEn;
	unsigned int bCfaEn;
	unsigned int bGmaEn;
	unsigned int bLut3dEn;
	unsigned int bCwEn;
	unsigned int bPfcEn;
	unsigned int bYnr2dEn;
	unsigned int bYnr3dEn;
	unsigned int bFcsEn;
	unsigned int bEeEn;
	unsigned int bCeEn;
	unsigned int bPmEn;
	unsigned int bSubImg0En;
	unsigned int bHist0En;
	unsigned int bHist1En;
	unsigned int bHistYinEn;
	unsigned int bHistSatEn;
	unsigned int bFvEn;
	unsigned int bStat0En;
	unsigned int bStat1En;
	unsigned int bYuv422Bpss;
	unsigned int bSubImg1En;
	unsigned int bMrfEn;
	unsigned int bMdEn;
} VMF_IFP_TOP_OPTION_T;

/*
 * A data structure for IFP_OPTION_OUTPUT_CONTROL option
 */
typedef struct {
	unsigned int dwCbcrFmt;
	unsigned int dwSubImg1Src;
	unsigned int  bSubImg1MirrorEn;
	unsigned int  bSubIrMirrorEn;
	unsigned int  bMdMirrorEn;
	unsigned int  bMrfMirrorEn;
	unsigned int  bSubImg0MirrorEn;
	unsigned int  bPriImgMirrorEn;
	unsigned int  bSubImg1FlipEn;
	unsigned int  bSubIrFlipEn;
	unsigned int  bMdFlipEn;
	unsigned int  bMrfFlipEn;
	unsigned int  bSubImg0FlipEn;
	unsigned int  bPriImgFlipEn;
} VMF_IFP_OUT_OPTION_T;

/*
 * A data structure for IFP_OPTION_YUV2BAYER_CONTROL option
 */
typedef struct {
	unsigned int dwCbCrFmt;
} VMF_IFP_YUV2BAYER_OPTION_T;

/*
 * A data structure for IFP_OPTION_SUB1_YUV2RGB_CONTROL option
 */
typedef struct {
	unsigned int dwCbCrFmt;
} VMF_IFP_YUV2RGB_OPTION_T;

/*
 * A data structure for 
 * IFP_OPTION_DECOMPANDING_CONTROL/IFP_OPTION_NOISE_REDUCTION_DECOMPANDING_CONTROL 
 * option
 */
typedef struct {
	unsigned int adwOutLut[15];
	unsigned int adwInLut[15];
} VMF_IFP_DECOMPANDING_OPTION_T;

/*
 * A data structure for 
 * IFP_OPTION_SUBIR_COMPANDING_CONTROL/IFP_OPTION_NOISE_REDUCTION_COMPANDING_CONTROL 
 * option
 */
typedef struct {
	unsigned int adwOutLut[15];
	unsigned int adwInLut[15];
} VMF_IFP_COMPANDING_OPTION_T;

/*
 * A data structure for IFP_OPTION_RGBIR_CONTROL option
 */
typedef struct {
	unsigned int dwNearSatThrd;
	unsigned int dwSatThrd;
	unsigned int dwIrGain;
	int asdwRgbi2RgbMtx[12];
} VMF_IFP_RGBIR_OPTION_T;

/*
 * A data structure for 
 * IFP_OPTION_DEFECT_PIXEL_CORRECT_0_CONTROL
 * ption
 */
typedef struct {
	unsigned int bMapEn;
	unsigned int dwThrdH;
	unsigned int dwThrdL;
} VMF_IFP_DPC_OPTION_T;

/*
 * A data structure for 
 * IFP_OPTION_GREEN_BALANCE_0_CONTROL/
 * IFP_OPTION_GREEN_BALANCE_1_CONTROL/
 * IFP_OPTION_GREEN_BALANCE_2_CONTROL 
 * option
 */
typedef struct {
	unsigned int dwMode;
	unsigned int adwLumaNdLut[6];
	unsigned int adwLumaGainLut[6];
	unsigned int adwFlatNdLut[4];
	unsigned int adwFlatGainLut[4];
} VMF_IFP_GB_OPTION_T;

/*
 * A data structure for 
 * IFP_OPTION_DEFECT_PIXEL_CORRECT_1_CONTROL/IFP_OPTION_DEFECT_PIXEL_CORRECT_2_CONTROL 
 * option
 */
typedef struct  {
	unsigned int bMapEn;
	unsigned int dwThrdH;
	unsigned int dwThrdL;
} VMF_IFP_DPCNR_OPTION_T;

/*
 * A data structure for 
 * IFP_OPTION_BAYER_NOISE_REDUCTION2D_0_CONTROL/
 * IFP_OPTION_BAYER_NOISE_REDUCTION2D_1_CONTROL/
 * IFP_OPTION_BAYER_NOISE_REDUCTION2D_2_CONTROL
 * option
 */
typedef struct {
	unsigned int bMaEn;
	unsigned int bLaEn;
	unsigned int bSaEn;
	unsigned int bTaEn;
	unsigned int bLaBlendEn;
	unsigned int dwWinSzMode;
	unsigned int dwPatchSzMode;
	unsigned int dwStrength;
	unsigned int dwMaCor;
	unsigned int dwMaGain;
	unsigned int dwMaThrdH;
	unsigned int dwMaThrdL;
	unsigned int adwMaInLut[5];
	unsigned int adwMaOutLut[5];
	unsigned int dwLaCor;
	unsigned int dwLaGain;
	unsigned int dwLaThrdH;
	unsigned int dwLaThrdL;
	unsigned int adwLaInLut[9];
	unsigned int adwLaOutLut[9];
	unsigned int dwSaCor;
	unsigned int dwSaGain;
	unsigned int dwSaThrdH;
	unsigned int dwSaThrdL;
	unsigned int adwSaInLut[5];
	unsigned int adwSaOutLut[5];
	unsigned int dwTaCor;
	unsigned int dwTaGain;
	unsigned int dwTaThrdH;
	unsigned int dwTaThrdL;
	unsigned int adwTaInLut[5];
	unsigned int adwTaOutLut[5];
	unsigned int adwLaBlendInLut[9];
	unsigned int adwLaBlendOutLut[9];
} VMF_IFP_BNR2D_OPTION_T;

/*
 * A data structure for 
 * IFP_OPTION_DIGITAL_GAIN_0_CONTROL/
 * IFP_OPTION_DIGITAL_GAIN_1_CONTROL/
 * IFP_OPTION_DIGITAL_GAIN_2_CONTROL/
 * IFP_OPTION_DIGITAL_GAIN_CONTROL
 * option
 */
typedef struct {
	unsigned int dwGrGain;
	unsigned int dwRGain;
	unsigned int dwBGain;
	unsigned int dwGbGain;
} VMF_IFP_DG_OPTION_T;

/*
 * A data structure for IFP_OPTION_FUSION_CONTROL option 
 */
typedef struct {
	unsigned int bLaEn;
	unsigned int bMcEn;
	unsigned int dwMcCor;
	unsigned int dwMcGain;
	unsigned int dwMcThrdH;
	unsigned int dwMcThrdL;
	unsigned int dwInfoValidFrame;
	unsigned int adwWgt0InLut[17];
	unsigned int adwWgt0OutLut[17];
	unsigned int adwWgt1InLut[17];
	unsigned int adwWgt1OutLut[17];
	unsigned int adwLaMrInLut[9];
	unsigned int adwLaMrOutLut[9];
	unsigned int dwDreMode;
	unsigned int bExpRatioManual;
	unsigned int dwRatioEp0;
	unsigned int dwRatioEp1;
	unsigned int dwRatioEp2;
	unsigned int dwRatioEquMagnification;
	unsigned int dwWgtOfs;
} VMF_IFP_FUSION_OPTION_T;

/*
 * A data structure for 
 * IFP_OPTION_BAYER_NOISE_REDUCTION3D_CONTROL option 
 */
typedef struct {
	unsigned int dwMrCor;
	unsigned int dwMrGain;
	unsigned int dwMrThrdH;
	unsigned int dwMrThrdL;
	unsigned int dwMrRefCor;
	unsigned int dwMrRefGain;
	unsigned int dwMrRefThrdH;
	unsigned int dwMrRefThrdL;
} VMF_IFP_BNR3D_OPTION_T;

/*
 * A data structure for 
 * IFP_OPTION_BAYER_NOISE_REDUCTION3D_DECOMPANDING_CONTROL option 
 */
typedef struct {
	unsigned int adwOutLut[15];
	unsigned int adwInLut[15];
} VMF_IFP_BNRDC_OPTION_T;

/*
 * A data structure for 
 * IFP_OPTION_BAYER_NOISE_REDUCTION3D_COMPANDING_CONTROL option 
 */
typedef struct {
	unsigned int adwOutLut[15];
	unsigned int adwInLut[15];
} VMF_IFP_BNRCD_OPTION_T;

/*
 * A data structure for IFP_OPTION_OPTICAL_BLACK_CONTROL option
 */
typedef struct {
	unsigned int dwGr;
	unsigned int dwR;
	unsigned int dwB;
	unsigned int dwGb;
} VMF_IFP_OB_OPTION_T;

/*
 * A data structure for IFP_OPTION_LENS_SHADING_CORRECT_SHARE_CONTROL option
 */
typedef struct {
	unsigned int dwRadius;
	unsigned int dwCenterY;
	unsigned int dwCenterX;
	unsigned int dwMapHeight;
	unsigned int dwMapWidth;
	unsigned int dwOutRadiusGain;
} VMF_IFP_LSCSHARE_OPTION_T;

/*
 * A data structure for 
 * IFP_OPTION_LENS_SHADING_CORRECT_0_CONTROL/
 * IFP_OPTION_LENS_SHADING_CORRECT_1_CONTROL/
 * IFP_OPTION_LENS_SHADING_CORRECT_2_CONTROL 
 * option
 */
typedef struct {
	unsigned int dwStrength;
	unsigned int dwBlendWgt;
} VMF_IFP_LSC_OPTION_T;

/*
 * A data structure for 
 * IFP_OPTION_WB_GAIN_0_CONTROL/
 * IFP_OPTION_WB_GAIN_1_CONTROL/
 * IFP_OPTION_WB_GAIN_2_CONTROL 
 * option
 */
typedef struct {
	unsigned int dwGrGain;
	unsigned int dwRGain;
	unsigned int dwBGain;
	unsigned int dwGbGain;
	unsigned int dwMux;
} VMF_IFP_WB_OPTION_T;

/*
 * A data structure for 
 * IFP_OPTION_LOCAL_TONE_MAPPING_CONTROL option
 */
typedef struct {
	unsigned int dwColorSpace;
	unsigned int dwToneRatioBitSft;
	unsigned int dwDfgSwgt;
	int asdwCcCoef[9];
	unsigned int dwHGainLutLen;
	unsigned int dwLGainLutLen;
	unsigned int adwHGainInLut[9];
	unsigned int adwHGainOutLut[9];
	unsigned int adwLGainInLut[9];
	unsigned int adwLGainOutLut[9];
	unsigned int adwDfgHGainInLut[17];
	unsigned int adwDfgHGainOutLut[17];
	unsigned int adwDfgLGainInLut[17];
	unsigned int adwDfgLGainOutLut[17];
	int sdwContrast;
	unsigned int bEnhanceEn;
	unsigned int adwEnhanceInLut[5];
	unsigned int adwEnhanceOutLut[5];
	unsigned int dwSbtDarkLimit;
	unsigned int dwJbfSigmaR;
	unsigned int dwJbfSigmaD;
	unsigned int dwJbfSigmaV;
	unsigned int dwToneCurveBlendwgt;
	unsigned int dwDfgCurveBlendwgt;
	unsigned int dwSbtLogGma;
} VMF_IFP_LTM_OPTION_T;

/*
 * A data structure for 
 * IFP_OPTION_COLOR_FILTER_ARRAY_CONTROL option
 */
typedef struct {
	unsigned int dwInterpThrdQBit;
} VMF_IFP_CFA_OPTION_T;

/*
 * A data structure for 
 * IFP_OPTION_COLOR_CORRECTION_0_CONTROL/
 * IFP_OPTION_COLOR_CORRECTION_1_CONTROL 
 * option
 */
typedef struct {
	 int sdwMtx00;
	 int sdwMtx01;
	 int sdwMtx02;
	 int sdwMtx10;
	 int sdwMtx11;
	 int sdwMtx12;
	 int sdwMtx20;
	 int sdwMtx21;
	 int sdwMtx22;
	 int sdwOutOfsR;
	 int sdwOutOfsG;
	 int sdwOutOfsB;
} VMF_IFP_CC_OPTION_T;

/*
 * A data structure for 
 * IFP_OPTION_LTM_GAMMA_CONTROL/
 * IFP_OPTION_EXT_GAMMA_CONTROL option
 */
typedef struct {
	unsigned int dwRLutLen;
	unsigned int adwRInLut[32];
	unsigned int adwROutLut[32];
	unsigned int dwGLutLen;
	unsigned int adwGInLut[32];
	unsigned int adwGOutLut[32];
	unsigned int dwBLutLen;
	unsigned int adwBInLut[32];
	unsigned int adwBOutLut[32];
} VMF_IFP_GMA_OPTION_T;

/*
 * A data structure for 
 * IFP_OPTION_LUT3D_CONTROL option
 */
typedef struct {
	unsigned int dwTblIdx;
} VMF_IFP_LUT3D_OPTION_T;

/*
 * A data structure for 
 * IFP_OPTION_CLEAR_WHITE_CONTROL option
 */ 
typedef struct {
	unsigned int dwCenterU;
	unsigned int dwCenterV;
	unsigned int dwIntervalU;
	unsigned int dwIntervalV;
	unsigned int dwDistWgtCor;
	unsigned int dwDistWgtGain;
	unsigned int dwDistWgtMaxThrd;
} VMF_IFP_CW_OPTION_T;

/*
 * A data structure for 
 * IFP_OPTION_PURPLE_FRINGE_CORRECTION_CONTROL option
 */ 
typedef struct {
	unsigned int dwHueWgtAngle;
	unsigned int dwHueWgtRange;
	unsigned int dwSatWgtCor;
	unsigned int dwSatWgtGain;
	unsigned int dwValWgtCor;
	unsigned int dwValWgtGain;
	unsigned int dwWgtCor;
	unsigned int dwWgtGain;
	unsigned int bDesatEn;
	unsigned int dwDesatThrdH;
	unsigned int dwDesatThrdL;
} VMF_IFP_PFC_OPTION_T;

/*
 * A data structure for 
 * IFP_OPTION_YUV_NOISE_REDUCTION2D_CONTROL option
 */ 
typedef struct {
	unsigned int adwYWeak[4];
	unsigned int adwYStrong[4];
	unsigned int adwUvWeak[4];
	unsigned int adwUvStrong[4];
	unsigned int dwMtNr;
	unsigned int adwUvPfc[4];
} VMF_IFP_YNR2D_OPTION_T;

/*
 * A data structure for 
 * IFP_OPTION_YUV_NOISE_REDUCTION3D_CONTROL option
 */ 
typedef struct {
	unsigned int dwMrThrdH;
	unsigned int dwMrThrdL;
	unsigned int dwMrUvStrength;
	unsigned int dwMrRefThrdH;
	unsigned int dwMrRefThrdL;
	unsigned int bPixBlkDiffEn;
	unsigned int dwPix3dStrength;
	unsigned int dwBlk3dStrength;
	unsigned int dwBlkPixBlendLv;
	unsigned int dwBlkPixBlendGap;
	unsigned int dwMdMode;
	unsigned int adwMrInLut[5];
	unsigned int adwMrOutLut[5];
} VMF_IFP_YNR3D_OPTION_T;

/*
 * A data structure for 
 * IFP_OPTION_MOTION_DETECTION_CONTROL option
 */ 
typedef struct {
	unsigned int bPixBlkDiffEn;
	unsigned int dwPix3dStrength;
	unsigned int dwBlk3dStrength;
	unsigned int dwBlkPixBlendLv;
	unsigned int dwBlkPixBlendGap;
	unsigned int dwMode;
	unsigned int dwCor;
	unsigned int dwGain;
	unsigned int dwThrdH;
	unsigned int dwThrdL;
} VMF_IFP_MD_OPTION_T;

/*
 * A data structure for 
 * IFP_OPTION_FALSE_COLOR_SUPRESS_CONTROL option
 */ 
typedef struct {
	unsigned int bDynEn;
	unsigned int bColorBleedDetectEn;
	unsigned int dwWinSel;
	unsigned int dwDynWinSel;
	unsigned int dwCfCutoff;
	unsigned int dwAlphaSlope;
} VMF_IFP_FCS_OPTION_T;

/*
 * A data structure for 
 * IFP_OPTION_EDGE_ENHANCEMENT_CONTROL option
 */
typedef struct {
	unsigned int bDehaloMaxEn;
	unsigned int bDehaloMinEn;
	unsigned int dwOvershootRange;
	unsigned int bLaEn;
	unsigned int dwOvershootMin;
	unsigned int dwOvershootMax;
	unsigned int bOvershootEn;
	unsigned int dwDistMaxSelCplxWgt;
	unsigned int bDistWgtEn;
	unsigned int bCplxWgtEn;
	unsigned int dwPostGain;
	unsigned int dwHpfWgtGain;
	unsigned int dwHpfWgtCor;
	unsigned int dwHpfWgtSftBit;
	unsigned int dwCplxWgtCor;
	unsigned int dwCplxWgtSftBit;
	unsigned int dwCplxWgtThrdH;
	unsigned int dwCplxWgtThrdL;
	unsigned int dwCplxWgtGain;
	unsigned int dwDistWgtCenterY;
	unsigned int dwDistWgtCenterX;
	unsigned int dwDehaloMaxGainH;
	unsigned int dwDehaloMaxGainL;
	unsigned int dwDehaloMinGainH;
	unsigned int dwDehaloMinGainL;
	int asdwCplxMtx[15];
	int asdwHpfMtx[15];
	unsigned int adwLaInLut[9];
	unsigned int adwLaOutLut[9];
	unsigned int adwDistInLut[6];
	unsigned int adwDistOutLut[6];
	unsigned int adwPOutLut[16];
	unsigned int adwPInLut[16];
	unsigned int adwNOutLut[16];
	unsigned int adwNInLut[16];
} VMF_IFP_EE_OPTION_T;

/*
 * A data structure for 
 * IFP_OPTION_BRIGHT_CONTRAST_CONTROL option
 */
typedef struct {
	unsigned int dwClipUpper;
	unsigned int dwClipLower;
	 int sdwBrightness;
	 int sdwContrast;
	unsigned int adwCeLut[128];
} VMF_IFP_BC_OPTION_T;

/*
 * A data structure for IFP_OPTION_SATURATION_CONTROL option
 */
typedef struct {
	unsigned int bLaSatEn;
	unsigned int dwClipUpper;
	unsigned int dwClipLower;
	unsigned int dwSaturation;
	unsigned int adwLaSatInLut[5];
	unsigned int adwLaSatOutLut[5];
} VMF_IFP_SAT_OPTION_T;

/*
 * A data structure for 
 * IFP_OPTION_PRIVACY_MASK_CONTROL option
 */
typedef struct
{
	//! A data for enable
	unsigned int bEnable;

	//! A data array for color
	unsigned int adwColor[3];

	//! A pointer data for Pm map buffer
	unsigned char* pbyPmMapBuff;
} VMF_IFP_PM_OPTION_T;

/*
 * A data structure for 
 * IFP_OPTION_STATISTIC_SHARE_CONTROL option
 */
typedef struct {
	unsigned int dwCtcNodeNum;
	unsigned int bCalibEn;
	unsigned int bGridsNum32x32;
	unsigned int adwCtcRGainLut[16];
	unsigned int adwCtcBGainLut[16];
	unsigned int adwHistGridWgtLut[256];
	unsigned int dwStartHRatio;
	unsigned int dwStartVRatio;
	unsigned int dwLenHRatio;
	unsigned int dwLenVRatio;
} VMF_IFP_STATSHARE_OPTION_T;

/*
 * A data structure for 
 * IFP_OPTION_FOCUS_VALUE_CONTROL option
 */
typedef struct {
	unsigned int bGridWgtEn;
	unsigned int dwGridInfo0Sel;
	unsigned int dwGridInfo1Sel;
	unsigned int dwGridBitSft;
	unsigned int dwGlobalBitSft;
	int asdwFilter3Mtx[25];
	int asdwFilter2Mtx[25];
	int asdwFilter1Mtx[25];
	int asdwFilter0Mtx[25];
	unsigned int dwFilter3BitSft;
	unsigned int dwFilter2BitSft;
	unsigned int dwFilter1BitSft;
	unsigned int dwFilter0BitSft;
	unsigned int adwGridWgtLut[256];
} VMF_IFP_FV_OPTION_T;

/*
 * A data structure for 
 * IFP_OPTION_STATISTICS_0_CONTROL/
 * IFP_OPTION_STATISTICS_1_CONTROL option
 */
typedef struct {
	unsigned int bGridWgtEn;
	unsigned int dwHistMode;
	unsigned int dwCtcDistThrd;
	unsigned int dwCtcLumaThrdH;
	unsigned int dwCtcLumaThrdL;
} VMF_IFP_STAT_OPTION_T;

/*
 * A data structure for 
 * IFP_OPTION_LMAPFS_CONTROL option
 */
typedef struct {
	unsigned int dwLongexpSel;
	unsigned int dwLmapSel;
	unsigned int bGmaEn;
	unsigned int adwGmaIn12bLut[16];
	unsigned int adwGmaOut12bLut[16];
	unsigned int adwImapGmaInLut[16];
	unsigned int adwImapGmaOutLut[16];
} VMF_IFP_LMAPFS_OPTION_T;

/*
 * A data structure for 
 * IFP_OPTION_IMAP_CONTROL option
 */
typedef struct {
	unsigned int dwBlkLpfSr;
	unsigned int dwLpfBitSft;
	unsigned int dwRefMrCor;
	unsigned int dwRefMrGain;
	unsigned int dwRefMrThrdH;
	unsigned int dwRefMrThrdL;
	unsigned int dwRefLongMrCor;
	unsigned int dwRefLongMrGain;
	unsigned int dwRefLongMrThrdH;
	unsigned int dwRefLongMrThrdL;
	unsigned int bMrAdjEn;
	unsigned int dwMrMode;
	unsigned int bExtEn;
	unsigned int bExtRefBypass;
} VMF_IFP_IMAP_OPTION_T;

/*
 * A data structure for IFP_OPTION_MOTION_DETECTION_SETTING option 
 */
typedef struct {
	//! A data of Md enable
	unsigned int bMdEn;
	//! A data of MDmap width
	unsigned int dwMdMapWidth;
	//! A data of MDmap height
	unsigned int dwMdMapHeight;
} VMF_IFP_MDMAP_OPTION_T;

/*
 * A data structure for 
 * IFP_OPTION_GMAP_CONTROL option
 */
typedef struct {
	unsigned int bMrEn;
	unsigned int dwMrCor;
	unsigned int dwMrGain;
	unsigned int dwMrGainH;
	unsigned int dwMrGainL;
	unsigned int dwMrGainWgt;
	unsigned int bTrEn;
	unsigned int dwTrCor;
	unsigned int dwTrGain;
	unsigned int dwTrGainH;
	unsigned int dwTrGainL;
	unsigned int dwTrGainWgt;
	unsigned int bFrEn;
	unsigned int dwFrCor;
	unsigned int dwFrGain;
	unsigned int dwFrGainH;
	unsigned int dwFrGainL;
	unsigned int dwFrGainWgt;
	unsigned int bLrEn;
	unsigned int dwLrCor;
	unsigned int dwLrGain;
	unsigned int dwLrGainH;
	unsigned int dwLrGainL;
	unsigned int dwLrGainWgt;
	unsigned int bPrEn;
	unsigned int bLaEn;
	unsigned int adwLaInLut[5];
	unsigned int adwLaOutLut[5];
	unsigned int dwLaGainWgt;
	unsigned int dwMode;
	unsigned int dwMinValue;
} VMF_IFP_GMAP_OPTION_T;


/*
 * A data structure for sub sample mode
 */
typedef struct
{
	//! A data of subsample index (idx: 0, 1)
	unsigned int dwSubIdx;
	//! A data of subsmple enable
	unsigned int bSubEn;
	//! A data of subsample width
	unsigned int dwSubWidth;
	//! A data of subsample height
	unsigned int dwSubHeight;
	//! A data of subsample fourCC format 
	unsigned int dwFourCCSubImgPixFmt;
} VMF_IFP_SUBSAMPLE_OPTION_T;

/*
 * A data structure for ir sub control
 */
typedef struct {
	//! A data for ir sub option enable
	unsigned int bEnable;
	//! A data for ir sub width
	unsigned int dwIrSubWidth;
	//! A data for ir sub height
	unsigned int dwIrSubHeight;
} VMF_IFP_SUBIR_OPTION_T;

/*
 * A data structure for ifp pq entry
 */
typedef struct {
	unsigned int dwKey;
	unsigned int dwVal;
} VMF_IFP_PQ_ENTRY_T;

/*
 * A data structure for 
 * IFP_OPTION_PQ_SET_CONTROL option
 */
typedef struct {
	VMF_IFP_PQ_ENTRY_T *ptPQEntry;
	unsigned int dwPQCnt;
} VMF_IFP_PQ_OPTION_T;

/*
 * A data structure for ifp map flag enumeration
 */
typedef enum {
	IFP_MAP_FLAG_LSC = 1,
	IFP_MAP_FLAG_MAX,
} VMF_IFP_MAP_FLAG_T;

/*
 * A data structure for ifp map option
 */
typedef struct {
	VMF_IFP_MAP_FLAG_T eIfpMapFlag;
	unsigned int dwStride;
	void *pvVirAddr;
	unsigned long ulPhyAddr;
} VMF_IFP_MAP_OPTION_T;

/*
 * A data structure for ifp dma option
 */
typedef struct {
	unsigned short awRdFifoDepth[VMF_IFP_RD_DMA_NUMS];
	unsigned short awWrFifoDepth[VMF_IFP_WR_DMA_NUMS];
	unsigned char abyRdBurstLength[VMF_IFP_RD_DMA_NUMS];
	unsigned char abyWrBurstLength[VMF_IFP_WR_DMA_NUMS];
} VMF_IFP_DMA_OPTION_T;

/*
 * A data structure for 
 * IFP_OPTION_IMAP_EXT_BUF_CONTROL/IFP_OPTION_IMAP_EXT_REF_BUF_CONTROL 
 * option
 */
typedef struct {
	//! A data of imap external buffer width (output_width/8)
	unsigned int dwWidth;
	//! A data of imap external buffer height (output_height/8)
	unsigned int dwHeight;
	//! A data of imap external buffer stride 
	unsigned int dwStride;
	//! A data pointer for imap buffer 
	unsigned char *pbyImapBuf;
} VMF_IFP_IMAP_EXT_BUF_T;

/*
 * A data structure for 
 * IFP_OPTION_CROP_IMAGE_CONTROL 
 * option
 */
typedef struct {
	//! A data of ifp start x position
	unsigned int dwStartX;
	//! A data of ifp start y position
	unsigned int dwStartY;
	//! A data of ifp output width
	unsigned int dwCropWidth;
	//! A data of ifp output height
	unsigned int dwCropHeight;
	//! A flag to stop ifp engine(1: stop ifp engine, 0: enable ifp engine)
	unsigned int bIfpEngStop;
} VMF_IFP_CROP_OPTION_T;

#ifdef __cplusplus
}
#endif

#endif

