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
#ifndef FOCUS_OSD_H
#define FOCUS_OSD_H
#include <vector_dma.h>
#include <sync_shared_memory.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct 
{
	unsigned int index;
	unsigned int enable;
} msg_focus_t;

typedef struct 
{
	unsigned int enable;
	unsigned int x;
	unsigned int y;
	unsigned int width;
	unsigned int height;
	unsigned long pass_focus_min;
	unsigned long pass_focus_max;
	unsigned long focus_valus;
} focus_window;

void setup_isp_privacy_mask(unsigned int dwEnable, unsigned int dwStartX, unsigned int dwStartY, 
	unsigned int dwWidth, unsigned int dwHeight);

int loadFocusConfig(char* configPath);
int release_focus_osd_memory( void );
int setup_focus_window(unsigned int dwIndex, unsigned int bEnable);
int enableFocusOSD_Process(unsigned int bEnable);

#ifdef __cplusplus
}
#endif

#endif
