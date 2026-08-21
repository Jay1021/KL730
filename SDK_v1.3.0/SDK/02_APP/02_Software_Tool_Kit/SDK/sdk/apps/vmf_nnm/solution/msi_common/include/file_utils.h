//
// Created by meimei on 2025/4/11.
//

#ifndef SDK_FILE_UTILS_H
#define SDK_FILE_UTILS_H

/**
 * Check file exist
 *
 * @param filePath
 *
 * @return 1: exist
 *         0: not exist
 */
int file_exists(const char* filePath);

/**
 * Copy file
 *
 * @param src_path
 * @param dst_path
 *
 * @return  0: Success
 *         -1: Fail
 */
    int copy_file(const char *src_path, const char *dst_path);

#endif //SDK_FILE_UTILS_H
