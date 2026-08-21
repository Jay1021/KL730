//
// Created by meimei on 2026/4/21.
//

#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>

#include "include/directory_utils.h"

/**
 * Recursively create a directory path (equivalent to mkdir -p).
 * Each missing component in the path is created in order; EEXIST is not treated as an error.
 *
 * @param path  Directory path to create
 * @return 0 on success, -1 on failure
 */
int mkdir_p(const char *path) {
    char tmp[512];
    snprintf(tmp, sizeof(tmp), "%s", path);
    size_t len = strlen(tmp);
    if (len > 0 && tmp[len - 1] == '/') tmp[len - 1] = '\0';

    for (char *p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = '\0';
            if (mkdir(tmp, 0755) != 0 && errno != EEXIST) return -1;
            *p = '/';
        }
    }
    return (mkdir(tmp, 0755) != 0 && errno != EEXIST) ? -1 : 0;
}