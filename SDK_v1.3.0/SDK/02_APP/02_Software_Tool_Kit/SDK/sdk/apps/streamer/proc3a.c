#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>
#include <string.h>
#include <stdarg.h>
#include <errno.h>

#include "video_source.h"
#include "msg_broker.h"
#include "proc3a.h"
#include "asc_msg_format.h"

static int query_3a_opt(VMF_ASC_TSK_OPTION_T *ptAscTskOpt, char **ppcBase, MSG_OPT_INFO_T **pptOptInfo);
static int prepare_3a_opt(VMF_ASC_TSK_OPTION_T *ptAscTskOpt, bool bSetOpt, void *apExtraBuf[], unsigned *pdwExtraCnt, const char *aszFileName[]);
static void print_3a_opt(VMF_ASC_TSK_OPTION_T *ptAscTskOpt, bool bSetOpt, const char *aszFileName[]);

int proc_3a_opt(MsgContext *ptMsgCtx, get_vsrc_func fnGetVsrc, ...)
{
	if (!ptMsgCtx)
		return -1;

	VMF_VSRC_HANDLE_T *ptVsrcHandle = NULL;
	MSG_3A_OPTION_T *pt3aOpt = (void *) ptMsgCtx->pbyData;

	VMF_ASC_TSK_OPTION_T tAscTskOpt;
	int (*fnProcOpt)(VMF_VSRC_HANDLE_T *, VMF_ASC_TSK_OPTION_T *, unsigned ) = NULL;
	const char *szProcOpt = NULL;


	union {
		VMF_AE_OPTION_T  e;
		VMF_AWB_OPTION_T w;
		VMF_ASC_OPTION_T a;
	} u3aOpt;

	char acName[8] = { 0 };
	char acCmd[8] = { 0 };
	char acFmt[256] = { 0 };

	size_t zNameLen = sizeof acName;
	size_t zCmdLen = sizeof acCmd;
	size_t zFmtLen = sizeof acFmt;

	const char *aszFileName[ASC_MAX_MEM_CNT] = { NULL };
	void *apExtraBuf[ASC_MAX_MEM_CNT] = { NULL };
	unsigned dwExtraCnt = 0;

	bool bSetOpt = false;

	va_list ap;
	int ret = +1;

	if (!fnGetVsrc)
		return -1;

	va_start(ap, fnGetVsrc);
	ptVsrcHandle = fnGetVsrc(ap);
	va_end(ap);

	if (!ptVsrcHandle)
		return -1;

	if (strcasecmp(ptMsgCtx->pszHost, ASC_TSK_HOST))
		return -1;

	memset(&tAscTskOpt, 0, sizeof tAscTskOpt);
	memset(&u3aOpt, 0, sizeof u3aOpt);

	tAscTskOpt.pData = &u3aOpt;

	snprintf(&acFmt[0], zFmtLen, "%%%zu[a-z]_%%%zu[a-z]", (zNameLen - 1), (zCmdLen - 1));

	if (sscanf(ptMsgCtx->pszCmd, &acFmt[0], &acName[0], &acCmd[0]) != 2)
		goto exit;

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wcast-function-type"
	if (!strncmp(&acName[0], AE_NAME, zNameLen)) {
		tAscTskOpt.eOptionFlags = VMF_ASC_TASK_OPTION_AE;

		u3aOpt.e.dwIndex      = pt3aOpt->dwIndex;
		u3aOpt.e.eOptionFlags = pt3aOpt->eOptFlag.e;
		u3aOpt.e.pData        = &pt3aOpt->tParam.e;
	} else if (!strncmp(&acName[0], AWB_NAME, zNameLen)) {
		tAscTskOpt.eOptionFlags = VMF_ASC_TASK_OPTION_AWB;

		u3aOpt.w.dwIndex      = pt3aOpt->dwIndex;
		u3aOpt.w.eOptionFlags = pt3aOpt->eOptFlag.w;
		u3aOpt.w.pData        = &pt3aOpt->tParam.w;
	} else if (!strncmp(&acName[0], ASC_NAME, zNameLen)) {
		tAscTskOpt.eOptionFlags = VMF_ASC_TASK_OPTION_ASC;

		u3aOpt.a.dwIndex      = pt3aOpt->dwIndex;
		u3aOpt.a.eOptionFlags = pt3aOpt->eOptFlag.a;
		u3aOpt.a.pData        = &pt3aOpt->tParam.a;
	} else {
		goto exit;
	}
#pragma GCC diagnostic pop

	if (!strncmp(&acCmd[0], SET_CMD, zCmdLen)) {
		bSetOpt = true;
		fnProcOpt = VMF_VSRC_ASC_SetOptions;
		szProcOpt = "VMF_VSRC_ASC_SetOptions";
	} else if (!strncmp(&acCmd[0], GET_CMD, zCmdLen)) {
		fnProcOpt = VMF_VSRC_ASC_GetOptions;
		szProcOpt = "VMF_VSRC_ASC_GetOptions";
	} else {
		goto exit;
	}

	if (prepare_3a_opt(&tAscTskOpt, bSetOpt, apExtraBuf, &dwExtraCnt, aszFileName)) {
		printf("[%s][%d] prepare_3a_opt failed\n", __func__, __LINE__);
		goto exit;
	}

	if (fnProcOpt(ptVsrcHandle, &tAscTskOpt, 1)) {
		printf("[%s][%d] %s failed\n", __func__, __LINE__, szProcOpt);
		goto exit;
	}

	print_3a_opt(&tAscTskOpt, bSetOpt, aszFileName);

	ret = 0;

exit:
	for (unsigned i = 0; i < dwExtraCnt; i++)
		free(apExtraBuf[i]);

	return ret;
}

int query_3a_opt(VMF_ASC_TSK_OPTION_T *ptAscTskOpt, char **ppcBase, MSG_OPT_INFO_T **pptOptInfo)
{
	VMF_AE_OPTION_T  *ptAeOpt = NULL;
	VMF_AWB_OPTION_T *ptAwbOpt = NULL;
	VMF_ASC_OPTION_T *ptAscOpt = NULL;

	switch (ptAscTskOpt->eOptionFlags) {
	case VMF_ASC_TASK_OPTION_AE:
		ptAeOpt = ptAscTskOpt->pData;
		*ppcBase = ptAeOpt->pData;
		*pptOptInfo = &g_apt3aOptInfo[AE][ptAeOpt->eOptionFlags];
		break;

	case VMF_ASC_TASK_OPTION_AWB:
		ptAwbOpt = ptAscTskOpt->pData;
		*ppcBase = ptAwbOpt->pData;
		*pptOptInfo = &g_apt3aOptInfo[AWB][ptAwbOpt->eOptionFlags];
		break;

	case VMF_ASC_TASK_OPTION_ASC:
		ptAscOpt = ptAscTskOpt->pData;
		*ppcBase = ptAscOpt->pData;
		*pptOptInfo = &g_apt3aOptInfo[ASC][ptAscOpt->eOptionFlags];
		break;

	default:
		printf("[%s][%d] Unsupported option flag: %u\n", __func__, __LINE__, ptAscTskOpt->eOptionFlags);
		return -1;
	}

	return 0;
}

int prepare_3a_opt(VMF_ASC_TSK_OPTION_T *ptAscTskOpt, bool bSetOpt, void *apExtraBuf[], unsigned *pdwExtraCnt, const char *aszFileName[])
{
	MSG_OPT_INFO_T *ptOptInfo = NULL;
	char *pcBase = NULL;
	char *str = NULL, *save = NULL;
	unsigned dwFileCnt = 0;

	if (query_3a_opt(ptAscTskOpt, &pcBase, &ptOptInfo)) {
		printf("[%s][%d] query_3a_opt failed\n", __func__, __LINE__);
		return -1;
	}

	str = &pcBase[sizeof(MSG_3A_OPTION_T)];

	for (unsigned i = 0; i < ptOptInfo->dwMemCnt; i++) {
		MEM_INFO_T *ptMemInfo = &ptOptInfo->atMemInfo[i];
		void *pMemPtr = (void *) (pcBase + ptMemInfo->zLoc);
		void *pBuf = NULL;
		size_t zBufSz = 0;

		switch (ptMemInfo->eCat) {
		case P:
			zBufSz = TOTAL_GRID_NUM * ptMemInfo->zSize;
			if (!(pBuf = calloc(1, zBufSz))) {
				printf("[%s][%d] Allocate buffer failed (%s, %s, %zu)\n",
						__func__, __LINE__,
						ptOptInfo->szOptName, ptMemInfo->szName, zBufSz);
				return -1;
			}

			*(void **) pMemPtr = pBuf;
			apExtraBuf[(*pdwExtraCnt)++] = pBuf;

			if (bSetOpt) {
				char *token = NULL;
				char acToken[256] = { 0 }, *pcToken = &acToken[0], *pcSave = NULL;

				unsigned char *pbyData = pBuf;
				typedef long (*cvt_func)(const char *);
				cvt_func fnCvt = NULL;

				switch (ptMemInfo->zSize) {
				case 1:
				case 2:
				case 4:
				case 8:
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wcast-function-type"
					fnCvt = (8 == ptMemInfo->zSize) ? atol : (cvt_func) atoi;
#pragma GCC diagnostic pop
					break;

				default:
					printf("[%s][%d] Un-supported size (%s, %s, %zu)\n",
							__func__, __LINE__,
							ptOptInfo->szOptName, ptMemInfo->szName,
							ptMemInfo->zSize);
					return -1;
				}

				token = strtok_r(str, "@", &save);
				str = NULL;

				if (!token) {
					printf("[%s][%d] Get file name failed (%s, %s)\n",
							__func__, __LINE__,
							ptOptInfo->szOptName, ptMemInfo->szName);
					return -1;
				}

				snprintf(&acToken[0], (sizeof acToken), "%s", token);

				for (unsigned d = 0; d < MAX_DEV_NUM; d++) {
					char *part = NULL;

					char acCommand[256] = { 0 };
					unsigned dwFieldCnt = 0;

					FILE *stream = NULL;

					if (!(part = strtok_r(pcToken, ":", &pcSave)))
						break;

					pcToken = NULL;

					snprintf(acCommand, (sizeof acCommand),
							"awk '{ n += NF } END { print n }' %s", part);

					if (!(stream = popen(acCommand, "r"))) {
						printf("[%s][%d] Get field count failed (%s, %s, %s, %u)\n",
								__func__, __LINE__,
								ptOptInfo->szOptName, ptMemInfo->szName, part, d);
						return -1;
					}

					fscanf(stream, "%u", &dwFieldCnt);
					pclose(stream);

					if (dwFieldCnt > MAX_GRID_NUM)
						dwFieldCnt = MAX_GRID_NUM;

					if (!(stream = fopen(part, "r"))) {
						printf("[%s][%d] Open file failed (%s, %s, %s, %u)\n",
								__func__, __LINE__,
								ptOptInfo->szOptName, ptMemInfo->szName, part, d);
						return -1;
					}

					for (unsigned f = 0; f < dwFieldCnt;
							f++, pbyData += ptMemInfo->zSize) {
						char acField[64] = { 0 };
						int64_t sqwData = 0L;
						if (fscanf(stream, " %63s", &acField[0]) != 1)
							break;
						sqwData = fnCvt(&acField[0]);
						memcpy(pbyData, &sqwData, ptMemInfo->zSize);
					}
				}

				aszFileName[dwFileCnt++] = token;
			}

			break;

		default:
			break;
		}
	}

	return 0;
}

void print_3a_opt(VMF_ASC_TSK_OPTION_T *ptAscTskOpt, bool bSetOpt, const char *aszFileName[])
{
	MSG_OPT_INFO_T *ptOptInfo = NULL;
	char *pcBase = NULL;
	unsigned dwFileCnt = 0;

	if (query_3a_opt(ptAscTskOpt, &pcBase, &ptOptInfo)) {
		printf("[%s][%d] query_3a_opt failed\n", __func__, __LINE__);
		return;
	}

	printf(" %s\n", ptOptInfo->szOptName);

	for (unsigned i = 0; i < ptOptInfo->dwMemCnt; i++) {
		MEM_INFO_T *ptMemInfo = &ptOptInfo->atMemInfo[i];
		void *pMemPtr = (void *) (pcBase + ptMemInfo->zLoc);

		uint8_t byData = 0;
		uint16_t wData = 0;
		uint32_t dwData = 0;
		uint64_t qwData = 0;

		float fData = 0.0f;
		double dData = 0.0f;

		void *pBuf = NULL;
		int8_t  *psbyData = NULL;
		int16_t *pswData  = NULL;
		int32_t *psdwData = NULL;
		int64_t *psqwData = NULL;

		const char *szMsg = "N//A";
		char acTmp[128] = { 0 };

		printf("  ");

		switch (ptMemInfo->eCat) {
		case I:
			switch (ptMemInfo->zSize) {
			case 1:
				byData = *(uint8_t *) pMemPtr;
				printf("%s: %" PRIu8 "\n", ptMemInfo->szName, byData);
				break;

			case 2:
				wData = *(uint16_t *) pMemPtr;
				printf("%s: %" PRIu16 "\n", ptMemInfo->szName, wData);
				break;

			case 4:
				dwData = *(uint32_t *) pMemPtr;
				printf("%s: %" PRIu32 "\n", ptMemInfo->szName, dwData);
				break;

			case 8:
				qwData = *(uint64_t *) pMemPtr;
				printf("%s: %" PRIu64 "\n", ptMemInfo->szName, qwData);
				break;

			default:
				break;
			}

			break;

		case F:
			switch (ptMemInfo->zSize) {
			case 4:
				fData = *(float *) pMemPtr;
				printf("%s: %.4f\n", ptMemInfo->szName, fData);
				break;

			case 8:
				dData = *(double *) pMemPtr;
				printf("%s: %.8f\n", ptMemInfo->szName, dData);
				break;

			default:
				break;
			}

			break;

		case P:
			printf("%s: ", ptMemInfo->szName);
			pBuf = *(void **) pMemPtr;
			psbyData = pBuf;
			pswData  = pBuf;
			psdwData = pBuf;
			psqwData = pBuf;

			do {
				int iTmp = -1;
				FILE *hTmp = NULL;

				if (!pBuf)
					break;

				if (bSetOpt) {
					szMsg = aszFileName[dwFileCnt++];
					break;
				}

				snprintf(&acTmp[0], (sizeof acTmp),
						"%s/%s.%s.XXXXXX", TMP_DIR, ptMemInfo->szPfx, ASCTSK_STEM);
				if (-1 == (iTmp = mkstemp(&acTmp[0]))) {
					printf("[%s][%d] mktemp failed (%s, %s, %s)\n",
							__func__, __LINE__,
							ptOptInfo->szOptName, ptMemInfo->szName, strerror(errno));
					break;
				}

				szMsg = &acTmp[0];
				hTmp = fdopen(iTmp, "w");

				switch (ptMemInfo->zSize) {
				case 1:
					for (unsigned f = 0; f < TOTAL_GRID_NUM; f++, psbyData++)
						fprintf(hTmp, "%" PRId8 "\n", *psbyData);
					break;

				case 2:
					for (unsigned f = 0; f < TOTAL_GRID_NUM; f++, pswData++)
						fprintf(hTmp, "%" PRId16 "\n", *pswData);
					break;

				case 4:
					for (unsigned f = 0; f < TOTAL_GRID_NUM; f++, psdwData++)
						fprintf(hTmp, "%" PRId32 "\n", *psdwData);
					break;

				case 8:
					for (unsigned f = 0; f < TOTAL_GRID_NUM; f++, psqwData++)
						fprintf(hTmp, "%" PRId64 "\n", *psqwData);
					break;

				default:
					break;
				}

				fclose(hTmp);
			} while (0);

			printf("%s\n", szMsg);
			break;

		default:
			break;
		}
	}
}

void clean_3a_opt(void)
{
	FILE *stream = NULL;
	char acCommand[256] = { 0 };

	snprintf(&acCommand[0], (sizeof acCommand),
			"find %s -maxdepth 1 -type f -name '*.%s.*' -exec rm {} \\;", TMP_DIR, ASCTSK_STEM);

	stream = popen(acCommand, "r");

	pclose(stream);
}
