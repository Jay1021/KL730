//
// Created by meimei on 2025/12/30.
//

#include <string.h>
#include <sys/stat.h>

#include "include/voc_config_utils.h"

#include "../../msi_common/log/include/log.h"
#include "../../msi_common/include/video_display_voc_utils.h"

#include "iniparser/iniparser.h"

static char* configPath = NULL;
static dictionary* configDictionary = NULL;
static char searchStr[SEARCH_STRING_LENGTH] = {0};
static const char* tmp = NULL;

/**
 * Set voc config dictionary
 *
 * @param path
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_voc_config_dictionary(char* path) {
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "=====>   Set VOC Config Dictionary   <=====\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "Config path: %s\n", path);
    int ret = -1;

    if (path == NULL) {
        print_logs_and_name(LL_ERROR, __FILE__, __FUNCTION__, "Config path is NULL !!!\n");
        goto RETURN;
    }

    struct stat info;
    if (stat(path, &info) != 0) {
        print_logs_and_name(LL_ERROR, __FILE__, __FUNCTION__, "Config is not exist !!!\n");
        goto RETURN;
    }
    if (!(info.st_mode & S_IFREG)) {
        print_logs_and_name(LL_ERROR, __FILE__, __FUNCTION__, "Config is not a file !!!\n");
        goto RETURN;
    }

    configPath = strdup(path);
    configDictionary = iniparser_load(configPath);
    ret = 0;
    print_logs_and_name(LL_SUCCESS, __FILE__, __FUNCTION__,  "Set VOC config dictionary succeeded.\n");

    RETURN:
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "===========================================\n");
    return ret;
}

/**
 * Get VOC id
 *
 * @return [int]
 */
int get_voc_id() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", VOC_CONFIG_ROOT_KEY, VOC_CONFIG_KEY_ID);
    return iniparser_getint(configDictionary, searchStr, VOC_CONFIG_DEFAULT_ID);
}

/**
 * Get VOC format
 *
 * @return [char*]
 */
char* get_voc_format() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", VOC_CONFIG_ROOT_KEY, VOC_CONFIG_KEY_FORMAT);
    tmp = iniparser_getstring(configDictionary, searchStr, VOC_CONFIG_DEFAULT_FORMAT);
    return tmp ? strdup(tmp) : VOC_CONFIG_DEFAULT_FORMAT;
}

/**
 * Get VOC width
 *
 * @return [int]
 */
int get_voc_width() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", VOC_CONFIG_ROOT_KEY, VOC_CONFIG_KEY_WIDTH);
    return iniparser_getint(configDictionary, searchStr, VOC_CONFIG_DEFAULT_WIDTH);
}

/**
 * Get VOC height
 *
 * @return [int]
 */
int get_voc_height() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", VOC_CONFIG_ROOT_KEY, VOC_CONFIG_KEY_HEIGHT);
    return iniparser_getint(configDictionary, searchStr, VOC_CONFIG_DEFAULT_HEIGHT);
}

/**
 * Get VOC frame mode
 *
 * @return [int]
 */
int get_voc_frame_mode() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", VOC_CONFIG_ROOT_KEY, VOC_CONFIG_KEY_FRAME_MODE);
    return iniparser_getint(configDictionary, searchStr, VOC_CONFIG_DEFAULT_FRAME_MODE);
}

/**
 * Get VOC canvas width
 *
 * @return [int]
 */
int get_voc_canvas_width() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", VOC_CONFIG_ROOT_KEY, VOC_CONFIG_KEY_CANVAS_WIDTH);
    return iniparser_getint(configDictionary, searchStr, VOC_CONFIG_DEFAULT_CANVAS_WIDTH);
}

/**
 * Get VOC canvas height
 *
 * @return [int]
 */
int get_voc_canvas_height() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", VOC_CONFIG_ROOT_KEY, VOC_CONFIG_KEY_CANVAS_HEIGHT);
    return iniparser_getint(configDictionary, searchStr, VOC_CONFIG_DEFAULT_CANVAS_HEIGHT);
}

/**
 * Get VOC canvas background YUV
 *
 * @return [int*]
 */
int* get_voc_canvas_background_yuv() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", VOC_CONFIG_ROOT_KEY, VOC_CONFIG_KEY_CANVAS_BACKGROUND_YUV);
    tmp = iniparser_getstring(configDictionary, searchStr, VOC_CONFIG_DEFAULT_CANVAS_BACKGROUND_YUV);
    int* yuv = malloc(sizeof(int) * 3);
    sscanf(tmp, "%d,%d,%d", &yuv[0], &yuv[1], &yuv[2]);
    return yuv;
}

/**
 * Get PIP 1 enable
 *
 * @return [int]
 */
int get_pip_1_enable() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", PIP_1_CONFIG_ROOT_KEY, PIP_CONFIG_KEY_ENABLE);
    return iniparser_getint(configDictionary, searchStr, PIP_CONFIG_DEFAULT_ENABLE);
}

/**
 * Get PIP 1 format
 *
 * @return [char*]
 */
char* get_pip_1_format() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", PIP_1_CONFIG_ROOT_KEY, PIP_CONFIG_KEY_FORMAT);
    tmp = iniparser_getstring(configDictionary, searchStr, PIP_CONFIG_DEFAULT_FORMAT);
    return tmp ? strdup(tmp) : PIP_CONFIG_DEFAULT_FORMAT;
}

/**
 * Get PIP 1 width
 *
 * @return [int]
 */
int get_pip_1_width() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", PIP_1_CONFIG_ROOT_KEY, PIP_CONFIG_KEY_WIDTH);
    return iniparser_getint(configDictionary, searchStr, PIP_CONFIG_DEFAULT_WIDTH);
}

/**
 * Get PIP 1 height
 *
 * @return [int]
 */
int get_pip_1_height() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", PIP_1_CONFIG_ROOT_KEY, PIP_CONFIG_KEY_HEIGHT);
    return iniparser_getint(configDictionary, searchStr, PIP_CONFIG_DEFAULT_HEIGHT);
}

/**
 * Get PIP 1 start x
 *
 * @return [int]
 */
int get_pip_1_start_x() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", PIP_1_CONFIG_ROOT_KEY, PIP_CONFIG_KEY_START_X);
    return iniparser_getint(configDictionary, searchStr, PIP_CONFIG_DEFAULT_START_X);
}

/**
 * Get PIP 1 start y
 *
 * @return [int]
 */
int get_pip_1_start_y() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", PIP_1_CONFIG_ROOT_KEY, PIP_CONFIG_KEY_START_Y);
    return iniparser_getint(configDictionary, searchStr, PIP_CONFIG_DEFAULT_START_Y);
}

/**
 * Get PIP 2 enable
 *
 * @return [int]
 */
int get_pip_2_enable() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", PIP_2_CONFIG_ROOT_KEY, PIP_CONFIG_KEY_ENABLE);
    return iniparser_getint(configDictionary, searchStr, PIP_CONFIG_DEFAULT_ENABLE);
}

/**
 * Get PIP 2 format
 *
 * @return [char*]
 */
char* get_pip_2_format() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", PIP_2_CONFIG_ROOT_KEY, PIP_CONFIG_KEY_FORMAT);
    tmp = iniparser_getstring(configDictionary, searchStr, PIP_CONFIG_DEFAULT_FORMAT);
    return tmp ? strdup(tmp) : PIP_CONFIG_DEFAULT_FORMAT;
}

/**
 * Get PIP 2 width
 *
 * @return [int]
 */
int get_pip_2_width() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", PIP_2_CONFIG_ROOT_KEY, PIP_CONFIG_KEY_WIDTH);
    return iniparser_getint(configDictionary, searchStr, PIP_CONFIG_DEFAULT_WIDTH);
}

/**
 * Get PIP 2 height
 *
 * @return [int]
 */
int get_pip_2_height() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", PIP_2_CONFIG_ROOT_KEY, PIP_CONFIG_KEY_HEIGHT);
    return iniparser_getint(configDictionary, searchStr, PIP_CONFIG_DEFAULT_HEIGHT);
}

/**
 * Get PIP 2 start x
 *
 * @return [int]
 */
int get_pip_2_start_x() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", PIP_2_CONFIG_ROOT_KEY, PIP_CONFIG_KEY_START_X);
    return iniparser_getint(configDictionary, searchStr, PIP_CONFIG_DEFAULT_START_X);
}

/**
 * Get PIP 2 start y
 *
 * @return [int]
 */
int get_pip_2_start_y() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", PIP_2_CONFIG_ROOT_KEY, PIP_CONFIG_KEY_START_Y);
    return iniparser_getint(configDictionary, searchStr, PIP_CONFIG_DEFAULT_START_Y);
}

/**
 * Load VOC config
 *
 * @param vocInfo
 */
void load_voc_config(VOC_INFO_T* vocInfo) {
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "=====>          Load VOC Config          <=====\n");

    /** VOC **/
    vocInfo->id = get_voc_id();
    vocInfo->format = get_voc_format();
    vocInfo->width = get_voc_width();
    vocInfo->height = get_voc_height();
    vocInfo->frameMode = get_voc_frame_mode();
    vocInfo->canvasWidth = get_voc_canvas_width();
    vocInfo->canvasHeight = get_voc_canvas_height();
    int* canvasBackgroundYUV = get_voc_canvas_background_yuv();
    vocInfo->canvasBackgroundYUV[0] = canvasBackgroundYUV[0];
    vocInfo->canvasBackgroundYUV[1] = canvasBackgroundYUV[1];
    vocInfo->canvasBackgroundYUV[2] = canvasBackgroundYUV[2];
    free(canvasBackgroundYUV);

    /** PIP 1 **/
    vocInfo->pipInfo1.enable = get_pip_1_enable();
    vocInfo->pipInfo1.format = get_pip_1_format();
    vocInfo->pipInfo1.width = get_pip_1_width();
    vocInfo->pipInfo1.height = get_pip_1_height();
    vocInfo->pipInfo1.startX = get_pip_1_start_x();
    vocInfo->pipInfo1.startY = get_pip_1_start_y();

    /** PIP 2 **/
    vocInfo->pipInfo2.enable = get_pip_2_enable();
    vocInfo->pipInfo2.format = get_pip_2_format();
    vocInfo->pipInfo2.width = get_pip_2_width();
    vocInfo->pipInfo2.height = get_pip_2_height();
    vocInfo->pipInfo2.startX = get_pip_2_start_x();
    vocInfo->pipInfo2.startY = get_pip_2_start_y();

    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "[ VOC ]\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  ID: %d\n", vocInfo->id);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Format: %s\n", vocInfo->format);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Width: %d\n", vocInfo->width);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Height: %d\n", vocInfo->height);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Frame mode: %d\n", vocInfo->frameMode);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Canvas width: %d\n", vocInfo->canvasWidth);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Canvas height: %d\n", vocInfo->canvasHeight);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Canvas background YUV: %u, %u, %u\n", vocInfo->canvasBackgroundYUV[0], vocInfo->canvasBackgroundYUV[1], vocInfo->canvasBackgroundYUV[2]);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "[ PIP 1 ]\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Enable: %d\n", vocInfo->pipInfo1.enable);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Format: %s\n", vocInfo->pipInfo1.format);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Width: %d\n", vocInfo->pipInfo1.width);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Height: %d\n", vocInfo->pipInfo1.height);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Start X: %d\n", vocInfo->pipInfo1.startX);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Start Y: %d\n", vocInfo->pipInfo1.startY);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "[ PIP 2 ]\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Enable: %d\n", vocInfo->pipInfo2.enable);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Format: %s\n", vocInfo->pipInfo2.format);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Width: %d\n", vocInfo->pipInfo2.width);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Height: %d\n", vocInfo->pipInfo2.height);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Start X: %d\n", vocInfo->pipInfo2.startX);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Start Y: %d\n", vocInfo->pipInfo2.startY);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "===============================================\n");
}