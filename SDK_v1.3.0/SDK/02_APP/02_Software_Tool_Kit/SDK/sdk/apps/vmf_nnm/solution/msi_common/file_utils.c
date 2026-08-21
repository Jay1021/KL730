//
// Created by meimei on 2025/4/11.
//
#include "include/file_utils.h"

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

/**
 * Check file exist
 *
 * @param filePath
 *
 * @return 1: exist
 *         0: not exist
 */
int file_exists(const char* filePath) {
    struct stat info;
    if (stat(filePath, &info) != 0) {
        return 0;
    } return 1;
}


/**
 * Copy file
 *
 * @param src_path
 * @param dst_path
 *
 * @return  0: Success
 *         -1: Fail
 */
int copy_file(const char *src_path, const char *dst_path) {
    FILE *src = NULL;
    FILE *dst = NULL;
    char buffer[4096];
    size_t bytes;

    src = fopen(src_path, "rb");
    if (!src) {
        return -1;
    }

    dst = fopen(dst_path, "wb");
    if (!dst) {
        fclose(src);
        return -1;
    }

    while ((bytes = fread(buffer, 1, sizeof(buffer), src)) > 0) {
        if (fwrite(buffer, 1, bytes, dst) != bytes) {
            fclose(src);
            fclose(dst);
            return -1;
        }
    }

    fclose(src);
    fclose(dst);
    return 0;   // success
}