//
// Created by meimei on 2025/12/22.
//

#include <stdlib.h>
#include <stdio.h>
#include <pthread.h>
#include <string.h>

#include "include/play_wav_utils.h"
#include "log/include/log.h"

/**
 * Play wav file to speaker
 *
 * @param wavFilePath
 *
 * @return  0: Success
 *          Other integers: Fail
 */
int play_wav(const char* wavFilePath) {
    char cmd[256];
    snprintf(cmd, sizeof(cmd), "aplay -Dhw:0,0 %s > /dev/null 2>&1", wavFilePath);
    print_logs(LL_INFO, true, "[%s] Play wav %s... [%s]\n", __FUNCTION__, wavFilePath, cmd);

    int ret = system(cmd);
    if (ret == 0) {
        print_logs(LL_SUCCESS, true, "[%s] Play wav succeeded.\n", __FUNCTION__);
    } else {
        print_logs(LL_ERROR, true, "[%s] Play wav failed.\n", __FUNCTION__);
    }
    return ret;
}

/**
 * Play wav thread method
 *
 * @param arg
 * @return
 */
void* play_wav_thread_method(void* arg) {
    const char* wavFilePath = (const char*) arg;
    play_wav(wavFilePath);
    pthread_exit(NULL);
}

/**
 * Play wav file to speaker with thread
 *
 * @param wavFilePath
 */
void play_wav_with_thread(const char* wavFilePath) {
    pthread_t thread;
    char* pathCopy = strdup(wavFilePath);
    pthread_create(&thread, NULL, play_wav_thread_method, pathCopy);
    pthread_detach(thread);
}

/**
 * Set volume percentage
 *
 * @param value
 *
 * @return  0: Success
 *          Other integers: Fail
 */
int set_volume_percentage(int value) {
    char cmd[256];
    snprintf(cmd, sizeof(cmd), "amixer set '%s' %d%%", AMIXER_ID_NAME, value);
    print_logs(LL_INFO, true, "[%s] Set volume percentage: %d%% [%s]\n", __FUNCTION__, value, cmd);

    int ret = system(cmd);
    if (ret == 0) {
        print_logs(LL_SUCCESS, true, "[%s] Set volume to %d%% succeeded.\n", __FUNCTION__, value);
    } else {
        print_logs(LL_ERROR, true, "[%s] Set volume to %d% failed.\n", __FUNCTION__, value);
    }
    return ret;
}

/**
 * Get volume
 *
 * @param value
 * @param percentage
 */
void get_volume(int* value, int* percentage) {
    char cmd[256];
    snprintf(cmd, sizeof(cmd), "amixer get '%s'", AMIXER_ID_NAME);
    FILE* file = popen(cmd, "r");
    if (!file) return;

    char line[256];
    while (fgets(line, sizeof(line), file)) {
        if (strstr(line, "Mono:")) {
            // Mono: value [percent %]
            sscanf(line, " Mono: %d [%d%%]", value, percentage);
            break;
        }
    }
    pclose(file);

    print_logs(LL_INFO, true, "[%s] Get current volume value: %d, percentage: %d\n", __FUNCTION__, *value, *percentage);
}

/**
 * Get volume percentage
 *
 * @return [int]
 */
int get_volume_percentage() {
    int value = -1;
    int percentage = -1;

    get_volume(&value, &percentage);
    return percentage;
}

/**
 * Get volume value
 *
 * @return [int]
 */
int get_volume_value() {
    int value = -1;
    int percentage = -1;

    get_volume(&value, &percentage);
    return value;
}