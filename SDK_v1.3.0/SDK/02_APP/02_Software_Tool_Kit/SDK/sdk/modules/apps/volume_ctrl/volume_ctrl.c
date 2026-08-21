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
#include <stdbool.h>
#include <audio_vol_ctrl.h>

static void print_usage(const char *ap_name)
{
	/*
 	* Note: In Pesaro platform, please set volume=0 for Mute!!
 	*/
	fprintf(stderr, "Usage:\n"
			"    %s [-i is_input] -v volume [-m mode][-h]\n"
			"Options:\n"
			"    -i                 Set type of capture volume. Playback volume dones not need this parameter.\n"
			"    -m                 mode (0: ADC gain (Default), 1: ALC module). Only ADC gain mode can adjust volume.\n"
			"    -v                 Capture volume, Mic: 0~3, Line-in: 0~100. Playback volume: 0~100. \n"
			"    -p                 Print controler information.\n"
			"    -n                 Control name and value. Value range depends on control."
			"    -h                 This help.\n", ap_name);
}

int main(int argc, char **argv)
{
	int opt;
	bool bVolChange = false;
	long vol = 100;
	//long pga = 15;
	bool bInput = false;
	unsigned int dwType = 0;
	bool bModeChange = false;
	unsigned int mode = 0;
	bool bPrintCtrl = false;
	bool bNameControl = false;
	char acControlName[128] = {0};

	while ((opt = getopt(argc, argv, "i:Dhm:v:pn:")) != -1)
	{
		switch(opt)
		{
			case 'i':
				bInput = true;
				dwType = atoi(optarg);
				break;
			case 'v':
				bVolChange = true;
				vol = atoi(optarg);
				break;
			case 'm':
				bModeChange = true;
				mode = atoi(optarg);
				break;
			case 'p':
				bPrintCtrl = true;
				break;
			case 'n':
				bNameControl = true;
				sprintf(acControlName, "%s", optarg);
				if (optind < argc) 
					vol = atoi(argv[optind++]);
				else
					exit(EXIT_FAILURE);
				break;
			case 'h':
			default:
				print_usage(argv[0]);
				exit(EXIT_FAILURE);
		}
	}

	if(bPrintCtrl)
		ATK_Audio_PrintControl();

	if(bNameControl) {		
		return ATK_Audio_SetControl(acControlName, vol);
	}
	if(bModeChange)
		ATK_Audio_SetVolumeControlMode(mode);

	if(bVolChange) {
		if(bInput)
		{
			if(ATK_Audio_SetCaptureVolume(vol, dwType))
				printf("ATK_Audio_SetCaptureVolume failed.\n");
		}
		else
		{
			ATK_Audio_SetPlaybackVolume(vol);
		}
	}

	return 0;
}