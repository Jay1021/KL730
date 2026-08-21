/**
 * @file        vmf_kcva_interface.h
 * @brief       kneron cva module functions
 *
 * @copyright   Copyright (c) 2022 Kneron Inc. All rights reserved.
 */

#ifndef _VMF_KCVA_INTERFACE_H
#define _VMF_KCVA_INTERFACE_H

#include "vmf_kcva.h"

typedef void* VMF_KCVA_HANDLE; 

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief VMF_KCVA module initialization function
 * @return if successed, return VMF_KCVA module handle; otherwise, return NULL
 * @note
 */
VMF_KCVA_HANDLE VMF_KCVA_Init();


/**
 * @brief VMF_KCVA module preprocess function
 * @param[in] handle, VMF_KCVA module handle
 * @param[in/out] param, VMF_KCVA parameter pointer
 * @return if successed, return VMF_KCVA_OK; otherwise, return error code
 * @note
 */
int VMF_KCVA_Preprocess(VMF_KCVA_HANDLE handle, VMF_KCVA_PARAMETER *param);


/**
 * @brief VMF_KCVA module task executing function
 * @param[in] handle, VMF_KCVA module handle
 * @return if successed, return VMF_KCVA_OK; otherwise, return error code
 * @note
 */
int VMF_KCVA_Run(VMF_KCVA_HANDLE handle);


/**
 * @brief VMF_KCVA module task no-block executing function
 * @param[in] handle, VMF_KCVA module handle
 * @return if successed, return VMF_KCVA_OK; otherwise, return error code
 * @note
 */
int VMF_KCVA_Run_Noblock(VMF_KCVA_HANDLE handle);


/**
 * @brief VMF_KCVA module task executing waiting function
 * @param[in] handle, VMF_KCVA module handle
 * @param[in] flag, waiting type, BLOCK means wait forever;
 *            NOBLOCK means checking running status
 * @return if task running is finished, return VMF_KCVA_OK, if task running is on going, return
 *         VMF_KCVA_HOST_RUN_WAIT; otherwise, return error code
 * @note
 */
int VMF_KCVA_Wait(VMF_KCVA_HANDLE handle, int flag);


/**
 * @brief VMF_KCVA module postprocess function
 * @param[in] handle, VMF_KCVA module handle
 * @param[in/out] param, VMF_KCVA parameter pointer
 * @return if successed, return VMF_KCVA_OK; otherwise, return error code
 * @note 
 */
int VMF_KCVA_Postprocess(VMF_KCVA_HANDLE handle, VMF_KCVA_PARAMETER *param);


/**
 * @brief VMF_KCVA module exit function
 * @param[in] handle, VMF_KCVA module handle
 * @return if successed, return VMF_KCVA_OK; otherwise, return error code
 * @note 
 */
int VMF_KCVA_Exit(VMF_KCVA_HANDLE handle);

#ifdef __cplusplus
}
#endif
#endif
