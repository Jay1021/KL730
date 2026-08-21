//
// Created by meimei on 2025/9/2.
//
#include "include/time_utils.h"

#include <time.h>

/**
 * Get time millisecond
 *
 * @return [long]
 */
long getTimeMillisecond() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

/**
 * Get time millisecond
 *
 * @return [long]
 */
long get_time_millisecond() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}