//
// Created by meimei on 2025/12/5.
//

#include "string.h"

#include "include/ifp_utils.h"
#include "log/include/log.h"

#include <video_source.h>

/**
 * Set IFP mirror
 *
 * @param vsrcHandle
 *
 * @return  0: Success
 *         -1: Fail
 */
int set_ifp_mirror(VMF_VSRC_HANDLE_T* vsrcHandle) {
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "=====>   Set ifp mirror   <=====\n");
    int ret = 0;

    // set ifp mirror
    VMF_IFP_OPTION_T tIfpOpt;
    VMF_IFP_OUT_OPTION_T tIfpOutCtrlOpt;
    memset(&tIfpOpt, 0, sizeof(VMF_IFP_OPTION_T));
    memset(&tIfpOutCtrlOpt, 0, sizeof(VMF_IFP_OUT_OPTION_T));

    // get option
    tIfpOpt.dwIndex = 0;
    tIfpOpt.eOptionFlag = IFP_OPTION_OUTPUT_CONTROL;
    tIfpOpt.pdwData = (unsigned int *) &tIfpOutCtrlOpt;

    ret = VMF_VSRC_GetIFPOptions(vsrcHandle, &tIfpOpt, 1);
    if (ret == 0) {
        print_logs(LL_SUCCESS, true, "Get ifp options [VMF_VSRC_GetIFPOptions] succeeded.\n");
    } else {
        print_logs(LL_ERROR, true, "Get ifp options [VMF_VSRC_GetIFPOptions] failed!!!\n");
        goto RETURN;
    }

    // set option
    tIfpOutCtrlOpt.bPriImgMirrorEn = tIfpOutCtrlOpt.bMrfMirrorEn = 1;
    ret = VMF_VSRC_SetIFPOptions(vsrcHandle, &tIfpOpt, 1);
    if (ret == 0) {
        print_logs(LL_SUCCESS, true, "Set ifp options [VMF_VSRC_SetIFPOptions] succeeded.\n");
    } else {
        print_logs(LL_ERROR, true, "Set ifp options [VMF_VSRC_SetIFPOptions] failed.\n");
    }

    RETURN:
    print_logs(LL_INFO, true, "================================\n");
    return ret;
}