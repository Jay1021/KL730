//
// Created by meimei on 2025/12/5.
//

#ifndef SDK_IFP_UTILS_H
#define SDK_IFP_UTILS_H

// #include <video_source.h>
#include "../../../../vtcs_root_leipzig/include/vmf/video_source.h"

/**
 * Set IFP mirror
 *
 * @param vsrcHandle
 *
 * @return  0: Success
 *         -1: Fail
 */
int set_ifp_mirror(VMF_VSRC_HANDLE_T* vsrcHandle);

#endif //SDK_IFP_UTILS_H
