//
// Created by meimei on 2026/1/21.
//

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>

#include "include/light_sensor_utils.h"
#include "log/include/log.h"

/**
 * Get light sensor value
 *
 * @param path
 * @return
 */
int get_light_value(const char* path) {
    int value = -1;

    int file = open(path, O_RDONLY);
    if (file < 0) {
        goto RETURN;
    }

    char buf[32];
    int len = read(file, buf, sizeof(buf) - 1);
    close(file);

    if (len <= 0) {
        goto RETURN;
    }

    buf[len] = '\0';
    value = atoi(buf);

    RETURN:
    if (value == -1) print_logs_and_name(LL_ERROR, __FILE__, __FUNCTION__, "Read light sensor file error.\n");
    return value;
}