//
// Created by meimei on 2026/2/23.
//

#ifndef SDK_VERSION_UTILS_H
#define SDK_VERSION_UTILS_H

#include <stddef.h>

/**
 * Get kernel version
 *
 * @param kernelVersion
 * @param bufferSize
 *
 * @return  0: Succeeded
 *         -1: Failed
 */
int get_kernel_version(char* kernelVersion, size_t bufferSize);

/**
 * Get device tree blob (dtb) version
 *
 * @param dtbVersion
 * @param bufferSize
 *
 * @return  0: Succeeded
 *         -1: Failed
 */
int get_device_tree_blob_version(char* dtbVersion, size_t bufferSize);

#endif //SDK_VERSION_UTILS_H