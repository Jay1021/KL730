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
#include <stdio.h> 
#include <string.h>
#include <assert.h>
#include <pthread.h>
#include <sys/stat.h>
#include <ssm_info.h>
#include <mem_broker.h>
#include <mem_util.h>
#include <config_isp.h>
#include <iniparser.h>
#include "source.h"
#include "focus_osd.h"
#include "streamer.h"
#include "encode.h"

#define FOCUS_WINDOWS_CONFIG_PATH "./focusWindows.ini"
#define MAX_FOCUS_STRING_LENGTH   64
#define MAX_CONFIG_STRING_LENGTH  64
#define SSM_STATISTICS_NAME       "vsrc_ssm_ifp_0_statis"

extern VSource 	gSource;
extern Stream 	gStreams[MAX_STREAM];
extern unsigned int gEncodeStreamCount;

static void *g_pm_buf = NULL;
focus_window *gFocusWinows = NULL;
char **gchText_array = NULL;
ssm_handle_t	*ptSsmHandle = NULL;
static pthread_t g_tFocusOSDpid;
static unsigned int gFocusWinNum = 0;
static unsigned int gTextFontSize = 0;
static unsigned int gIsInitFont = 0;
static unsigned int gCanvasWidth = 0;
static unsigned int gCanvasHeight = 0;
static unsigned int gIsEnableFocusThread = 0;
static unsigned int gStatGridHorNum = 0;
static unsigned int gStatGridVerNum = 0;
static unsigned long **gFocusData;
static unsigned long gMaxWin2FocusValue = 0;

int loadFocusConfig(char* configPath){
	dictionary* ini = NULL;
	char search_str[MAX_CONFIG_STRING_LENGTH+1] = {0};
	unsigned int i = 0;
	struct stat info;

	gCanvasWidth = gStreams[0].lyt_config.tLayout.dwCanvasWidth;
	gCanvasHeight = gStreams[0].lyt_config.tLayout.dwCanvasHeight;
	if(NULL == configPath) {
		//! check file
		if (0 != stat(FOCUS_WINDOWS_CONFIG_PATH, &info))
			return -1;

		if (!(info.st_mode & S_IFREG))
			return -1;
		ini = iniparser_load(FOCUS_WINDOWS_CONFIG_PATH);
	}
	else {
		if (0 != stat(configPath, &info))
			return -1;

		if (!(info.st_mode & S_IFREG))
			return -1;
		ini = iniparser_load(configPath);
	}

	gFocusWinNum = iniparser_getint(ini, "focus:windows_count", 0);
	gTextFontSize = iniparser_getint(ini, "focus:osd_font_size", 0);
	gFocusWinows = calloc(gFocusWinNum, sizeof(focus_window));

	for(i = 0 ; i < gFocusWinNum ; i++)
	{
		gFocusWinows[i].enable = 1; // set enable at first

		snprintf(search_str, MAX_CONFIG_STRING_LENGTH, "window%u:x", i);
		gFocusWinows[i].x = iniparser_getint(ini, search_str, 0);

		snprintf(search_str, MAX_CONFIG_STRING_LENGTH, "window%u:y", i);
		gFocusWinows[i].y = iniparser_getint(ini, search_str, 0);

		snprintf(search_str, MAX_CONFIG_STRING_LENGTH, "window%u:width", i);
		gFocusWinows[i].width = iniparser_getint(ini, search_str, 0);

		snprintf(search_str, MAX_CONFIG_STRING_LENGTH, "window%u:height", i);
		gFocusWinows[i].height = iniparser_getint(ini, search_str, 0);

		snprintf(search_str, MAX_CONFIG_STRING_LENGTH, "window%u:focus_min", i);
		gFocusWinows[i].pass_focus_min = iniparser_getint(ini, search_str, 0);

		snprintf(search_str, MAX_CONFIG_STRING_LENGTH, "window%u:focus_max", i);
		gFocusWinows[i].pass_focus_max = iniparser_getint(ini, search_str, 0);

		gFocusWinows[i].focus_valus = 0;
	}

	gchText_array = calloc(gFocusWinNum+1, sizeof(char*)); // add one more text for Max focus
	if(gchText_array == NULL){
		printf("[%s] Text array allocate FAIL !!!\n", __func__);
	} else {
		for(i = 0 ; i < gFocusWinNum+1 ; i++)
		{
			gchText_array[i] = calloc(MAX_FOCUS_STRING_LENGTH+1, sizeof(char));
			if(gchText_array[i] == NULL){
				printf("[%s] Text array[%d] allocate FAIL !!!\n", __func__, i);
			}
		}
	}

	iniparser_freedict(ini);
	return 0;
}

int init_focus_text_overlay( void )
{
	int ret = 0;

	if(gIsInitFont == 0){
		FONT_INFO_T font_info;
		memset(&font_info, 0, sizeof font_info);
		font_info.nFontSize = gTextFontSize;
		font_info.pszFontPath = "DejaVuSans-Bold.ttf";
		font_info.fOutlineWidth = 2; // set 0, if outline is not needed
		font_info.tColorInfo.dwFontColor = 75 | (37<<8) | (66<<16); // Byte 0:y, 1:u, 2:v
		font_info.tColorInfo.dwBorderColor = 0 | (128<<8) | (128<<16); // Byte 0:y, 1:u, 2:v
		font_info.tColorInfo.dwBackColor = 0; // Byte 0:y, 1:u, 2:v, 3:alpha, set 0 as transparent background
		ret |= VMF_VENC_SetFont(gStreams[0].encoder.handle, &font_info);
		gIsInitFont = 1;
	}
	return ret;
}

int set_focus_text(unsigned int stream_index, unsigned int text_num, VMF_OVERLAY_TEXT_CONFIG_T* text_array)
{
	VMF_OVERLAY_CONFIG_T overlay_config;
	memset(&overlay_config, 0, sizeof(VMF_OVERLAY_CONFIG_T));
	overlay_config.eMode = VMF_OVERLAY_COLOR;
	overlay_config.dwTextCount = text_num;
	overlay_config.ptTextArray = text_array;

	return VMF_VENC_ConfigOverlay(gStreams[stream_index].encoder.handle, &overlay_config);
}

int getFocusStatisticData( void )
{
	unsigned char* pbyStatsBuf = NULL;
	ssm_buffer_t  ssm_buf;
 	memset(&ssm_buf, 0, sizeof(ssm_buffer_t));
	int ret = 0;
	(void)pbyStatsBuf;

	//! init 
	ptSsmHandle = SSM_Reader_Init(SSM_STATISTICS_NAME);	
	if (!ptSsmHandle) {
		printf("%s() failed, SSM_Reader_Init failed!\n", __func__);
		return -1;
	}
	
	VMF_STATS_MAP_INFO_T tStatInfo;
	if(0 != SSM_Reader_ReturnReceiveBuff(ptSsmHandle, &ssm_buf)) {
		if (gIsEnableFocusThread == 0) {
			ret = -1;
			goto SSM_BUFF_RELEASE;
		}
	}
	VMF_VSRC_SSM_GetStatInfo(ssm_buf.buffer, &tStatInfo);

	// allocate memory of Focus data array
	if (NULL == gFocusData) {
		gStatGridHorNum = tStatInfo.dwFocusBytePerLine/sizeof(unsigned long long);
		gStatGridVerNum = tStatInfo.dwFocusLines;
		gFocusData = calloc(gStatGridHorNum, sizeof(unsigned long*));
		if (gFocusData == NULL) {
			printf("[%s] Focus data array allocate FAIL !!!\n", __func__);
			ret = -1;
			goto SSM_BUFF_RELEASE;
		} else {
			for(unsigned int i = 0 ; i < gStatGridVerNum ; i++)
			{
				gFocusData[i] = calloc(gStatGridVerNum, sizeof(unsigned long));
				if(gFocusData[i] == NULL){
					printf("[%s] Text array[%d] allocate FAIL !!!\n", __func__, i);
					ret = -1;
					goto SSM_BUFF_RELEASE;
				}
			}
		}
	}
	pbyStatsBuf = ssm_buf.buffer + VMF_MAX_SSM_HEADER_SIZE;

	/****FOCUS****/
	if (-1 != tStatInfo.sdwFocusMapOffset) { //Focus0 grid x grid x QWORD
		unsigned long long *pFocus0Data = (unsigned long long *) (pbyStatsBuf + tStatInfo.sdwFocusMapOffset);
			for (size_t i=0; i < gStatGridHorNum ; i++) {
				for (size_t j=0; j < gStatGridVerNum; j++) {
					gFocusData[j][i] = *pFocus0Data & 0x0000000003FFFFFF;
					pFocus0Data = pFocus0Data + 1;
				}
			}
	} else {
		printf("[%s] no focus0 statics data \n", __func__);
		ret = -1;
	}

	if(gStatGridHorNum == 0 || gStatGridVerNum == 0){
		printf("[%s] Grid Hor/Ver is 0 !\n", __func__);
		ret = -1;
	}

SSM_BUFF_RELEASE:
	//! release 
	SSM_Reader_ReturnBuff(ptSsmHandle, &ssm_buf);
	SSM_Release(ptSsmHandle);
	return ret;
}

unsigned long get_focus_window_value(unsigned int dwIndex){
	unsigned int curX = gFocusWinows[dwIndex].x;
	unsigned int curY = gFocusWinows[dwIndex].y;
	unsigned int focusblockW = gCanvasWidth / gStatGridHorNum;
	unsigned int focusblockH = gCanvasHeight / gStatGridVerNum;
	unsigned int inAreaW = gCanvasWidth / gStatGridHorNum;
	unsigned int inAreaH = gCanvasHeight / gStatGridVerNum;
	float areaPercent = 0;
	unsigned long sum = 0;
	unsigned int i = 0, j = 0;

	for (i = 0; i < gStatGridHorNum ; i++) {
		if(focusblockW*(i+1) < curX){
			continue;
		} else if (focusblockW*(i+1) > gFocusWinows[dwIndex].x + gFocusWinows[dwIndex].width){
			if (focusblockW*i < gFocusWinows[dwIndex].x + gFocusWinows[dwIndex].width){
				inAreaW = gFocusWinows[dwIndex].x + gFocusWinows[dwIndex].width - (focusblockW*i);
			} else {
				continue;
			}
		} else {
			inAreaW = focusblockW*(i+1) - curX;
		}
		if(inAreaW > focusblockW)
			inAreaW = focusblockW;

		curY = gFocusWinows[dwIndex].y;
		for (j = 0; j < gStatGridVerNum; j++) {
			if(focusblockH*(j+1) < curY){
				continue;
			} else if (focusblockH*(j+1) > gFocusWinows[dwIndex].y + gFocusWinows[dwIndex].height){
				if (focusblockH*j < gFocusWinows[dwIndex].y + gFocusWinows[dwIndex].height){
					inAreaH = gFocusWinows[dwIndex].y + gFocusWinows[dwIndex].height - (focusblockH*j);
				} else {
					continue;
				}
			} else {
				inAreaH = focusblockH*(j+1) - curY;
			}
			if(inAreaH > focusblockH)
				inAreaH = focusblockH;


			areaPercent = (float)(inAreaW*inAreaH) / (gFocusWinows[dwIndex].width*gFocusWinows[dwIndex].height);
			sum = sum + (areaPercent*gFocusData[i][j]);

			curY = curY + inAreaH;
		}
		curX = curX + inAreaW;
	}
	return sum;
}

int setup_focus_window(unsigned int dwIndex, unsigned int bEnable){
	if(gFocusWinNum == 0 || gCanvasWidth == 0 || gCanvasHeight == 0){
		return -1;
	}

	if(gIsEnableFocusThread == 0){
		printf("Please enable focusOSD function first (--enablefocusOSD 1)\n");
		return -1;
	}

	if(dwIndex >= gFocusWinNum){
		printf("set window[%d] is larger than windows number, set to %d\n", dwIndex, gFocusWinNum - 1);
		dwIndex = gFocusWinNum - 1;
	}
	gFocusWinows[dwIndex].enable = bEnable;

	setup_isp_privacy_mask(bEnable, gFocusWinows[dwIndex].x, gFocusWinows[dwIndex].y, gFocusWinows[dwIndex].width, gFocusWinows[dwIndex].height);
	return 0;
}

void setup_isp_privacy_mask(unsigned int dwEnable, unsigned int dwStartX, unsigned int dwStartY, unsigned int dwWidth, unsigned int dwHeight)
{
	VMF_ISP_OPTION_T tIspOption;
	VMF_ISP_PM_CONFIG_T tIspPmOpt;

	if(dwWidth == 0 || dwHeight == 0)
		return ;

	memset(&tIspOption, 0, sizeof(VMF_ISP_OPTION_T));
	memset(&tIspPmOpt, 0, sizeof(VMF_ISP_PM_CONFIG_T));
	tIspOption.option_flag = ISP_OPTION_PRIVACY_MASK_SETTINGS;
	tIspOption.adwData[0] = addr2uint(&tIspPmOpt);

	unsigned int dwPmMapStride = 0, dwPmMaskSize = 0, dwFirstSet = 0;
	unsigned int dwInWidth = gCanvasWidth; 
	unsigned int dwInHeight = gCanvasHeight;
	unsigned char *pcTmpMaskBuffer = NULL;

	tIspPmOpt.bEnable = dwEnable;
	tIspPmOpt.abyColorYUV[0] = 75;
	tIspPmOpt.abyColorYUV[1] = 37;
	tIspPmOpt.abyColorYUV[2] = 66;

	dwPmMapStride = (dwInWidth + 15) >> 4;	//2*2 block use 1bit represetation, and minimum byte unit
 	dwPmMapStride = (dwPmMapStride + 15) & (~15);	//ISP PM need align to 16
	dwPmMaskSize = dwPmMapStride * (dwInHeight >> 1);
	tIspPmOpt.dwMaskStride = dwPmMapStride;
	tIspPmOpt.bMainMaskDisable = 0;
	tIspPmOpt.bResizeMaskDisable = 1;
	if (dwStartX + dwWidth >= dwInWidth)
		dwWidth = dwInWidth - dwStartX -1;
	if (dwStartY + dwHeight >= dwInHeight)
		dwHeight = dwInHeight - dwStartY -1;

	unsigned int dwPmx = dwStartX >> 1;
	unsigned int dwPmxE = (dwStartX + dwWidth) >> 1;
	unsigned int dwPmxByte = dwPmx / 8;
	unsigned int dwPmxEByte = dwPmxE / 8;
	unsigned int dwPmy = dwStartY >> 1;
	unsigned int dwPmyE = (dwStartY + dwHeight) >> 1;
	unsigned int dwPmyByte = dwPmy / 8;
	unsigned int dwPmyEByte = dwPmyE / 8;
	unsigned char ucLineS = 0x00, ucLineE = 0x00, ucLineM = 0x00;

	if (dwEnable == 1){
		ucLineS = 0x03;
		ucLineE = 0xC0;
		ucLineM = 0xFF;
	}

	if (g_pm_buf == NULL){
		g_pm_buf = MemBroker_GetMemory(sizeof(unsigned char)*dwPmMaskSize, VMF_ALIGN_TYPE_DEFAULT);
		if (g_pm_buf == NULL) {
			printf("[%s] malloc failed \n", __func__);
			return ;
		}
		memset(g_pm_buf, 0, dwPmMaskSize);
		dwFirstSet = 1;
	}
	tIspPmOpt.pMaskBuffer = (unsigned char*)g_pm_buf;
	if ((dwPmxEByte < dwPmxByte) || (dwPmyEByte < dwPmyByte)){
		printf("[%s] range failed \n", __func__);
		MemBroker_FreeMemory(g_pm_buf);
		g_pm_buf = NULL;		
		return;
	}

	//upper line
	pcTmpMaskBuffer = (unsigned char*)(tIspPmOpt.pMaskBuffer + tIspPmOpt.dwMaskStride * dwPmy);
	memset(pcTmpMaskBuffer + dwPmxByte, ucLineM, dwPmxEByte - dwPmxByte + 1);
	if ( pcTmpMaskBuffer != NULL ) {
		MemBroker_CacheCopyBack(pcTmpMaskBuffer + dwPmxByte, dwPmxEByte - dwPmxByte + 1);
	}
	pcTmpMaskBuffer = (unsigned char*)(tIspPmOpt.pMaskBuffer + tIspPmOpt.dwMaskStride * (dwPmy + 1));
	memset(pcTmpMaskBuffer + dwPmxByte, ucLineM, dwPmxEByte - dwPmxByte + 1);
	if ( pcTmpMaskBuffer != NULL ) {
		MemBroker_CacheCopyBack(pcTmpMaskBuffer + dwPmxByte, dwPmxEByte - dwPmxByte + 1);
	}

	//lower line
	pcTmpMaskBuffer = (unsigned char*)(tIspPmOpt.pMaskBuffer + tIspPmOpt.dwMaskStride * dwPmyE);
	memset(pcTmpMaskBuffer + dwPmxByte, ucLineM, dwPmxEByte - dwPmxByte + 1);
	if ( pcTmpMaskBuffer != NULL ) {
		MemBroker_CacheCopyBack(pcTmpMaskBuffer + dwPmxByte, dwPmxEByte - dwPmxByte + 1);
	}

	pcTmpMaskBuffer = (unsigned char*)(tIspPmOpt.pMaskBuffer + tIspPmOpt.dwMaskStride * (dwPmyE - 1));
	memset(pcTmpMaskBuffer + dwPmxByte, ucLineM, dwPmxEByte - dwPmxByte + 1);
	if ( pcTmpMaskBuffer != NULL ) {
		MemBroker_CacheCopyBack(pcTmpMaskBuffer + dwPmxByte, dwPmxEByte - dwPmxByte + 1);
	}

	//edge
	for (unsigned int i = dwPmy + 1; i <= dwPmyE - 1 ;i++){
		pcTmpMaskBuffer = (unsigned char*)(tIspPmOpt.pMaskBuffer + tIspPmOpt.dwMaskStride * i);
		if (dwEnable == 1){
			pcTmpMaskBuffer[dwPmxByte] |= ucLineS;
			pcTmpMaskBuffer[dwPmxEByte] |= ucLineE;
		} else {
			pcTmpMaskBuffer[dwPmxByte] = ucLineS;
			pcTmpMaskBuffer[dwPmxEByte] = ucLineE;
		}
	}

	if (dwFirstSet == 1) {
		if (VMF_VSRC_ConfigISP(gSource.handle, 0, 0, &tIspOption) != 0){	//only one stream, only one layer of isp config , only one isp.
			printf("[%s] VMF_VSRC_ConfigISP failed\n", __func__);
		}
	} else {
		if ( g_pm_buf != NULL ) {
			MemBroker_CacheCopyBack(g_pm_buf, sizeof(unsigned char) * dwPmMaskSize);
		}
	}
}

static void* showFocusValue(void* data __attribute__((unused)))
{
	unsigned int j = 0, focusTextNum = 0;
	unsigned long focusValue = 0;
	VMF_OVERLAY_TEXT_CONFIG_T* text_array = NULL;

	text_array = calloc(gFocusWinNum+1, sizeof(VMF_OVERLAY_TEXT_CONFIG_T));
	if (NULL == text_array) {
		printf("[%s] Text array allocate FAIL !!!\n", __func__);
		return NULL;
	}

	// set Max value to zero
	gMaxWin2FocusValue = 0;

	while (gIsEnableFocusThread) {

		if(-1 == getFocusStatisticData()){
			printf("[%s:%d] get Focus Statistic Data Error!! \n", __func__, __LINE__);
			break;
		}

		if (set_focus_text(0, 0, NULL) != 0) {
			printf("[%s:%d] set text overlay faild !!\n", __func__, __LINE__);
		}
		focusTextNum = 0;
		for( j = 0 ; j < gFocusWinNum ; j++){
			if(gFocusWinows[j].enable == 1){
				focusValue = get_focus_window_value(j);

				if(j == 2 && focusValue > gMaxWin2FocusValue){
					gMaxWin2FocusValue = focusValue;
				}

				setup_isp_privacy_mask(1, gFocusWinows[j].x, gFocusWinows[j].y, gFocusWinows[j].width, gFocusWinows[j].height);

				if(gchText_array){
					if(gchText_array[focusTextNum]){
						text_array[focusTextNum].dwPosX = VMF_32_ALIGN(gFocusWinows[j].x);
						text_array[focusTextNum].dwPosY = VMF_32_ALIGN(gFocusWinows[j].y);

						memset(gchText_array[focusTextNum], 0, (MAX_FOCUS_STRING_LENGTH+1)*sizeof(char));
						if(gFocusWinows[j].pass_focus_min > focusValue || gFocusWinows[j].pass_focus_max < focusValue){
							snprintf(gchText_array[focusTextNum], MAX_FOCUS_STRING_LENGTH, "%ld(Out of Range!)", focusValue);
						} else {
							snprintf(gchText_array[focusTextNum], MAX_FOCUS_STRING_LENGTH, "%ld", focusValue);
						}
						text_array[focusTextNum].pszText = gchText_array[focusTextNum];
						focusTextNum++;
					} else {
						printf("Focus Text %d error ! \n", focusTextNum);
					}
				} else {
					printf("Focus Text error ! \n");
				}
			}
		}

		if(gFocusWinows[2].enable == 1){
			// set string of max focus value
			text_array[focusTextNum].dwPosX = VMF_32_ALIGN(gFocusWinows[2].x-64);
			text_array[focusTextNum].dwPosY = VMF_32_ALIGN(gFocusWinows[2].y-96);
			memset(gchText_array[focusTextNum], 0, (MAX_FOCUS_STRING_LENGTH+1)*sizeof(char));
			snprintf(gchText_array[focusTextNum], MAX_FOCUS_STRING_LENGTH, "Max:%ld", gMaxWin2FocusValue);
			text_array[focusTextNum].pszText = gchText_array[focusTextNum];
			focusTextNum++;
		}

		init_focus_text_overlay();
		if (set_focus_text(0, focusTextNum, text_array) != 0) {
			printf("[%s:%d] set text overlay faild !!\n", __func__, __LINE__);
		}
		usleep(500000); // sleep 0.5 sec
	} // while

	// set focus thread is stop
	gIsEnableFocusThread = 0;

	// remove all privacy mask
	for( j = 0 ; j < gFocusWinNum ; j++){
		setup_isp_privacy_mask(0, gFocusWinows[j].x, gFocusWinows[j].y, gFocusWinows[j].width, gFocusWinows[j].height);
	}

	// release primary mask memory
	if(g_pm_buf){
		// free primary mask memory
		MemBroker_FreeMemory(g_pm_buf);
		g_pm_buf = NULL;
	}

	// remove text
	if (set_focus_text(0, 0, NULL) != 0) {
		printf("[%s:%d] set text overlay faild !!\n", __func__, __LINE__);
	}

	// free text array
	if(text_array){
		free(text_array);
		text_array = NULL;
	}

	// free focus data array
	for(unsigned int i = 0 ; i < gStatGridHorNum ; i++)
	{
		if(gFocusData[i]){
			free(gFocusData[i]);
		}
	}
	if(gFocusData){
		free(gFocusData);
	}
	gFocusData = NULL;

	return NULL;
}

int enableFocusOSD_Process(unsigned int bEnable)
{
	printf("[streamer] run FocusOSD Process, set enable = %d \n", (int)bEnable );
	if(gIsEnableFocusThread == 0){
		if(bEnable == 1){
			// set all enable
			for( unsigned int j = 0 ; j < gFocusWinNum ; j++){
				gFocusWinows[j].enable = 1;
			}

			// create thread
			if (0 != pthread_create(&g_tFocusOSDpid, NULL, showFocusValue, NULL)) {
				printf("[streamer] create focus osd thread faild !\n");
				return -1;
			}
			gIsEnableFocusThread = 1;
		}
	} else {
		if(bEnable == 0){
			gIsEnableFocusThread = 0;
		}
	}
	return 0;
}

int release_focus_osd_memory( void )
{
	gIsEnableFocusThread = 0;

	// free data of focus windows
	if(gFocusWinows){
		free(gFocusWinows);
	}

	// free text array
	for(unsigned int i = 0 ; i < gFocusWinNum + 1 ; i++)
	{
		if(gchText_array[i]){
			free(gchText_array[i]);
		}
	}
	if(gchText_array){
		free(gchText_array);
	}
	gchText_array = NULL;

	return 0;
}
