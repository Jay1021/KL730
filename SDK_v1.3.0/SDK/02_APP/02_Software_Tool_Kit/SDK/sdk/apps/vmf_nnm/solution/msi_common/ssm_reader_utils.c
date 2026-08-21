//
// Created by meimei on 2025/11/26.
//

#include <stddef.h>

#include "include/ssm_reader_utils.h"
#include "log/include/log.h"

#include "../../../../vtcs_root_leipzig/include/util/sync_shared_memory.h"

/**
 * Initialize SSM (Synchronous Shared Memory) reader
 *
 * @param ssmName
 *
 * @return [ssm_handle_t*]
 */
ssm_handle_t* init_ssm_reader(char* ssmName) {
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "=====>   Initialize SSM reader   <=====\n");
    print_logs(LL_INFO, true, "VOC ssm name: %s\n", ssmName);
    ssm_handle_t *ptSsmHandle = NULL;

    ptSsmHandle = SSM_Reader_Init(ssmName);
    if (ptSsmHandle)
        print_logs(LL_SUCCESS, true, "Initialize SSM reader [SSM_Reader_Init] succeeded.\n");
    else {
        print_logs(LL_ERROR, true, "Initialize SSM reader [SSM_Reader_Init] failed!!!\n");
    }

    print_logs(LL_INFO, true, "=======================================\n");
    return ptSsmHandle;
}

/**
 * Release SSM (Synchronous Shared Memory) reader
 *
 * @param pptSsmHandle
 *
 * @return  0: Success
 *         -1: Fail
 */
int release_ssm_reader(ssm_handle_t* pptSsmHandle) {
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "=====>   Release SSM reader   <=====\n");
    int ret = -1;

    if (pptSsmHandle) {
        ret = SSM_Release(pptSsmHandle);
        if (ret == 0) print_logs(LL_SUCCESS, true, "Release SSM reader [SSM_Release] succeeded.\n");
        else print_logs(LL_ERROR, true, "Release SSM reader [SSM_Release] failed (%d)!!!\n", ret);
    } else print_logs(LL_ERROR, true, "*pptSsmHandle is null.\n");

    print_logs(LL_INFO, true, "====================================\n");
    return ret;
}