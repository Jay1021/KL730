#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdarg.h>
#include <signal.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>
#include <assert.h>
#include <pthread.h>

#include "cva_process.h"
#include "cv/cv.h"

#define RELS(O, F) do { \
	if (O) F(O); \
	O = 0; \
} while(0)

#define MODULE "rgb3_2_ym12"

static unsigned g_dwWidth = 0, g_dwHeight = 0;
static unsigned g_dwLoop = 10, g_dwInfinite = 0;
static char *g_pcInFile = NULL, *g_pcOutPfx = NULL, *g_pcOutExt = NULL;

static void print_msg(char *fmt, ...);
static void print_usage(char *exec);

void print_msg(char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);
	fprintf(stderr, "[%s] ", MODULE);
	vfprintf(stderr, fmt, ap);
	va_end(ap);
}

void print_usage(char *exec)
{
	print_msg("%s [-W NUM][-H NUM][-i STR][-o STR][-e STR][-l NUM][-t NUM][-I][-h]\n"
			"\t-W Width\n"
			"\t-H Height\n"
			"\t-i Input\n"
			"\t-o Output prefix (default: \"output\")\n"
			"\t-e Output extension (default: \"bin\")\n"
			"\t-l Loop (default: 10)\n"
			"\t-t Thread (default: 1)\n"
			"\t-I Infinite\n"
			"\t-h Show the message\n"
			, exec);
}

static sig_atomic_t g_tTerminate = 0;

void signal_handler(int signo)
{
	(void) signo;
	g_tTerminate = 1;
}

void *thread_loop(void *pData)
{
	unsigned dwSeq = (uintptr_t) (void *) pData;

	uint32_t dwInSize = 0;
	uint32_t dwOutSize = 0, adwOutSize[3] = { 0 };
	uint32_t adwResult[CVTCOLOR_U8_RES_CNT] = { 0 };

	char acOutFile[256] = { 0 };
	FILE *hInFile = NULL, *hOutFile = NULL;

	VMF_CVA_HANDLE_T *ptHandle = NULL;
	VMF_CVA_OPTION_T tOpt;
	CVTCOLOR_U8_DATA_T tData;

	memset(&tOpt, 0, sizeof tOpt);
	memset(&tData, 0, sizeof tData);

	tData.dwImgW = g_dwWidth;
	tData.dwImgH = g_dwHeight;
	tData.eMode = CVTCOLOR_U8_RGB3_YM12;

	tData.adwInStride[0] = 3 * g_dwWidth;
	dwInSize = tData.adwInStride[0] * g_dwHeight;

	if (!g_pcInFile) {
		print_msg("Invalid input file (%u)\n", dwSeq);
		goto exit;
	}

	if (!(hInFile = fopen(g_pcInFile, "r"))) {
		print_msg("Open input file: %s failed (%u)\n", g_pcInFile, dwSeq);
		goto exit;
	}

	if (!(tData.apbyInBuf[0] =  calloc(1, dwInSize))) {
		print_msg("Allocate in buffer: %u faile (%u)d\n", dwInSize, dwSeq);
		goto exit;
	}

	if (fread(tData.apbyInBuf[0], dwInSize, 1, hInFile) != 1) {
		print_msg("Read input file: %s failed (%u)\n", g_pcInFile, dwSeq);
		goto exit;
	}

	snprintf(&acOutFile[0], (sizeof acOutFile), "%s%u.%s",
			g_pcOutPfx, dwSeq, g_pcOutExt);

	if (!(hOutFile = fopen(&acOutFile[0], "w"))) {
		print_msg("Open output file: %s failed (%u)\n", &acOutFile[0], dwSeq);
		goto exit;
	}

	if (!(ptHandle = VMF_CVA_Init())) {
		print_msg("Init CVA handle failed (%u)\n", dwSeq);
		goto exit;
	}

	tData.adwOutStride[0] = g_dwWidth / 1;
	tData.adwOutStride[1] = g_dwWidth / 2;
	tData.adwOutStride[2] = g_dwWidth / 2;

	adwOutSize[0] = tData.adwOutStride[0] * g_dwHeight / 1;
	adwOutSize[1] = tData.adwOutStride[1] * g_dwHeight / 2;
	adwOutSize[2] = tData.adwOutStride[2] * g_dwHeight / 2;

	dwOutSize = adwOutSize[0] + adwOutSize[1] + adwOutSize[2];

	if (!(tData.apbyOutBuf[0] =  calloc(1, dwOutSize))) {
		print_msg("Allocate out buffer: %u failed (%u)\n", dwOutSize, dwSeq);
		goto exit;
	}

	tData.apbyOutBuf[1] = tData.apbyOutBuf[0] + adwOutSize[0];
	tData.apbyOutBuf[2] = tData.apbyOutBuf[1] + adwOutSize[1];

	tOpt.eType = CVA_OPT_QUERY;

	tOpt.aqwData[0] = g_dwWidth;
	tOpt.aqwData[1] = g_dwHeight;
	tOpt.aqwData[2] = CVTCOLOR_U8_RGB3_YM12;

	for (int i = 0; i < CVTCOLOR_U8_RES_CNT; i++)
		tOpt.apResult[i] = &adwResult[i];

	//! GetOptions can tell the user some information about the algorithm
	//! In the case, it would report the output count and the minial output size for each plane
	if (VMF_CVA_GetOptions(ptHandle, CVA_CV_IMGPROC, CVA_CV_IMGPROC_CVTCOLOR, CVA_CV_IMGPROC_CVTCOLOR_U8, &tOpt)) {
		print_msg("CVA get options failed (%u)\n", dwSeq);
		goto exit;
	}

	//! The output count should be equal to 3
	assert((sizeof adwOutSize / sizeof adwOutSize[0]) == adwResult[0]);
	//! Test the theoretical minimal output size for each plane
	for (uint32_t i = 0; i < adwResult[0]; i++)
		assert(adwOutSize[i] >= adwResult[i + 1]);

	for (uint32_t l = 0; !g_tTerminate && (g_dwInfinite || l < g_dwLoop); l++) {
		if (VMF_CVA_ProcessOneFrame(ptHandle, CVA_CV_IMGPROC, CVA_CV_IMGPROC_CVTCOLOR, CVA_CV_IMGPROC_CVTCOLOR_U8, &tData)) {
			print_msg("CVA process one frame failed (%u) (%u)\n", l, dwSeq);
			goto exit;
		}

		RELS(ptHandle, VMF_CVA_Release);

		if (!(ptHandle = VMF_CVA_Init())) {
			print_msg("Init CVA handle failed (%u) (%u)\n", l, dwSeq);
			goto exit;
		}
	}

	if (fwrite(tData.apbyOutBuf[0], dwOutSize, 1, hOutFile) != 1) {
		print_msg("Write output file: %s failed (%u)\n", &acOutFile[0], dwSeq);
		goto exit;
	}

exit:
	RELS(tData.apbyInBuf[0], free);
	RELS(tData.apbyOutBuf[0], free);

	RELS(hInFile, fclose);
	RELS(hOutFile, fclose);

	RELS(ptHandle, VMF_CVA_Release);

	return NULL;
}

int main(int argc, char *argv[])
{
	int ch = -1, ret = -1;
	uint32_t dwThrd = 1;
	pthread_t *ptThrd = NULL;

	while ((ch = getopt(argc, argv, "W:H:i:o:e:l:t:Ih")) != -1) {
		switch (ch) {
		case 'W':
			g_dwWidth = atoi(optarg);
			break;
		case 'H':
			g_dwHeight = atoi(optarg);
			break;
		case 'i':
			g_pcInFile = strdup(optarg);
			break;
		case 'o':
			g_pcOutPfx = strdup(optarg);
			break;
		case 'e':
			g_pcOutExt = strdup(optarg);
			break;
		case 'l':
			g_dwLoop = atoi(optarg);
			break;
		case 't':
			dwThrd = atoi(optarg);
			break;
		case 'I':
			g_dwInfinite = 1;
			break;
		default:
			print_usage(argv[0]);
			exit(EXIT_FAILURE);
		}
	}

	signal(SIGINT,  signal_handler);
	signal(SIGTERM, signal_handler);

	if (!g_pcInFile) {
		print_msg("No input file\n");
		goto exit;
	}

	if (!g_pcOutPfx)
		g_pcOutPfx = strdup("output");

	if (!g_pcOutExt)
		g_pcOutExt = strdup("bin");

	if (0 == g_dwWidth || g_dwWidth % 2 != 0) {
		print_msg("Invalid width: %u\n", g_dwWidth);
		goto exit;
	}

	if (0 == g_dwHeight || g_dwHeight % 2 != 0) {
		print_msg("Invalid height: %u\n", g_dwHeight);
		goto exit;
	}

	if (0 == g_dwLoop) {
		print_msg("Invalid loop: %u\n", g_dwLoop);
		goto exit;
	}

	if (0 == dwThrd) {
		print_msg("Invalid thread: %u\n", dwThrd);
		goto exit;
	}

	if (!(ptThrd = calloc(dwThrd, sizeof *ptThrd))) {
		print_msg("Allocate thread buffer failed\n");
		goto exit;
	}

	for (unsigned t = 0; t < dwThrd; t++) {
		char acName[256] = { 0 };

		pthread_create(&ptThrd[t], NULL, thread_loop, (void *) (uintptr_t) t);

		snprintf(&acName[0], (sizeof acName), "t%u", t);
		pthread_setname_np(ptThrd[t], &acName[0]);
	}

	for (unsigned t = 0; t < dwThrd; t++)
		pthread_join(ptThrd[t], NULL);

	ret = 0;

exit:
	RELS(ptThrd, free);
	RELS(g_pcInFile, free);
	RELS(g_pcOutPfx, free);
	RELS(g_pcOutExt, free);

	return ret;
}
