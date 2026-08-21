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

#ifndef SSM_INFO_H
#define SSM_INFO_H
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * A structure for VSRC SSM output information.
 */
typedef struct
{
	//! Y stride of video frame
	unsigned int dwYStride;

	//! Y size of video frame
	unsigned int dwYSize;

	//! UV size of video frame
	unsigned int dwUVSize;

	//! raw data offsets for Y / U / V
	unsigned int dwOffset[3];

	//! YUV width
	unsigned int dwWidth;

	//! YUV height
	unsigned int dwHeight;

	//! YUV type
	unsigned int dwType;

} VMF_VSRC_SSM_OUTPUT_INFO_T;


typedef struct {
	//! stat 0
	int sdwStat0Offset;
	unsigned int dwStat0BytePerLine;
	unsigned int dwStat0Lines;
	unsigned int dwStat0Stride;
	//! stat1	
	int sdwStat1Offset;
	unsigned int dwStat1BytePerLine;
	unsigned int dwStat1Lines;
	unsigned int dwStat1Stride;
	//! hist 0
	int sdwHistMap0Offset;
	unsigned int dwHistMap0BytePerLine;
	unsigned int dwHistMap0Lines;
	unsigned int dwHistMap0Stride;
	//! hist 1
	int sdwHistMap1Offset;
	unsigned int dwHistMap1BytePerLine;
	unsigned int dwHistMap1Lines;
	unsigned int dwHistMap1Stride;
	//! sat hist
	int sdwSatHistMapOffset;
	unsigned int dwSatHistMapBytePerLine;
	unsigned int dwSatHistMapLines;
	unsigned int dwSatHistMapStride;
	//! sum sat hist
	int sdwSumSatHistMapOffset;
	unsigned int dwSumSatHistMapBytePerLine;
	unsigned int dwSumSatHistMapLines;
	unsigned int dwSumSatHistMapStride;
	//! yin hist
	int sdwYHistMapOffset;
	unsigned int dwYHistMapBytePerLine;
	unsigned int dwYHistMapLines;
	unsigned int dwYHistStride;
	//! sum yin hist
	int sdwSumYHistMapOffset;
	unsigned int dwSumYHistMapBytePerLine;
	unsigned int dwSumYHistMapLines;
	unsigned int dwSumYHistStride;
	//! Focus value map
	int sdwFocusMapOffset;
	unsigned int dwFocusBytePerLine;
	unsigned int dwFocusLines;
	unsigned int dwFocusStride;
} VMF_STATS_MAP_INFO_T;

/*
 * Get MRF output info
 */
typedef struct
{
    unsigned int dwMrfBytePerLine;
    unsigned int dwMrfLines;
	unsigned int dwMrfSize;
	unsigned int dwMrfStride;
	unsigned int dwMrfOffset; 
	unsigned long dwMrfVirAddr;
} VMF_MRF_INFO_T;

/*
 * Get IFP MD output info
 */
typedef struct {
	//! A data for seconds
	unsigned int dwSec;
	//! A data for microseconds
	unsigned int dwUsec;
	//! A data of Md width
	unsigned int dwMdWidth;
	//! A data of Md height
	unsigned int dwMdHeight;
	//! A data of Md byte perline
	unsigned int dwMdBytePerLine;
	//! A data of Md lines
	unsigned int dwMdLines;
	//! A data of Md stride
	unsigned int dwMdStride; 
	//! A data of Md size
	unsigned int dwMdSize;
} VMF_IFP_MD_INFO_T;

/*
 * Get IFP IRsub output info
 */
typedef struct {
	//! A data for seconds
	unsigned int dwSec;
	//! A data for microseconds
	unsigned int dwUsec;
	//! A data of Irsub width
	unsigned int dwIrSubWidth;
	//! A data of Irsub height
	unsigned int dwIrSubHeight;
	//! A data of Irsub byte perline
	unsigned int dwIrSubBytePerLine;
	//! A data of Irsub lines
	unsigned int dwIrSubLines;
	//! A data of Irsub stride
	unsigned int dwIrSubStride; 
	//! A data of Irsub size
	unsigned int dwIrSubSize;
} VMF_IFP_IRSUB_INFO_T;

/**
 * A structure for thermal information.
 */
typedef struct
{
	//! A data of Image stride 
	unsigned int dwStride;
	//! A data of Raw vtemp
	short sRawVtemp;
}VMF_THERMAL_INFO_T;

/**
 * A structure for sub information.
 */
typedef struct {
	//! A data for seconds
	unsigned int dwSec;
	//! A data for microseconds
	unsigned int dwUsec;
	//! A data of sub width
	unsigned int dwSubWidth;
	//! A data of sub height 
	unsigned int dwSubHeight;
	//! A array data of sub plane byte per line 
	unsigned int dwSubPlaneBytePerLine[3];
	//! A array data of sub plane lines
	unsigned int dwSubPlaneLines[3];
	//! A array data of sub plane stride 
	unsigned int dwSubPlaneStride[3];
	//! A array data of sub plane size
	unsigned int dwSubPlaneSize[3];
	//! A data of Sub smaple FourCC pixel format.
	unsigned int dwFourCCSubPixFmt;
	//! A data of sub Image compress info
	unsigned int bSubCmprEn;
}VMF_IFP_SUB_INFO_T;

/**
 * @brief Function to set raw YUV video frame information from SSM header.
 *
 * @param[in] pbySsmBuff The SSM buffer.
 * @param[in] ptVsrcSsmInfo A VMF_VSRC_SSM_OUTPUT_INFO_T structure to set SSM header.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VSRC_SSM_SetInfo(unsigned char* pbySsmBuff, VMF_VSRC_SSM_OUTPUT_INFO_T* ptVsrcSsmInfo);


/**
 * @brief Function to fetch raw YUV video frame information from SSM header.
 *
 * @param[in] pbySsmBuff The SSM buffer.
 * @param[out] ptVsrcSsmInfo A VMF_VSRC_SSM_OUTPUT_INFO_T structure to get SSM header.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VSRC_SSM_GetInfo(unsigned char* pbySsmBuff, VMF_VSRC_SSM_OUTPUT_INFO_T* ptVsrcSsmInfo);

/**
 * @brief Function to fetch raw YUV video frame statistic information from SSM header.
 *
 * @param[in] pbySsmBuff The SSM buffer.
 * @param[out] ptStatInfo A VMF_STATS_MAP_INFO_T structure to get statistic information.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VSRC_SSM_GetStatInfo(unsigned char* pbySsmBuff, VMF_STATS_MAP_INFO_T* ptStatInfo);

/**
 * @brief Function to fetch raw YUV video frame mrf map information from SSM header.
 *
 * @param[in] pbySsmBuff The SSM buffer.
 * @param[out] ptMrfInfo A VMF_MRF_INFO_T structure to get mrf information.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VSRC_SSM_GetMrfInfo(unsigned char* pbySsmBuff, VMF_MRF_INFO_T* ptMrfInfo);

/**
 * @brief Function to fetch thermal info from SSM header.
 *
 * @param[in] pbySsmBuff The SSM buffer.
 * @param[out] ptThrInfo A VMF_THERMAL_INFO_T structure to get thermal information.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VSRC_SSM_GetThermalInfo(unsigned char* pbySsmBuff, VMF_THERMAL_INFO_T* ptThrInfo);

/**
 * @brief Function to fetch sub info from SSM header.
 *
 * @param[in] pbySsmBuff The SSM buffer.
 * @param[in] dwSubIdx The index of sub0 or sub1.
 * @param[out] ptSubInfo A structure to get sub0/sub1 information.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VSRC_SSM_GetIfpSubInfo(unsigned char* pbySsmBuff, unsigned int dwSubIdx, VMF_IFP_SUB_INFO_T 
		*ptSubInfo);

/**
 * @brief Function to fetch md info from SSM header.
 *
 * @param[in] pbySsmBuff The SSM buffer.
 * @param[out] ptMdInfo A structure to get md information.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VSRC_SSM_GetIfpMdInfo(unsigned char* pbySsmBuff, VMF_IFP_MD_INFO_T *ptMdInfo);

/**
 * @brief Function to fetch irsub info from SSM header.
 *
 * @param[in] pbySsmBuff The SSM buffer.
 * @param[out] ptIrSubInfo A structure to get irsub information.
 * @return Success: 0  Fail: negative integer.
 */
int VMF_VSRC_SSM_GetIfpIrSubInfo(unsigned char* pbySsmBuff, VMF_IFP_IRSUB_INFO_T *ptIrSubInfo);


#ifdef __cplusplus
}
#endif

#endif //! guard
