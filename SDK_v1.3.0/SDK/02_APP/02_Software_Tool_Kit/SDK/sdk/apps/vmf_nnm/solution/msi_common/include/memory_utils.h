//
// Created by meimei on 2025/7/17.
//

#ifndef SDK_MEMORY_UTILS_H
#define SDK_MEMORY_UTILS_H

/****************************************************/
/**               Memory Information               **/
/****************************************************/
typedef struct {
    long totalMemory;
    long freeMemory;
    long buffers;
    long cached;
    long totalCam;
    long freeCam;
} MEMORY_INFO;

/**
 * Get memory information
 *
 * @return [MEMORY_INFO]
 */
MEMORY_INFO get_memory_info();

/**
 * Print memory information
 */
void print_memory_info();

/**
 * Print memory information on one line
 */
void print_memory_info_one_line();

#endif //SDK_MEMORY_UTILS_H
