#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdarg.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>
#include <assert.h>

#include "cva_process.h"
#include "cv/cv.h"
#include "mem_broker.h"
#include "video_buf.h"

#define MODILE "bitdepth_s16u8"
#define SRC_BYTE (2)
#define DST_BYTE (1)

typedef struct {
	uint32_t dwWidth;
	uint32_t dwHeight;
	char *pcInFile;
	char *pcOutFile;
	FILE *pfInFile;
	FILE *pfOutFile;
	unsigned char *pbyInBuf;
	unsigned char *pbyOutBuf;
	unsigned int dwInStride;
	unsigned int dwOutStride;
	unsigned int dwOutSize;
	VMF_CVA_HANDLE_T *ptHandle;
} TDATA;

static void* get_memory(int dwSize, int bUsePhyMem)
{	
	if (dwSize == 0) return NULL;

	if (bUsePhyMem) {
		return MemBroker_GetMemory(dwSize, VMF_ALIGN_TYPE_DEFAULT);
	} else {
		return calloc(1, dwSize);
	}
}

static void rels_memory(void *pvBuf, int bUsePhyMem)
{
	if (bUsePhyMem) {
		MemBroker_FreeMemory(pvBuf);
	} else {
		free(pvBuf);
	}
}

static void rels_data(TDATA *ptData, int bUsePhyMem)
{
	if (ptData->pcInFile)
		free(ptData->pcInFile);

	if (ptData->pcOutFile)
		free(ptData->pcOutFile);

	if (ptData->pfInFile)
		fclose(ptData->pfInFile);

	if (ptData->pfOutFile)
		fclose(ptData->pfOutFile);

	if (ptData->pbyInBuf)
		rels_memory(ptData->pbyInBuf, bUsePhyMem);

	if (ptData->pbyOutBuf)
		rels_memory(ptData->pbyOutBuf, bUsePhyMem);	

	if (ptData->ptHandle)
		VMF_CVA_Release(ptData->ptHandle);
}

static int init_data(TDATA *ptData, uint32_t dwWidth, uint32_t dwHeight, int bUsePhyMem)
{
	int dwRet = -1;
	ptData->dwWidth = dwWidth;
	ptData->dwHeight = dwHeight;

	if (!(ptData->pfInFile = fopen(ptData->pcInFile, "rb"))){
		printf("[%s] fopen in file failed \n", __func__);	
		goto ERR;
	}

	if (!(ptData->pfOutFile = fopen(ptData->pcOutFile, "w"))){
		printf("[%s] fopen out file failed \n", __func__);	
		goto ERR;
	}

	if (!(ptData->ptHandle = VMF_CVA_Init())) {
		printf("[%s] init cva handle failed \n", __func__);
		goto ERR;
	}

	if (bUsePhyMem) {
		//! use edmc memory, width must 128 align
		//! use edmc memory, height must 64 align 
		uint32_t dwMemW = VMF_128_ALIGN(ptData->dwWidth);
		uint32_t dwMemH = VMF_64_ALIGN(ptData->dwHeight);
		uint32_t dwInSize = dwMemW * dwMemH * SRC_BYTE;	
		uint32_t dwOutSize = dwMemW * dwMemH * DST_BYTE;
		uint32_t dwLine = dwWidth * SRC_BYTE;
		if (!(ptData->pbyInBuf = get_memory(dwInSize, 1))) {
			printf("[%s] get input memory failed \n", __func__);
			goto ERR;
		} 

		memset(ptData->pbyInBuf, 0, dwInSize);
		MemBroker_CacheCopyBack(ptData->pbyInBuf, dwInSize);

		for (uint32_t i = 0; i < ptData->dwHeight; i++) {
			uint32_t dwOffset = dwMemW * SRC_BYTE * i;
			unsigned char *pbyTmp = (unsigned char *)ptData->pbyInBuf + dwOffset;
			if (dwLine != fread(pbyTmp, 1, dwLine, ptData->pfInFile)) {
				printf("[%s] fread failed \n", __func__);
				goto ERR;
			}

			MemBroker_CacheCopyBack(pbyTmp, dwLine);
		}

		if (!(ptData->pbyOutBuf = get_memory(dwOutSize, 1))) {
			printf("[%s] get out memory failed \n", __func__);
			goto ERR;
		}

		memset(ptData->pbyOutBuf, 0, dwOutSize);
		MemBroker_CacheFlush(ptData->pbyOutBuf, dwOutSize);
	} else {
		VMF_CVA_OPTION_T tOpt;
		uint32_t adwResult[BITDEPTH_S16U8_RES_CNT] = { 0 };
		memset(&tOpt, 0, sizeof(VMF_CVA_OPTION_T));

		uint32_t dwInSize = ptData->dwWidth * ptData->dwHeight * SRC_BYTE;

		tOpt.eType = CVA_OPT_QUERY;
		tOpt.aqwData[0] = ptData->dwWidth;
		tOpt.aqwData[1] = ptData->dwHeight;
		for (int i = 0; i < BITDEPTH_S16U8_RES_CNT; i++) {
			tOpt.apResult[i] = &adwResult[i];
		}		

		if (VMF_CVA_GetOptions(ptData->ptHandle, CVA_CV_CORE, CVA_CV_CORE_BITDEPTH, 
					CVA_CV_CORE_BITDEPTH_S16U8, &tOpt)) {
			printf("[%s] CVA get options failed\n", __func__);
			goto ERR;
		}

		if (!(ptData->pbyInBuf = get_memory(dwInSize, 0))) {
			printf("[%s] get input memory failed \n", __func__);
			goto ERR;
		}

		if (dwInSize != fread(ptData->pbyInBuf, 1, dwInSize, ptData->pfInFile)) {
			printf("[%s] Cannot read in file: %s\n", __func__, ptData->pcInFile);
			goto ERR;
		}

		//! save output size
		ptData->dwOutSize = adwResult[1];
		if (!(ptData->pbyOutBuf = get_memory(adwResult[1], 0))) {
			printf("[%s] get ouput memory failed \n", __func__);
			goto ERR;
		}
	}

	dwRet = 0;
ERR:
	return dwRet;
}

static int proc_data(TDATA *ptData, int bUsePhyMem)
{
	int dwRet = -1;
	BITDEPTH_S16U8_DATA_T tData;
	memset(&tData, 0, sizeof(BITDEPTH_S16U8_DATA_T));

	tData.dwImgW = ptData->dwWidth;
	tData.dwImgH = ptData->dwHeight;
	if (bUsePhyMem) {
		tData.pbyInBuf = MemBroker_GetPhysAddr(ptData->pbyInBuf);
		tData.dwInStride = VMF_128_ALIGN(tData.dwImgW);
		tData.pbyOutBuf = MemBroker_GetPhysAddr(ptData->pbyOutBuf);
		tData.dwOutStride = VMF_128_ALIGN(tData.dwImgW);
		tData.bUsePhyMem = 1;
	} else {
		tData.pbyInBuf = ptData->pbyInBuf;
		tData.dwInStride = tData.dwImgW;
		tData.pbyOutBuf = ptData->pbyOutBuf;
		tData.dwOutStride = tData.dwImgW;
	}

	if (VMF_CVA_ProcessOneFrame(ptData->ptHandle, CVA_CV_CORE, CVA_CV_CORE_BITDEPTH, 
				CVA_CV_CORE_BITDEPTH_S16U8, &tData)) {
		printf("[%s] CVA process one frame failed\n", __func__);
		goto ERR;
	}

	dwRet = 0;
ERR:
	return dwRet;
}

static int output_data(TDATA *ptData, int bUsePhyMem)
{
	if (bUsePhyMem) {
		for (uint32_t j = 0; j < ptData->dwHeight; j++) {
			unsigned int dwOffset = VMF_128_ALIGN(ptData->dwWidth) * DST_BYTE * j;
			unsigned char *pbyBuf = (unsigned char *)ptData->pbyOutBuf + dwOffset;
			unsigned int dwOutLine = ptData->dwWidth * DST_BYTE;
			if (dwOutLine != fwrite(pbyBuf, 1, dwOutLine, ptData->pfOutFile)) {
				printf("[%s] Cannot write out file: %s\n", __func__, ptData->pcOutFile);
				return -1;
			}
		}
	} else {
		if (ptData->dwOutSize != fwrite(ptData->pbyOutBuf, 1, ptData->dwOutSize, ptData->pfOutFile)) {
			printf("[%s] Cannot write out file: %s\n", __func__, ptData->pcOutFile);
			return -1;
		}
	}
	return 0;
}

static void print_usage(char *exec)
{
	printf("%s [-W NUM][-H NUM][-i STR][-o STR][-h]\n"
			"\t-W Width\n"
			"\t-H Height\n"
			"\t-i Input\n"
			"\t-o Output\n"
			"\t-p use_edmc\n"
			"\t-h Show the message\n"
			, exec);
}

int main(int argc, char *argv[])
{
	int ch = -1;
	int bUsePhyMem = 0;
	TDATA tData;
	uint32_t dwWidth = 0, dwHeight = 0;
	memset(&tData, 0, sizeof(TDATA));

	while ((ch = getopt(argc, argv, "W:H:i:o:p:h")) != -1) {
		switch (ch) {
			case 'W':
				dwWidth = atoi(optarg);
				break;
			case 'H':
				dwHeight = atoi(optarg);
				break;
			case 'i':
				tData.pcInFile = strdup(optarg);
				break;
			case 'o':
				tData.pcOutFile = strdup(optarg);
				break;
			case 'p':
				bUsePhyMem = atoi(optarg);
				break;
			case 'h':
			default:
				print_usage(argv[0]);
				exit(EXIT_FAILURE);
		}
	}

	if (0 == dwWidth || dwWidth % 2 != 0) {
		printf("Invalid width: %u\n", dwWidth);
		goto EXIT;
	}

	if (0 == dwHeight || dwHeight % 2 != 0) {
		printf("Invalid height: %u\n", dwHeight);
		goto EXIT;
	}

	if (!tData.pcInFile || !tData.pcOutFile) {
		printf("Invalid input/output file.\n");
		goto EXIT;
	}

	if (init_data(&tData, dwWidth, dwHeight, bUsePhyMem)) {
		printf("[%s] init data failed\n", __func__);	
		goto EXIT;
	}

	if (proc_data(&tData, bUsePhyMem)) {
		printf("[%s] proc data failed \n", __func__);
		goto EXIT;
	}

	if (output_data(&tData, bUsePhyMem)) {
		printf("[%s] proc data failed \n", __func__);
		goto EXIT;
	}

EXIT:
	rels_data(&tData, bUsePhyMem);
	return 0;
}
