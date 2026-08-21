//
// Created by meimei on 2025/12/24.
//

#include <stdlib.h>
#include <stdio.h>
#include <pthread.h>
#include <string.h>

#include "include/led_utils.h"
#include "log/include/log.h"

/**
 * Set LED brightness
 *
 * @param value (0 ~ 100)
 *
 * @return  0: Success
 *          Other integers: Fail
 */
int set_led_brightness(const int value) {
    char cmd[256];
    snprintf(cmd, sizeof(cmd), "echo %d > %s", value, LED_PATH);
    print_logs(LL_INFO, true, "[%s] Set LED brightness %d... [%s]\n", __FUNCTION__, value, cmd);

    int ret = system(cmd);
    if (ret == 0) {
        print_logs(LL_SUCCESS, true, "[%s] Set LED brightness succeeded.\n", __FUNCTION__);
    } else {
        print_logs(LL_ERROR, true, "[%s] Set LED brightness failed (ret = %d). [%s]\n", __FUNCTION__, ret, cmd);
    }
    return ret;
}

/**
 * Get LED brightness
 *
 * @return [int]
 */
int get_led_brightness() {
    int brightness = 0;
    FILE *fp = fopen(LED_PATH, "r");
    if (!fp) {
        print_logs(LL_ERROR, true, "[%s] Open LED brightness file (%s) failed.\n", __FUNCTION__, LED_PATH);
        goto RETURN;;
    }

    fscanf(fp, "%d", &brightness);
    fclose(fp);

    RETURN:
    return brightness;
}