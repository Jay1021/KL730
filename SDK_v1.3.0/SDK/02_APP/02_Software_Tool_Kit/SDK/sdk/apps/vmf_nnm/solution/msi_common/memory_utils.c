//
// Created by meimei on 2025/7/17.
//

#include "include/memory_utils.h"
#include "log/include/log.h"

#include <stdio.h>
#include <string.h>

/**
 * Get memory information
 *
 * @return [MEMORY_INFO]
 */
MEMORY_INFO get_memory_info() {
    MEMORY_INFO memoryInfo = {0};
    char* memoryInfoFilePath = "/proc/meminfo";
    FILE* file = fopen(memoryInfoFilePath, "r");
    if (!file) {
        print_logs(LL_ERROR, true, "Open memory info file (%s) error.\n", memoryInfoFilePath);
        goto RETURN;
    }

    char line[256];
    while (fgets(line, sizeof(line), file)) {
        if (sscanf(line, "MemTotal: %ld kB", &memoryInfo.totalMemory) == 1) continue;
        if (sscanf(line, "MemFree: %ld kB", &memoryInfo.freeMemory) == 1) continue;
        if (sscanf(line, "Buffers: %ld kB", &memoryInfo.buffers) == 1) continue;
        if (sscanf(line, "Cached: %ld kB", &memoryInfo.cached) == 1) continue;
        if (sscanf(line, "CmaTotal: %ld kB", &memoryInfo.totalCam) == 1) continue;
        if (sscanf(line, "CmaFree: %ld kB", &memoryInfo.freeCam) == 1) continue;
    }
    fclose(file);

    RETURN:
    return memoryInfo;
}


/**
 * Print memory information
 */
void print_memory_info() {
    char* memoryInfoFilePath = "/proc/meminfo";
    FILE* file = fopen(memoryInfoFilePath, "r");
    if (!file) {
        print_logs(LL_ERROR, true, "Open memory info file (%s) error.\n", memoryInfoFilePath);
        return;
    }

    char line[256];
    print_logs(LL_DEBUG, true, "\n");
    while (fgets(line, sizeof(line), file)) {
        if (strncmp(line, "MemTotal", 8) == 0 ||
            strncmp(line, "MemFree", 7) == 0 ||
            strncmp(line, "Buffers", 7) == 0 ||
            strncmp(line, "Cached", 6) == 0 ||
            strncmp(line, "CmaTotal", 8) == 0 ||
            strncmp(line, "CmaFree", 7) == 0) {
            print_logs(LL_DEBUG, true, "%s", line);
        }
    }
    fclose(file);
}

/**
 * Print memory information on one line
 */
void print_memory_info_one_line() {
    MEMORY_INFO memoryInfo = get_memory_info();

    print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__,
               "MemTotal: %ld kB, MemFree: %ld kB, Buffers: %ld kB, Cached: %ld kB, CmaTotal: %ld kB, CmaFree: %ld kB\n",
               memoryInfo.totalMemory, memoryInfo.freeMemory,
               memoryInfo.buffers, memoryInfo.cached,
               memoryInfo.totalCam, memoryInfo.freeCam);
//    print_logs(LL_DEBUG, true,
//               "MemTotal: %ld kB, MemFree: %ld kB, Buffers: %ld kB, Cached: %ld kB, CmaTotal: %ld kB, CmaFree: %ld kB\n",
//               memoryInfo.totalMemory, memoryInfo.freeMemory,
//               memoryInfo.buffers, memoryInfo.cached,
//               memoryInfo.totalCam, memoryInfo.freeCam);
}