#ifndef CVA_PROCESS_H
#define CVA_PROCESS_H

#include <stdint.h>

#define FILE_PATH_BUF_SIZE 64
#define DATA_MAX_CNT 16
#define RESULT_MAX_CNT 8

typedef enum {
	CVA_OPT_QUERY,
	CVA_OPT_MAX_CNT
} CVA_OPT_TYPE;

typedef enum {
	CVA_KERNEL_3X3,
	CVA_KERNEL_5X5,
	CVA_KERNEL_7X7,
	CVA_KERNEL_MAX_CNT
} CVA_KERNEL_TYPE;

typedef enum {
	CVA_INTERPOLATION_NEAREST,
	CVA_INTERPOLATION_BILINEAR,
	CVA_INTERPOLATION_AREA,
	CVA_INTERPOLATION_BICUBIC,
	CVA_INTERPOLATION_LANCOZ,
	CVA_INTERPOLATION_MAX_CNT
} CVA_INTERPOLATION_TYPE;

typedef struct vmf_cva_handle_t VMF_CVA_HANDLE_T;

typedef struct vmf_cva_option_t {
	CVA_OPT_TYPE eType;
	void *apResult[RESULT_MAX_CNT];
	uint64_t aqwData[DATA_MAX_CNT];
} VMF_CVA_OPTION_T;

VMF_CVA_HANDLE_T *VMF_CVA_Init(void);
int VMF_CVA_Release(VMF_CVA_HANDLE_T *ptHandle);
int VMF_CVA_ProcessOneFrame(VMF_CVA_HANDLE_T *ptHandle, int eModule, int eAlgo, int eFmt, void *pData);
int VMF_CVA_GetOptions(VMF_CVA_HANDLE_T *ptHandle, int eModule, int eAlgo, int eFmt, VMF_CVA_OPTION_T *ptOpt);

#endif
