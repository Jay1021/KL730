//
// Created by meimei on 2026/2/23.
//

#include <stdio.h>
#include <string.h>
#include <sys/utsname.h>

#include "include/version_utils.h"
#include "log/include/log.h"

/**
 * Get kernel version
 *
 * @param kernelVersion
 * @param bufferSize
 *
 * @return  0: Succeeded
 *         -1: Failed
 */
int get_kernel_version(char* kernelVersion, const size_t bufferSize) {
    struct utsname buffer;

    if (uname(&buffer) != 0) {
        return -1;
    }

    // 將 release 資訊拷貝到傳入的 buffer 中
    strncpy(kernelVersion, buffer.version, bufferSize - 1);
    kernelVersion[bufferSize - 1] = '\0';

    return 0;
}

/**
 * Get device tree blob (dtb) version
 *
 * @param dtbVersion
 * @param bufferSize
 *
 * @return  0: Succeeded
 *         -1: Failed
 */
int get_device_tree_blob_version(char* dtbVersion, const size_t bufferSize) {
    const char *dt_path = "/proc/device-tree/model";
    FILE *fp = fopen(dt_path, "r");

    if (fp == NULL) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__,  "Can not open /proc/device-tree/model !!!\n");
        return -1;
    }

    // 讀取檔案內容
    if (fgets(dtbVersion, bufferSize, fp) == NULL) {
        // 如果檔案存在但讀取失敗
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Read /proc/device-tree/model failed !!!\n");
        fclose(fp);
        return -1;
    }

    fclose(fp);

    // 去除結尾可能存在的換行符號或 null 字元 (Device Tree 屬性結尾常帶有 \0)
    const size_t len = strlen(dtbVersion);
    if (len > 0 && (dtbVersion[len - 1] == '\n' || dtbVersion[len - 1] == '\r')) {
        dtbVersion[len - 1] = '\0';
    }

    return 0;
}