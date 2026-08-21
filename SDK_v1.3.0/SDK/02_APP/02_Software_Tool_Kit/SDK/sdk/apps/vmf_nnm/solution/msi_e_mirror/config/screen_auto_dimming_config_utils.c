//
// Created by meimei on 2026/2/3.
//

#include <string.h>
#include <sys/stat.h>

#include "include/screen_auto_dimming_config_utils.h"

#include "../../msi_common/log/include/log.h"

#include "../../../../../vtcs_root_leipzig/include/iniparser/iniparser.h"

static char* configPath = NULL;
static dictionary* configDictionary = NULL;
static char searchStr[SEARCH_STRING_LENGTH] = {0};


/**
 * Set screen auto dimming config dictionary
 *
 * @param path
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_screen_auto_dimming_config_dictionary(char* path) {
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "=====>   Set Screen Auto Dimming Config Dictionary   <=====\n");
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
    print_logs_and_name(LL_SUCCESS, __FILE__, __FUNCTION__,  "Set screen auto dimming config dictionary succeeded.\n");

    RETURN:
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "===========================================\n");
    return ret;
}

/**
 * Get light sensor default value
 *
 * @param level
 *
 * @return [int]
 */
int get_light_sensor_default_value(const int level) {
    switch (level) {
        case 1: return SCREEN_AUTO_DIMMING_CONFIG_DEFAULT_LEVEL_1_LIGHT_SENSOR_VALUE;
        case 2: return SCREEN_AUTO_DIMMING_CONFIG_DEFAULT_LEVEL_2_LIGHT_SENSOR_VALUE;
        case 3: return SCREEN_AUTO_DIMMING_CONFIG_DEFAULT_LEVEL_3_LIGHT_SENSOR_VALUE;
        default: return SCREEN_AUTO_DIMMING_CONFIG_DEFAULT_LEVEL_4_LIGHT_SENSOR_VALUE;
    }
}

/**
 * Get light sensor value
 *
 * @param level
 *
 * @return [int]
 */
int get_light_sensor_value(const int level) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s_%d:%s", SCREEN_AUTO_DIMMING_CONFIG_ROOT_KEY, level, SCREEN_AUTO_DIMMING_CONFIG_KEY_LIGHT_SENSOR_VALUE);
    return iniparser_getint(configDictionary, searchStr, get_light_sensor_default_value(level));
}

/**
 * Get screen backlight default value
 *
 * @param level
 *
 * @return [int]
 */
int get_screen_backlight_default_value(const int level) {
    switch (level) {
        case 1: return SCREEN_AUTO_DIMMING_CONFIG_DEFAULT_LEVEL_1_SCREEN_BACKLIGHT_VALUE;
        case 2: return SCREEN_AUTO_DIMMING_CONFIG_DEFAULT_LEVEL_2_SCREEN_BACKLIGHT_VALUE;
        case 3: return SCREEN_AUTO_DIMMING_CONFIG_DEFAULT_LEVEL_3_SCREEN_BACKLIGHT_VALUE;
        default: return SCREEN_AUTO_DIMMING_CONFIG_DEFAULT_LEVEL_4_SCREEN_BACKLIGHT_VALUE;
    }
}

/**
 * Get screen backlight value
 *
 * @param level
 *
 * @return [int]
 */
int get_screen_backlight_value(const int level) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s_%d:%s", SCREEN_AUTO_DIMMING_CONFIG_ROOT_KEY, level, SCREEN_AUTO_DIMMING_CONFIG_KEY_SCREEN_BACKLIGHT_VALUE);
    return iniparser_getint(configDictionary, searchStr, get_screen_backlight_default_value(level));
}

/**
 * Load screen auto dimming config
 *
 * @param screenAutoDimmingConfigInfo
 */
void load_screen_auto_dimming_config(SCREEN_AUTO_DIMMING_CONFIG_INFO_T* screenAutoDimmingConfigInfo) {
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "=====>          Load Screen Auto Dimming Config          <=====\n");

    // check screen auto dimming config info
    if (screenAutoDimmingConfigInfo == NULL) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Screen auto dimming config info is NULL !!!\n");
        return;
    }

    for (int level = 1; level <= SCREEN_AUTO_DIMMING_LEVEL_NUM; level++) {
        screenAutoDimmingConfigInfo->levelConfig[level - 1].lightSensorValue = get_light_sensor_value(level);
        screenAutoDimmingConfigInfo->levelConfig[level - 1].screenBacklightValue = get_screen_backlight_value(level);
    }

    for (int level = 1; level <= SCREEN_AUTO_DIMMING_LEVEL_NUM; level++) {
        print_msi_logs(LL_INFO, __FILE__, __LINE__, "[ Level %d ] Light sensor value: %d. Screen backlight value: %d.\n",
            level, screenAutoDimmingConfigInfo->levelConfig[level - 1].lightSensorValue, screenAutoDimmingConfigInfo->levelConfig[level - 1].screenBacklightValue);
    }
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "===============================================================\n");
}