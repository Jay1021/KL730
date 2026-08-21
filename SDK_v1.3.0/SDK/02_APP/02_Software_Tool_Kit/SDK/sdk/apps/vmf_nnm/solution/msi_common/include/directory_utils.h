//
// Created by meimei on 2026/4/21.
//

#ifndef SDK_DIRECTORY_UTILS_H
#define SDK_DIRECTORY_UTILS_H

/**
 * Recursively create a directory path (equivalent to mkdir -p).
 * Each missing component in the path is created in order; EEXIST is not treated as an error.
 *
 * @param path  Directory path to create
 * @return 0 on success, -1 on failure
 */
int mkdir_p(const char *path);

#endif //SDK_DIRECTORY_UTILS_H