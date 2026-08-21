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
#include <stdlib.h>
#include <stddef.h>
#include <stdbool.h>
#include <unistd.h>
#include <string.h>
#include <fcntl.h>
#include <errno.h>
#include <ctype.h>
#include <sys/types.h>
#include <sys/stat.h>

#include "asc_msg_format.h"
#include "streamer_msg_format.h"
#include "msg_broker.h"

#define MSG_DATA_SIZE (256UL)

static void print_usage(const char *exec);

static void get_value(char *pcBase, MSG_OPT_INFO_T *ptOptInfo, unsigned dwIdx, const char *pcArg, size_t *pzStrLoc);
static int set_3a_opt(MSG_3A_OPTION_T *pt3aOpt, unsigned dwType, int argc, char *argv[]);
static int check_3a_opt(unsigned dwType, unsigned dwOptNum);
static void list_3a_opt(unsigned dwType);

void print_usage(const char *exec)
{
	printf("Usage:\n"
		"%1$s [-l STR] [-i NUM] [-e NUM] [-w NUM] [-a NUM] [-g] [-s STR/NUM ...]\n"
		"\t-l (List Types) (e/w/a)\n"
		"\t-i Sensor Index (Default: 0)\n"
		"\t-e Option Index (For AutoExposure)\n"
		"\t-w Option Index (For AutoWhiteBalance)\n"
		"\t-a Option Index (For AutoScene)\n"
		"\t-g (Get Option)\n"
		"\t-s Value0 Value1 (Set Option)...\n"
		"e.g %1$s -w 1 -g\n"
		"e.g %1$s -w 1 -s 16\n"
		"e.g %1$s -l w\n"
		, exec);
}

enum { GET, SET, OPS, };

void get_value(char *pcBase, MSG_OPT_INFO_T *ptOptInfo, unsigned dwIdx, const char *pcArg, size_t *pzStrLoc)
{
	MEM_INFO_T *ptMemInfo = &ptOptInfo->atMemInfo[dwIdx];
	void *pMemPtr = (void *) (pcBase + ptMemInfo->zLoc);

	unsigned dwTmp = 0;
	size_t zStrLoc = *pzStrLoc;
	size_t zLeftSpace = (MSG_DATA_SIZE - 1) - zStrLoc;
	size_t zNameBufLen = 0;
	char *pcStrHead = &pcBase[zStrLoc];
	size_t zStrLen = 0;

	switch (ptMemInfo->eCat) {
	case I:
		dwTmp = atoi(pcArg);
		memcpy(pMemPtr, &dwTmp, ptMemInfo->zSize);
		break;

	case F:
		switch (ptMemInfo->zSize) {
		case 4:
			*(float *) pMemPtr = atof(pcArg);
			break;

		case 8:
			*(double *) pMemPtr = atof(pcArg);
			break;

		default:
			break;
		}

		break;

	case P:
		zNameBufLen = strlen(pcArg) + 1;

		if (zNameBufLen > zLeftSpace) {
			printf("No enough space for file name: %s (%zu, %zu)\n",
					pcArg, zNameBufLen, zLeftSpace);
			exit(EXIT_FAILURE);
		}

		snprintf(pcStrHead, zLeftSpace, "%s", pcArg);
		zStrLen = strlen(pcStrHead);
		pcStrHead[zStrLen] = '@';
		*pzStrLoc += (zStrLen + 1);
		break;
	
	default:
		printf("Invalid argument category: %u\n", ptMemInfo->eCat);
		exit(EXIT_FAILURE);
	}
}

int set_3a_opt(MSG_3A_OPTION_T *pt3aOpt, unsigned dwType, int argc, char *argv[])
{
	MSG_OPT_INFO_T *ptOptInfo = NULL;
	char *pcBase = NULL;
	unsigned dwOptFlag = 0;
	unsigned dwMemCnt = 0;
	size_t zStrLoc = sizeof(MSG_3A_OPTION_T);

	dwOptFlag = pt3aOpt->eOptFlag.u;
	pcBase = (void *) &pt3aOpt->tParam;
	ptOptInfo = &g_apt3aOptInfo[dwType][dwOptFlag];

	if (0 == (dwMemCnt = ptOptInfo->dwMemCnt)) {
		printf("[%s] Invalid option flag: %u\n", __func__, dwOptFlag);
		return -1;
	}

	if ((unsigned) (argc - optind) < (dwMemCnt - 1)) {
		printf("[%s] Not enough argument count: %u, %u\n", __func__, dwMemCnt, dwOptFlag);
		return -1;
	}

	get_value(pcBase, ptOptInfo, 0, optarg, &zStrLoc);

	for (unsigned i = 1; i < dwMemCnt; i++)
		get_value(pcBase, ptOptInfo, i, argv[optind++], &zStrLoc);

	return 0;
}

int check_3a_opt(unsigned dwType, unsigned dwOptNum)
{
	MSG_OPT_INFO_T *ptOptInfoBase = g_apt3aOptInfo[dwType], *ptCurOptInfo = NULL;
	unsigned dwOptCnt = g_adw3aOptCnt[dwType];
	
	if (dwOptNum >= dwOptCnt) {
		printf("(%u) is over range (%u)\n", dwOptNum, (dwOptCnt - 1));
		return -1;
	}

	ptCurOptInfo = &ptOptInfoBase[dwOptNum];

	if (0 == ptCurOptInfo->dwMemCnt) {
		printf("(%u) is N/A (%s)\n", dwOptNum, ptCurOptInfo->szOptName);
		return -1;
	}

	return 0;
}

void list_3a_opt(unsigned dwType)
{
	MSG_OPT_INFO_T *ptOptInfoBase = g_apt3aOptInfo[dwType];
	unsigned dwOptCnt = g_adw3aOptCnt[dwType];

	for (unsigned i = 0; i < dwOptCnt; i++) {
		MSG_OPT_INFO_T *ptCurOptInfo = &ptOptInfoBase[i];
		printf("%3d : %s", i, ptCurOptInfo->szOptName);
		if (0 == ptCurOptInfo->dwMemCnt)
			printf(" (N/A)");
		printf("\n");
	}
}

int main(int argc, char* argv[])
{
	MsgContext tMsgCtx;
	union {
		MSG_3A_OPTION_T t3aOpt;
		char acData[MSG_DATA_SIZE];
	} uMsgData;
	MSG_3A_OPTION_T *pt3aOpt = &uMsgData.t3aOpt;

	unsigned dwMode = GET;
	unsigned dwType = AE;

	int adwTypeLut[] = {
		['e'] = AE,
		['w'] = AWB,
		['a'] = ASC,
	};

	const char *aszTypeLut[] = {
		['e'] = "AutoExposure",
		['w'] = "AutoWhiteBalance",
		['a'] = "AutoScene",
	};

	const char *aaszCmd[ALL][OPS] = {
		[AE] = {
			[GET] = AE_GET_OPTION,
			[SET] = AE_SET_OPTION,
		},
		[AWB] = {
			[GET] = AWB_GET_OPTION,
			[SET] = AWB_SET_OPTION,
		},
		[ASC] = {
			[GET] = ASC_GET_OPTION,
			[SET] = ASC_SET_OPTION,
		},
	};

	int ch = 0;

	memset(&uMsgData, 0, sizeof uMsgData);
	memset(&tMsgCtx, 0, sizeof tMsgCtx);

	while ((ch = getopt(argc, argv, "i:a:e:w:l:gs:")) != -1) {
		switch(ch) {
		case 'l':
			for (unsigned i = 0; i < strlen(optarg); i++) {
				unsigned char o = 0;
				switch ((o = optarg[i])) {
				case 'e':
				case 'w':
				case 'a':
					printf(" %s\n", aszTypeLut[o]);
					list_3a_opt(adwTypeLut[o]);
					break;
				default:
					printf("[%c] unsupported\n", o);
					continue;
				}
			}
			return 0;

		case 'i':
			pt3aOpt->dwIndex = atoi(optarg);
			break;

		case 'e':
		case 'w':
		case 'a':
			dwType = adwTypeLut[ch];
			pt3aOpt->eOptFlag.u = atoi(optarg);
			if (check_3a_opt(dwType, pt3aOpt->eOptFlag.u))
				return -1;
			break;

		case 'g':
			dwMode = 0;
			break;

		case 's':
			dwMode = 1;
			if (set_3a_opt(pt3aOpt, dwType, argc, argv)) {
				print_usage(argv[0]);
				return -1;
			}
			break;

		default:
			print_usage(argv[0]);
			return -1;
		}
	}

	if ((unsigned) dwMode >= OPS || (unsigned) dwType >= ALL) {
		printf("[Error] Mode: %u, Type: %u\n", dwMode, dwType);
		return -1;
	}

	tMsgCtx.pszHost   = ASC_TSK_HOST;
	tMsgCtx.dwHostLen = strlen(tMsgCtx.pszHost) + 1;

	tMsgCtx.pszCmd   = aaszCmd[dwType][dwMode];
	tMsgCtx.dwCmdLen = strlen(tMsgCtx.pszCmd) + 1;

	tMsgCtx.pbyData    = (void *) &uMsgData;
	tMsgCtx.dwDataSize = sizeof uMsgData;

	tMsgCtx.bHasResponse = 1;
	
	MsgBroker_SendMsg(VENC_CMD_FIFO, &tMsgCtx);
	
	return 0;
}
