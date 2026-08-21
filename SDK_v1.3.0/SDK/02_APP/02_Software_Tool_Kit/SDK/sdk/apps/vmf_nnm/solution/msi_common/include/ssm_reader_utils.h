//
// Created by meimei on 2025/11/26.
//

#ifndef SDK_SSM_READER_UTILS_H
#define SDK_SSM_READER_UTILS_H

#include "sync_shared_memory.h"

/**
 * Initialize SSM (Synchronous Shared Memory) reader
 *
 * @param ssmName
 *
 * @return [ssm_handle_t*]
 */
ssm_handle_t* init_ssm_reader(char* ssmName);

/**
 * Release SSM (Synchronous Shared Memory) reader
 *
 * @param pptSsmHandle
 *
 * @return  0: Success
 *         -1: Fail
 */
int release_ssm_reader(ssm_handle_t* pptSsmHandle);

#endif //SDK_SSM_READER_UTILS_H
