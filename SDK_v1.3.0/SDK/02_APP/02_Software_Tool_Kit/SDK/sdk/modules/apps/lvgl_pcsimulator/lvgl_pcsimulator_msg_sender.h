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
#ifndef _MSG_FORMAT_H_
#define _MSG_FORMAT_H_

#define MSG_LVGL_BTN	"button"
#define MSG_LVGL_RST	"reset"
#define MSG_LVGL_EG 	"example"


/**
 * @struct	EXAMPLE_ID
 * @brief	The structure for EXAMPLE function id.
 */
typedef enum
{
    EXAMPLE_ID_DEMO = 0,
	EXAMPLE_ID_FONT,
    EXAMPLE_ID_ARC,
    EXAMPLE_ID_BAR,
    EXAMPLE_ID_BTN,
    EXAMPLE_ID_BTNM,
    EXAMPLE_ID_CALENDAR,
    EXAMPLE_ID_CANVAS,
    EXAMPLE_ID_CB,
    EXAMPLE_ID_CHART,
    EXAMPLE_ID_CONT,
    EXAMPLE_ID_COLORPICKER,
    EXAMPLE_ID_DDLIST,
    EXAMPLE_ID_GAUGE,
    EXAMPLE_ID_IMG,
    EXAMPLE_ID_IMGBTN,
    EXAMPLE_ID_KB,
    EXAMPLE_ID_LABEL,
    EXAMPLE_ID_LED,
    EXAMPLE_ID_LINE,
    EXAMPLE_ID_LIST,
    EXAMPLE_ID_LMETER,
    EXAMPLE_ID_MBOX,
    EXAMPLE_ID_PAGE,
    EXAMPLE_ID_PRELOAD,
    EXAMPLE_ID_ROLLER,
    EXAMPLE_ID_SLIDER,
    EXAMPLE_ID_SPINBOX,
    EXAMPLE_ID_SW,
    EXAMPLE_ID_TABLE,
    EXAMPLE_ID_TABVIEW,
    EXAMPLE_ID_TA,
    EXAMPLE_ID_TILEVIEW,
    EXAMPLE_ID_WIN,
    EXAMPLE_ID_GROUP,
    EXAMPLE_ID_IMG_2,
    EXAMPLE_ID_ANIMATION_1,
    EXAMPLE_ID_IMG_3,
    EXAMPLE_ID_TOTAL
} EXAMPLE_ID;



#endif //_MSG_FORMAT_H_
