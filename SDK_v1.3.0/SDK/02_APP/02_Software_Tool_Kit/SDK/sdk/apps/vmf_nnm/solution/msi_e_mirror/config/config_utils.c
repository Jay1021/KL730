//
// Created by meimei on 2025/12/30.
//

#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "include/config_utils.h"

#include "../../msi_common/log/include/log.h"

#include "../../../../../vtcs_root_leipzig/include/iniparser/iniparser.h"

static char* configPath = NULL;
static dictionary* configDictionary = NULL;
static char searchStr[SEARCH_STRING_LENGTH] = {0};
static const char* tmp = NULL;

/**
 * Set config dictionary
 *
 * @param path
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_config_dictionary(char* path) {
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "=====>   Set Config Dictionary   <=====\n");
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
    print_logs_and_name(LL_SUCCESS, __FILE__, __FUNCTION__,  "Set config dictionary succeeded.\n");

    RETURN:
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "=======================================\n");
    return ret;
}

/**
 * Get msi e mirror config path
 *
 * @return [char*]
 */
char* get_msi_e_mirror_config_path() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", CONFIG_ROOT_KEY, CONFIG_KEY_MSI_E_MIRROR_CONFIG_PATH);
    tmp = iniparser_getstring(configDictionary, searchStr, NULL);
    return tmp ? strdup(tmp) : NULL;
}

/**
 * Get msi e mirror image config path
 *
 * @return [char*]
 */
char* get_msi_e_mirror_image_config_path() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", CONFIG_ROOT_KEY, CONFIG_KEY_MSI_E_MIRROR_IMAGE_CONFIG_PATH);
    tmp = iniparser_getstring(configDictionary, searchStr, NULL);
    return tmp ? strdup(tmp) : NULL;
}

/**
 * Get sensor config path
 *
 * @return [char*]
 */
char* get_msi_sensor_config_path() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", CONFIG_ROOT_KEY, CONFIG_KEY_SENSOR_CONFIG_PATH);
    tmp = iniparser_getstring(configDictionary, searchStr, NULL);
    return tmp ? strdup(tmp) : NULL;
}


/**
 * Get model config path
 *
 * @return [char*]
 */
char* get_msi_model_config_path() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", CONFIG_ROOT_KEY, CONFIG_KEY_MODEL_CONFIG_PATH);
    tmp = iniparser_getstring(configDictionary, searchStr, NULL);
    return tmp ? strdup(tmp) : NULL;
}

/**
 * Get VOC config path
 *
 * @return [char*]
 */
char* get_msi_voc_config_path() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", CONFIG_ROOT_KEY, CONFIG_KEY_VOC_CONFIG_PATH);
    tmp = iniparser_getstring(configDictionary, searchStr, NULL);
    return tmp ? strdup(tmp) : NULL;
}

/**
 * Get warning area config path
 *
 * @return [char*]
 */
char* get_msi_warning_area_config_path() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", CONFIG_ROOT_KEY, CONFIG_KEY_WARNING_AREA_CONFIG_PATH);
    tmp = iniparser_getstring(configDictionary, searchStr, NULL);
    return tmp ? strdup(tmp) : NULL;
}

/**
 * Get warning icon config path
 *
 * @return [char*]
 */
char* get_msi_warning_icon_config_path() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", CONFIG_ROOT_KEY, CONFIG_KEY_WARNING_ICON_CONFIG_PATH);
    tmp = iniparser_getstring(configDictionary, searchStr, NULL);
    return tmp ? strdup(tmp) : NULL;
}

/**
 * Get settings icon config path
 *
 * @return [char*]
 */
char* get_msi_settings_icon_config_path() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", CONFIG_ROOT_KEY, CONFIG_KEY_SETTINGS_ICON_CONFIG_PATH);
    tmp = iniparser_getstring(configDictionary, searchStr, NULL);
    return tmp ? strdup(tmp) : NULL;
}

/**
 * Get number text image config path
 *
 * @return [char*]
 */
char* get_number_text_image_config_path() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", CONFIG_ROOT_KEY, CONFIG_KEY_NUMBER_TEXT_IMAGE_CONFIG_PATH);
    tmp = iniparser_getstring(configDictionary, searchStr, NULL);
    return tmp ? strdup(tmp) : NULL;
}

/**
 * Get screen auto dimming config path
 *
 * @return [char*]
 */
char* get_screen_auto_dimming_config_path() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", CONFIG_ROOT_KEY, CONFIG_KEY_SCREEN_AUTO_DIMMING_CONFIG_PATH);
    tmp = iniparser_getstring(configDictionary, searchStr, NULL);
    return tmp ? strdup(tmp) : NULL;
}

/**
 * Get shutdown icon config path
 *
 * @return [char*]
 */
char* get_shutdown_icon_config_path() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", CONFIG_ROOT_KEY, CONFIG_KEY_SHUTDOWN_ICON_CONFIG_PATH);
    tmp = iniparser_getstring(configDictionary, searchStr, NULL);
    return tmp ? strdup(tmp) : NULL;
}