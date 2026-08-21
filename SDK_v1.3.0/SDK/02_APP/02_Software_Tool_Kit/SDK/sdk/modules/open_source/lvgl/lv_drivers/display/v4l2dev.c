/**
 * @file v4l2dev.c
 *
 */

/*********************
 *      INCLUDES
 *********************/
#include "v4l2dev.h"
#if USE_V4L2DEV

#include "video_display.h"
#include "vector_dma.h"
#include "yuv_rgb_cvt.h"
#include "video_buf.h"
#include "frame_info.h"
#include "vmf_log.h"
#include "mem_broker.h"

#include <string.h>
#include <stdio.h>
#include <stdlib.h>

/*********************
 *      DEFINES
 *********************/
#define DUMP 0
#define LVGL_TAG "LVGL"

/**********************
 *      TYPEDEFS
 **********************/

/**********************
 *      STRUCTURES
 **********************/

/**********************
 *  STATIC PROTOTYPES
 **********************/
static void init_dma_handle(void);
#if DUMP
static void get_rgb(const char *, uint8_t *);
#endif

/**********************
 *  STATIC VARIABLES
 **********************/
static uint8_t *g_pbyCanvas = NULL;
static uint32_t g_dwCanvasSize;
static uint32_t g_dwCanvasStride;
static uint32_t dwDispIdx = 0;
static VMF_VIDEO_BUF_T g_atDispBuf[VMF_VIDEO_DISPLAY_MIN_QUEUE_SIZE];
static VMF_DMA_HANDLE_T *g_ptDmaHandle = NULL;
static VMF_DMA_DESCRIPTOR_T *g_ptDmaDesc = NULL;
static VMF_DMA_ADDR_T g_tDmaAddr;
static void update_screen(const lv_area_t *, lv_color_t *);
static int (*g_fnProc)(VMF_VDISP_HANDLE_T *, const VMF_VIDEO_BUF_T *, unsigned int *) = NULL;
static int (*g_fnStop)(VMF_VDISP_HANDLE_T *);

/**********************
 * GLOBAL VARIABLES
 **********************/

/**********************
 *      MACROS
 **********************/
#define PIXEL_STRIDE 4

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

int v4l2dev_init(void)
{
	VMF_VDISP_LAYER layer = 0;

	g_dwCanvasStride = VMF_64_ALIGN(lv_scr_get_hor_res() * PIXEL_STRIDE);
	g_dwCanvasSize = g_dwCanvasStride * lv_scr_get_ver_res();
	g_pbyCanvas = MemBroker_GetMemory(g_dwCanvasSize, VMF_ALIGN_TYPE_8_BYTE);
	if (!g_pbyCanvas) {
		LogE(LVGL_TAG, "Unalbe to allcoate g_pbyCanvas buffer\n");
		goto RELEASE;
	}
	memset(g_pbyCanvas, 0, g_dwCanvasSize);

	memset(g_atDispBuf, 0, sizeof g_atDispBuf);
	for (int i = 0; i < VMF_VIDEO_DISPLAY_MIN_QUEUE_SIZE; i++) {
		g_atDispBuf[i].apbyVirtAddr[0] = MemBroker_GetMemory(g_dwCanvasSize, VMF_ALIGN_TYPE_8_BYTE);
		if (!g_atDispBuf[i].apbyVirtAddr[0]) {
			LogE(LVGL_TAG, "Unalbe to allcoate display buffer\n");
			goto RELEASE;
		}
		memset(g_atDispBuf[i].apbyVirtAddr[0], 0, g_dwCanvasSize);
		g_atDispBuf[i].apbyPhysAddr[0] = MemBroker_GetPhysAddr(g_atDispBuf[i].apbyVirtAddr[0]);
	}

	init_dma_handle();
	g_tDmaAddr.pbySrcYPhysAddr = MemBroker_GetPhysAddr(g_pbyCanvas);
	g_tDmaAddr.dwTransSize = g_dwCanvasSize;

	switch ((layer = lv_src_get_layer())) {
	case VMF_VDISP_L0:
		g_fnProc = VMF_VDISP_ProcessOneFrame;
		g_fnStop = VMF_VDISP_Stop;
		break;

	case VMF_VDISP_L1:
		g_fnProc = VMF_VDISP_PIP_ProcessOneFrame;
		g_fnStop = VMF_VDISP_PIP_Stop;
		break;

	case VMF_VDISP_L2:
		g_fnProc = VMF_VDISP_PIP2_ProcessOneFrame;
		g_fnStop = VMF_VDISP_PIP2_Stop;
		break;

	default:
		LogE(LVGL_TAG, "Unsupported layer: %u\n", layer);
		goto RELEASE;
	}

	LogI(LVGL_TAG, "V4L2 device for LVGL is set up sucessfully\n");

	return 0;

RELEASE:
	v4l2dev_release();

	return -1;
}

void v4l2dev_release(void)
{
	VMF_VDISP_HANDLE_T *ptDispHandle = NULL;

	if ((ptDispHandle = lv_scr_get_disp_handle())){
		g_fnStop(ptDispHandle);
	}

	if (g_pbyCanvas)
		MemBroker_FreeMemory(g_pbyCanvas);

	for (int i = 0; i < VMF_VIDEO_DISPLAY_MIN_QUEUE_SIZE; i ++) {
		if (g_atDispBuf[i].apbyVirtAddr[0])
			MemBroker_FreeMemory(g_atDispBuf[i].apbyVirtAddr[0]);
	}

	if (g_ptDmaDesc)
		VMF_DMA_Descriptor_Destroy(g_ptDmaDesc);

	if (g_ptDmaHandle)
		VMF_DMA_Release(g_ptDmaHandle);

	LogI(LVGL_TAG, "V4L2 device for LVGL is released sucessfully\n");
}

/**
 * Flush a buffer to the marked area
 * @param drv pointer to driver where this function belongs
 * @param area an area where to copy `color_p`
 * @param color_p an array of pixel to copy to the `area` part of the screen
 */
void v4l2dev_flush(lv_disp_drv_t * drv, const lv_area_t * area, lv_color_t * color_p)
{
	static bool bIsInit = false;
	static lv_coord_t hor_res = 0, ver_res = 0;
	static VMF_VDISP_HANDLE_T *ptDispHandle = NULL;

	if (!bIsInit) {
		bIsInit = true;
		hor_res = lv_scr_get_hor_res();
		ver_res = lv_scr_get_ver_res();
		ptDispHandle = lv_scr_get_disp_handle();
	}

    if(!g_pbyCanvas
		|| !area
		|| !color_p
		|| area->x2 < 0
		|| area->y2 < 0
		|| area->x1 > hor_res - 1
		|| area->y1 > ver_res - 1) {
        lv_disp_flush_ready(drv);
        return;
    }

    /*Truncate the area to the screen*/
	update_screen(area, color_p);
	MemBroker_CacheCopyBack(g_pbyCanvas, g_dwCanvasSize);

	g_tDmaAddr.pbyDstYPhysAddr = g_atDispBuf[dwDispIdx].apbyPhysAddr[0];
	if (VMF_DMA_Descriptor_Update_Addr(g_ptDmaDesc, &g_tDmaAddr)) {
		LogE( LVGL_TAG, "[%s] VMF_DMA_Descriptor_Update_Addr failed!\n", __func__);
	}
	if (VMF_DMA_Setup(g_ptDmaHandle, &g_ptDmaDesc, 1)) {
		LogE( LVGL_TAG, "[%s] VMF_DMA_Setup failed!\n", __func__);
	}
	if (VMF_DMA_Process(g_ptDmaHandle)) {
		LogE( LVGL_TAG, "[%s] VMF_DMA_Process failed!\n", __func__);
	}

	MemBroker_CacheCopyBack(g_atDispBuf[dwDispIdx].apbyVirtAddr[0], g_dwCanvasSize);
	g_fnProc(ptDispHandle, &g_atDispBuf[dwDispIdx], &dwDispIdx);
#if DUMP
	get_rgb("g_pbyCanvas", g_pbyCanvas);
	get_rgb("display", g_atDispBuf[dwDispIdx].apdwData[0]);
#endif
    lv_disp_flush_ready(drv);
}

/**********************
 *   STATIC FUNCTIONS
 **********************/

void init_dma_handle(void)
{
	VMF_DMA_1D_INIT_T tDmaInitOpt;
	memset(&tDmaInitOpt, 0, sizeof tDmaInitOpt);
	tDmaInitOpt.dwFormatFlag = 0;
	g_ptDmaDesc = VMF_DMA_Descriptor_Create(DMA_1D, &tDmaInitOpt);
	g_ptDmaHandle = VMF_DMA_Init(1, 128);
}

#if DUMP
void get_rgb(const char *fmt, uint8_t *data)
{
	static int count = 0;
	int limit = 10;
	FILE *fp = NULL;
	char name[32];

	if (count >= limit)
		return;
	snprintf(name, 32, "%s_%i.rgb", fmt, count);
	fp = fopen(name, "wb");
	fwrite(data, 1, g_dwCanvasSize, fp);
	fflush(fp);
	fclose(fp);

	count++;
}
#endif

void update_screen(const lv_area_t *area, lv_color_t *color_p)
{
	lv_coord_t w = area->x2 - area->x1 + 1;
	for (lv_coord_t y = area->y1; y <= area->y2; y++) {
		uint32_t dwPos = area->x1 * PIXEL_STRIDE + y * g_dwCanvasStride;
		memcpy(&g_pbyCanvas[dwPos], color_p, w * PIXEL_STRIDE);
		color_p += w;
	}
}

#endif
