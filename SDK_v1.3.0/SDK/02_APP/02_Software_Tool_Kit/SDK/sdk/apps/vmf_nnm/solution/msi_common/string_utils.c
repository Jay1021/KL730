//
// Created by meimei on 2025/12/30.
//

#include <stdio.h>
#include <stdlib.h>

#include "include/string_utils.h"

/**
 * Integer to string
 *
 * @param value
 *
 * @return [char*]
 */
char* int_to_str(int value) {
    char tmp[32];
    int len = snprintf(tmp, sizeof(tmp), "%d", value);

    char* str = malloc(len + 1);
    if (!str) return NULL;

    snprintf(str, len + 1, "%d", value);
    return str;
}
