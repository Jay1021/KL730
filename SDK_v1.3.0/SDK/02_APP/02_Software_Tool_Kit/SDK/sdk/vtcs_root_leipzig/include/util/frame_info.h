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
#ifndef VMF_FRAME_INFO_H
#define VMF_FRAME_INFO_H

#ifdef __cplusplus
extern "C" {
#endif

/*! Make from four character codes to one 32-bits DWORD */
#ifndef VMF_MAKEFOURCC
#define VMF_MAKEFOURCC(ch0, ch1, ch2, ch3)  ((unsigned int)(unsigned char)(ch0) | ((unsigned int)(unsigned char)(ch1) << 8) | ((unsigned int)(unsigned char)(ch2) << 16) | ((unsigned int)(unsigned char)(ch3) << 24 ))
#endif //defined(VMF_MAKEFOURCC)

/*! FOURCC for video conf */
#ifndef VMF_FOURCC_CONF
#define VMF_FOURCC_CONF (VMF_MAKEFOURCC('C','O','N','F'))
#endif

/*! FOURCC for H264 video codec */
#ifndef VMF_FOURCC_H264
#define VMF_FOURCC_H264 (VMF_MAKEFOURCC('H','2','6','4'))
#endif

/*! FOURCC for H265 video codec */
#ifndef VMF_FOURCC_H265
#define VMF_FOURCC_H265 (VMF_MAKEFOURCC('H','2','6','5'))
#endif

/*! FOURCC for JPEG image codec */
#ifndef VMF_FOURCC_JPEG
#define VMF_FOURCC_JPEG (VMF_MAKEFOURCC('J','P','E','G'))
#endif

/*! FOURCC for planar YUV420 */
#ifndef VMF_FOURCC_YM12
#define VMF_FOURCC_YM12 (VMF_MAKEFOURCC('Y','M','1','2'))
#endif

/*! FOURCC for planar YUV422 */
#ifndef VMF_FOURCC_YM16
#define VMF_FOURCC_YM16 (VMF_MAKEFOURCC('Y','M','1','6'))
#endif

/*! FOURCC for planar YUV444 */
#ifndef VMF_FOURCC_YM24
#define VMF_FOURCC_YM24 (VMF_MAKEFOURCC('Y','M','2','4'))
#endif

/*! FOURCC for planar YUV420 + A */
#ifndef VMF_FOURCC_VM0A
#define VMF_FOURCC_VM0A (VMF_MAKEFOURCC('V','M','0','A'))
#endif

/*! FOURCC for planar YUV422 + A */
#ifndef VMF_FOURCC_VM2A
#define VMF_FOURCC_VM2A (VMF_MAKEFOURCC('V','M','2','A'))
#endif

/*! FOURCC for planar YUV444 + A */
#ifndef VMF_FOURCC_VM4A
#define VMF_FOURCC_VM4A (VMF_MAKEFOURCC('V','M','4','A'))
#endif

/*! FOURCC for planar compressed YUV420 */
#ifndef VMF_FOURCC_VM0C
#define VMF_FOURCC_VM0C (VMF_MAKEFOURCC('V','M','0','C'))
#endif

/*! FOURCC for planar compressed YUV422 */
#ifndef VMF_FOURCC_VM2C
#define VMF_FOURCC_VM2C (VMF_MAKEFOURCC('V','M','2','C'))
#endif

/*! FOURCC for planar compressed YUV444 */
#ifndef VMF_FOURCC_VM4C
#define VMF_FOURCC_VM4C (VMF_MAKEFOURCC('V','M','4','C'))
#endif

/*! FOURCC for planar RGB888 */
#ifndef VMF_FOURCC_VMRX
#define VMF_FOURCC_VMRX (VMF_MAKEFOURCC('V','M','R','X'))
#endif

/*! FOURCC for planar RGBA8888 */
#ifndef VMF_FOURCC_VMRA
#define VMF_FOURCC_VMRA (VMF_MAKEFOURCC('V','M','R','A'))
#endif

/*! FOURCC for packed BGRA8888 */
#ifndef VMF_FOURCC_AR24
#define VMF_FOURCC_AR24 (VMF_MAKEFOURCC('A','R','2','4'))
#endif

/*! FOURCC for packed BGRA4444 */
#ifndef VMF_FOURCC_AR12
#define VMF_FOURCC_AR12 (VMF_MAKEFOURCC('A','R','1','2'))
#endif

/*! FOURCC for packed BGR565 */
#ifndef VMF_FOURCC_RGBP
#define VMF_FOURCC_RGBP (VMF_MAKEFOURCC('R','G','B','P'))
#endif

/*! FOURCC for packed VUYA8888 */
#ifndef VMF_FOURCC_VUYA
#define VMF_FOURCC_VUYA (VMF_MAKEFOURCC('V','U','Y','A'))
#endif

/*! FOURCC for packed VUYA4444 */
#ifndef VMF_FOURCC_Y444
#define VMF_FOURCC_Y444 (VMF_MAKEFOURCC('Y','4','4','4'))
#endif

/*! FOURCC for packed VUY556 */
#ifndef VMF_FOURCC_VY65
#define VMF_FOURCC_VY65 (VMF_MAKEFOURCC('V','Y','6','5'))
#endif

/*! FOURCC for palette */
#ifndef VMF_FOURCC_PAL8
#define VMF_FOURCC_PAL8 (VMF_MAKEFOURCC('P','A','L','8'))
#endif

/*! FOURCC for palette + alpha*/
#ifndef VMF_FOURCC_VPRA
#define VMF_FOURCC_VPRA (VMF_MAKEFOURCC('V','P','R','A'))
#endif

/*! FOURCC for privacy mask*/
#ifndef VMF_FOURCC_VPMM
#define VMF_FOURCC_VPMM (VMF_MAKEFOURCC('V','P','M','M'))
#endif

/*! FOURCC for MONO image (GREY is from V4L2_PIX_FMT_GREY (‘GREY’))*/
#ifndef VMF_FOURCC_MONO
#define VMF_FOURCC_MONO (VMF_MAKEFOURCC('G','R','E','Y'))
#endif

/*! FOURCC for UYVY image (UYVY is from V4L2_PIX_FMT_UYVY (‘UYVY’))*/
#ifndef VMF_FOURCC_UYVY
#define VMF_FOURCC_UYVY (VMF_MAKEFOURCC('U','Y','V','Y'))
#endif

/*! FOURCC for VYUY image (VYUY is from V4L2_PIX_FMT_VYUY (‘VYUY’))*/
#ifndef VMF_FOURCC_VYUY
#define VMF_FOURCC_VYUY (VMF_MAKEFOURCC('V','Y','U','Y'))
#endif

/*! FOURCC for YUYV image (YUYV is from V4L2_PIX_FMT_YUYV (‘YUYV’))*/
#ifndef VMF_FOURCC_YUYV
#define VMF_FOURCC_YUYV (VMF_MAKEFOURCC('Y','U','Y','V'))
#endif

/*! FOURCC for YVYU image (YVYU is from V4L2_PIX_FMT_YVYU (‘YVYU’))*/
#ifndef VMF_FOURCC_YVYU
#define VMF_FOURCC_YVYU (VMF_MAKEFOURCC('Y','V','Y','U'))
#endif

/*! FOURCC for BGR24 image (BGR3 is from V4L2_PIX_FMT_BGR24 ('BGR3'))*/
#ifndef VMF_FOURCC_BGR24
#define VMF_FOURCC_BGR24 (VMF_MAKEFOURCC('B','G','R','3'))
#endif

/*! FOURCC for RGB24 image (RGB3 is from V4L2_PIX_FMT_RGB24 ('RGB3'))*/
#ifndef VMF_FOURCC_RGB24
#define VMF_FOURCC_RGB24 (VMF_MAKEFOURCC('R','G','B','3'))
#endif

/*! FOURCC for XBGR32 image (XBGR32 is from V4L2_PIX_FMT_XBGR32 ('XBGR32'))*/
#ifndef VMF_FOURCC_XBGR32
#define VMF_FOURCC_XBGR32 (VMF_MAKEFOURCC('X','R','2','4'))
#endif

/*! FOURCC for RGBX32 image (RGBX32 is from V4L2_PIX_FMT_RGBX32 ('RGBX32'))*/
#ifndef VMF_FOURCC_RGBX32
#define VMF_FOURCC_RGBX32 (VMF_MAKEFOURCC('X','B','2','4'))
#endif

/*
 * A data Structure for HW Device ID
 */
typedef enum
{
	VMF_HW_VIC = 0,
	VMF_HW_IFP,
	VMF_HW_AE,
	VMF_HW_AWB,
	VMF_HW_ASC,
	VMF_HW_ISP
} VMF_HW_DEVICE_ID;

/*
 * A data Structure for Frame Info 
 */
typedef struct
{
	//! A data for seconds
	unsigned int dwSec;

	//! A data for microseconds
	unsigned int dwUSec;
} vmf_frame_info_t;

typedef vmf_frame_info_t VMF_FRAME_INFO_T;

/*
 * A data Structure for VMF Buffer 
 */
typedef struct
{
	//! A data for position X
	unsigned int dwPosX;

	//! A data for position Y
	unsigned int dwPosY;

	//! A data for stride
	unsigned int dwStride;

	//! A data for height
	unsigned int dwHeight;
} vmf_buf_alloc_t;

typedef vmf_buf_alloc_t VMF_BUF_ALLOC_T;

#ifdef __cplusplus
}
#endif

#endif


