//
// Created by meimei on 2025/12/30.
//

#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "include/msi_e_mirror_config_utils.h"

#include "../../msi_common/log/include/log.h"
#include "../../msi_common/include/string_utils.h"

#include "../../../../../vtcs_root_leipzig/include/iniparser/iniparser.h"

static char* configPath = NULL;
static dictionary* configDictionary = NULL;
static char searchStr[SEARCH_STRING_LENGTH] = {0};
static const char* tmp = NULL;

/**
 * Set MSI e mirror config dictionary
 *
 * @param path
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_msi_e_mirror_config_dictionary(char* path) {
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "=====>   Set MSI E Mirror Config Dictionary   <=====\n");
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
    print_logs_and_name(LL_SUCCESS, __FILE__, __FUNCTION__,  "Set MSI E Mirror config dictionary succeeded.\n");

    RETURN:
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "====================================================\n");
    return ret;
}

/**
 * Save MSI E Mirror config
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int save_msi_e_mirror_config() {
    int ret = -1;
    if (configPath == NULL || configDictionary == NULL) goto RETURN;

    FILE* file = fopen(configPath, "w");
    iniparser_dump_ini(configDictionary, file);
    fclose(file);
    ret = 0;

    RETURN:
    return ret;
}

/**
 * Set value to MSI E Mirror config
 *
 * @param configKey
 * @param value
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_value_to_msi_e_mirror_config(char* configKey, char* value) {
    int ret = -1;
    if (configPath == NULL || configDictionary == NULL) goto RETURN;

    ret = iniparser_set(configDictionary, configKey, value);
    if (ret != 0) goto RETURN;

    ret = save_msi_e_mirror_config();

    RETURN:
    return ret;
}

/**
 * Get e mirror side
 *
 * @return [int]
 */
int get_msi_e_mirror_side_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", MSI_E_MIRROR_CONFIG_ROOT_KEY, MSI_E_MIRROR_CONFIG_KEY_E_MIRROR_SIDE);
    return iniparser_getint(configDictionary, searchStr, MSI_E_MIRROR_DEFAULT_E_MIRROR_SIDE);
}

/**
 * Set e mirror side
 *
 * @param side
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_msi_e_mirror_side_to_config(int side) {
    print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set MSI E Mirror side to %d\n", side);

    char* sideStr = int_to_str(side);
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", MSI_E_MIRROR_CONFIG_ROOT_KEY, MSI_E_MIRROR_CONFIG_KEY_E_MIRROR_SIDE);
    int ret = set_value_to_msi_e_mirror_config(searchStr, sideStr);
    if (ret == 0) print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set MSI E Mirror side succeeded.\n");
    else print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set MSI E Mirror side failed.\n");
    free(sideStr);

    return ret;
}

/**
 * Get e mirror verbose
 *
 * @return [int]
 */
int get_msi_e_mirror_verbose_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", MSI_E_MIRROR_CONFIG_ROOT_KEY, MSI_E_MIRROR_CONFIG_KEY_VERBOSE);
    return iniparser_getint(configDictionary, searchStr, MSI_E_MIRROR_DEFAULT_VERBOSE);
}

/**
 * Get e mirror warning sound path
 *
 * @return [char*]
 */
char* get_msi_e_mirror_warning_sound_path_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", MSI_E_MIRROR_CONFIG_ROOT_KEY, MSI_E_MIRROR_CONFIG_KEY_WARNING_SOUND);
    tmp = iniparser_getstring(configDictionary, searchStr, MSI_E_MIRROR_DEFAULT_WARNING_SOUND_PATH);
    return tmp ? strdup(tmp) : MSI_E_MIRROR_DEFAULT_WARNING_SOUND_PATH;
}

/**
 * Get e mirror setting test sound path
 *
 * @return [char*]
 */
char* get_msi_e_mirror_setting_test_sound_path_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", MSI_E_MIRROR_CONFIG_ROOT_KEY, MSI_E_MIRROR_CONFIG_KEY_SETTING_TEST_SOUND);
    tmp = iniparser_getstring(configDictionary, searchStr, MSI_E_MIRROR_DEFAULT_SETTING_TEST_SOUND_PATH);
    return tmp ? strdup(tmp) : MSI_E_MIRROR_DEFAULT_SETTING_TEST_SOUND_PATH;
}

/**
 * Get ACC off shutdown delay seconds
 *
 * @return [int]
 */
int get_msi_e_mirror_acc_off_shutdown_delay_sec_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", MSI_E_MIRROR_CONFIG_ROOT_KEY, MSI_E_MIRROR_CONFIG_KEY_ACC_OFF_SHUTDOWN_DELAY_SEC);
    return iniparser_getint(configDictionary, searchStr, MSI_E_MIRROR_DEFAULT_ACC_OFF_SHUTDOWN_DELAY_SEC);
}

/**
 * Set e mirror verbose
 *
 * @param verbose
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_msi_e_mirror_verbose_to_config(int verbose) {
    print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set MSI E Mirror verbose to %d\n", verbose);

    char* verboseStr = int_to_str(verbose);
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", MSI_E_MIRROR_CONFIG_ROOT_KEY, MSI_E_MIRROR_CONFIG_KEY_VERBOSE);
    int ret = set_value_to_msi_e_mirror_config(searchStr, verboseStr);
    if (ret == 0) print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set MSI E Mirror verbose succeeded.\n");
    else print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set MSI E Mirror verbose failed.\n");
    free(verboseStr);

    return ret;
}

/**
 * Get speaker enable
 *
 * @return [int]
 */
int get_speaker_enable_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", SPEAKER_CONFIG_ROOT_KEY, SPEAKER_CONFIG_KEY_ENABLE);
    return iniparser_getint(configDictionary, searchStr, SPEAKER_CONFIG_DEFAULT_ENABLE);
}

/**
 * Set speaker enable
 *
 * @param enable
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_speaker_enable_to_config(int enable) {
    print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set speaker enable to %d\n", enable);

    char* enableStr = int_to_str(enable);
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", SPEAKER_CONFIG_ROOT_KEY, SPEAKER_CONFIG_KEY_ENABLE);
    int ret = set_value_to_msi_e_mirror_config(searchStr, enableStr);
    if (ret == 0) print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set speaker enable succeeded.\n");
    else print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set speaker enable failed.\n");
    free(enableStr);

    return ret;
}

/**
 * Get speaker volume level
 *
 * @return [int]
 */
int get_speaker_volume_level_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", SPEAKER_CONFIG_ROOT_KEY, SPEAKER_CONFIG_KEY_VOLUME_LEVEL);
    return iniparser_getint(configDictionary, searchStr, SPEAKER_CONFIG_DEFAULT_VOLUME_LEVEL);
}

/**
 * Set speaker volume level
 *
 * @param volumeLevel
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_speaker_volume_level_to_config(int volumeLevel) {
    print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set speaker volume level to %d\n", volumeLevel);

    char* levelStr = int_to_str(volumeLevel);
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", SPEAKER_CONFIG_ROOT_KEY, SPEAKER_CONFIG_KEY_VOLUME_LEVEL);
    int ret = set_value_to_msi_e_mirror_config(searchStr, levelStr);
    if (ret == 0) print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set speaker volume level succeeded.\n");
    else print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set speaker volume level failed.\n");
    free(levelStr);

    return ret;
}

/**
 * Get screen auto dimming
 *
 * @return [int]
 */
int get_screen_auto_dimming_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", SCREEN_CONFIG_ROOT_KEY, SCREEN_CONFIG_KEY_AUTO_DIMMING);
    return iniparser_getint(configDictionary, searchStr, SCREEN_CONFIG_DEFAULT_AUTO_DIMMING);
}

/**
 * Set screen auto dimming
 *
 * @param enable
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_screen_auto_dimming_to_config(int enable) {
    print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set screen auto dimming to %d\n", enable);

    char* enableStr = int_to_str(enable);
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", SCREEN_CONFIG_ROOT_KEY, SCREEN_CONFIG_KEY_AUTO_DIMMING);
    int ret = set_value_to_msi_e_mirror_config(searchStr, enableStr);
    if (ret == 0) print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set screen auto dimming succeeded.\n");
    else print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set screen auto dimming failed.\n");
    free(enableStr);

    return ret;
}

/**
 * Get screen brightness level
 *
 * @return [int]
 */
int get_screen_brightness_level_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", SCREEN_CONFIG_ROOT_KEY, SCREEN_CONFIG_KEY_BRIGHTNESS_LEVEL);
    return iniparser_getint(configDictionary, searchStr, SCREEN_CONFIG_DEFAULT_BRIGHTNESS_LEVEL);
}

/**
 * Set screen brightness level
 *
 * @param brightnessLevel
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_screen_brightness_level_to_config(int brightnessLevel) {
    print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set screen brightness level to %d\n", brightnessLevel);

    char* levelStr = int_to_str(brightnessLevel);
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", SCREEN_CONFIG_ROOT_KEY, SCREEN_CONFIG_KEY_BRIGHTNESS_LEVEL);
    int ret = set_value_to_msi_e_mirror_config(searchStr, levelStr);
    if (ret == 0) print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set screen brightness level succeeded.\n");
    else print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set screen brightness level failed.\n");
    free(levelStr);

    return ret;
}

/**
 * Get sensor show info resize width
 *
 * @param sensorIndex
 *
 * @return [int]
 */
int get_sensor_show_info_resize_width_by_config(int sensorIndex) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s%d:%s", SENSOR_SHOW_CONFIG_ROOT_KEY, sensorIndex, SENSOR_SHOW_CONFIG_KEY_RESIZE_WIDTH);
    return iniparser_getint(configDictionary, searchStr, SENSOR_SHOW_CONFIG_DEFAULT_RESIZE_WIDTH);
}

/**
 * Get sensor show info resize height
 *
 * @param sensorIndex
 *
 * @return [int]
 */
int get_sensor_show_info_resize_height_by_config(int sensorIndex) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s%d:%s", SENSOR_SHOW_CONFIG_ROOT_KEY, sensorIndex, SENSOR_SHOW_CONFIG_KEY_RESIZE_HEIGHT);
    return iniparser_getint(configDictionary, searchStr, SENSOR_SHOW_CONFIG_DEFAULT_RESIZE_HEIGHT);
}

/**
 * Get sensor show info crop start x
 *
 * @param sensorIndex
 *
 * @return [int]
 */
int get_sensor_show_info_crop_start_x_by_config(int sensorIndex) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s%d:%s", SENSOR_SHOW_CONFIG_ROOT_KEY, sensorIndex, SENSOR_SHOW_CONFIG_KEY_CROP_START_X);
    return iniparser_getint(configDictionary, searchStr, SENSOR_SHOW_CONFIG_DEFAULT_CROP_START_X);
}

/**
 * Set sensor show info crop start x
 *
 * @param sensorIndex
 * @param cropStartX
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_sensor_show_info_crop_start_x_to_config(int sensorIndex, int cropStartX) {
    print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set sensor show info crop start x to %d\n", cropStartX);

    char* xStr = int_to_str(cropStartX);
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s%d:%s", SENSOR_SHOW_CONFIG_ROOT_KEY, sensorIndex, SENSOR_SHOW_CONFIG_KEY_CROP_START_X);
    int ret = set_value_to_msi_e_mirror_config(searchStr, xStr);
    if (ret == 0) print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set sensor show info crop start x succeeded.\n");
    else print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set sensor show info crop start x failed.\n");
    free(xStr);

    return ret;
}

/**
 * Get sensor show info crop start y
 *
 * @param sensorIndex
 *
 * @return [int]
 */
int get_sensor_show_info_crop_start_y_by_config(int sensorIndex) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s%d:%s", SENSOR_SHOW_CONFIG_ROOT_KEY, sensorIndex, SENSOR_SHOW_CONFIG_KEY_CROP_START_Y);
    return iniparser_getint(configDictionary, searchStr, SENSOR_SHOW_CONFIG_DEFAULT_CROP_START_Y);
}

/**
 * Set sensor show info crop start y
 *
 * @param sensorIndex
 * @param cropStartY
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_sensor_show_info_crop_start_y_to_config(int sensorIndex, int cropStartY) {
    print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set sensor show info crop start y to %d\n", cropStartY);

    char* yStr = int_to_str(cropStartY);
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s%d:%s", SENSOR_SHOW_CONFIG_ROOT_KEY, sensorIndex, SENSOR_SHOW_CONFIG_KEY_CROP_START_Y);
    int ret = set_value_to_msi_e_mirror_config(searchStr, yStr);
    if (ret == 0) print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set sensor show info crop start y succeeded.\n");
    else print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set sensor show info crop start y failed.\n");
    free(yStr);

    return ret;
}

/**
 * Get sensor show info crop width
 *
 * @param sensorIndex
 *
 * @return [int]
 */
int get_sensor_show_info_crop_width_by_config(int sensorIndex) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s%d:%s", SENSOR_SHOW_CONFIG_ROOT_KEY, sensorIndex, SENSOR_SHOW_CONFIG_KEY_CROP_WIDTH);
    return iniparser_getint(configDictionary, searchStr, SENSOR_SHOW_CONFIG_DEFAULT_CROP_WIDTH);
}

/**
 * Get sensor show info crop height
 *
 * @param sensorIndex
 *
 * @return [int]
 */
int get_sensor_show_info_crop_height_by_config(int sensorIndex) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s%d:%s", SENSOR_SHOW_CONFIG_ROOT_KEY, sensorIndex, SENSOR_SHOW_CONFIG_KEY_CROP_HEIGHT);
    return iniparser_getint(configDictionary, searchStr, SENSOR_SHOW_CONFIG_DEFAULT_CROP_HEIGHT);
}

/**
 * Get sensor show info show voc start x
 *
 * @param sensorIndex
 *
 * @return [int]
 */
int get_sensor_show_info_show_voc_start_x_by_config(int sensorIndex) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s%d:%s", SENSOR_SHOW_CONFIG_ROOT_KEY, sensorIndex, SENSOR_SHOW_CONFIG_KEY_SHOW_VOC_START_X);
    return iniparser_getint(configDictionary, searchStr, SENSOR_SHOW_CONFIG_DEFAULT_SHOW_VOC_START_X);
}

/**
 * Get sensor show info show voc start y
 *
 * @param sensorIndex
 *
 * @return [int]
 */
int get_sensor_show_info_show_voc_start_y_by_config(int sensorIndex) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s%d:%s", SENSOR_SHOW_CONFIG_ROOT_KEY, sensorIndex, SENSOR_SHOW_CONFIG_KEY_SHOW_VOC_START_Y);
    return iniparser_getint(configDictionary, searchStr, SENSOR_SHOW_CONFIG_DEFAULT_SHOW_VOC_START_Y);
}

/**
 * Get dividing line x
 *
 * @return [int]
 */
int get_dividing_line_x_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", DIVIDING_LINE_CONFIG_ROOT_KEY, DIVIDING_LINE_CONFIG_KEY_X);
    return iniparser_getint(configDictionary, searchStr, DIVIDING_LINE_CONFIG_DEFAULT_X);
}

/**
 * Get dividing line y
 *
 * @return [int]
 */
int get_dividing_line_y_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", DIVIDING_LINE_CONFIG_ROOT_KEY, DIVIDING_LINE_CONFIG_KEY_Y);
    return iniparser_getint(configDictionary, searchStr, DIVIDING_LINE_CONFIG_DEFAULT_Y);
}

/**
 * Get dividing line width
 *
 * @return [int]
 */
int get_dividing_line_width_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", DIVIDING_LINE_CONFIG_ROOT_KEY, DIVIDING_LINE_CONFIG_KEY_WIDTH);
    return iniparser_getint(configDictionary, searchStr, DIVIDING_LINE_CONFIG_DEFAULT_WIDTH);
}

/**
 * Get dividing line height
 *
 * @return [int]
 */
int get_dividing_line_height_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", DIVIDING_LINE_CONFIG_ROOT_KEY, DIVIDING_LINE_CONFIG_KEY_HEIGHT);
    return iniparser_getint(configDictionary, searchStr, DIVIDING_LINE_CONFIG_DEFAULT_HEIGHT);
}

/**
 * Get dividing line yuv color
 *
 * @return [int*]
 */
int* get_dividing_line_yuv_color_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", DIVIDING_LINE_CONFIG_ROOT_KEY, DIVIDING_LINE_CONFIG_KEY_YUV_COLOR);
    tmp = iniparser_getstring(configDictionary, searchStr, DIVIDING_LINE_CONFIG_DEFAULT_YUV_COLOR);
    int* yuv = malloc(sizeof(int) * 3);
    sscanf(tmp, "%d,%d,%d", &yuv[0], &yuv[1], &yuv[2]);
    return yuv;
}

/**
 * Get vehicle rear line x
 *
 * @return [int]
 */
int get_vehicle_rear_line_x_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", VEHICLE_REAR_LINE_CONFIG_ROOT_KEY, DISTANCE_LINE_CONFIG_KEY_X);
    return iniparser_getint(configDictionary, searchStr, DISTANCE_LINE_CONFIG_DEFAULT_X);
}

/**
 * Get vehicle rear line y
 *
 * @return [int]
 */
int get_vehicle_rear_line_y_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", VEHICLE_REAR_LINE_CONFIG_ROOT_KEY, DISTANCE_LINE_CONFIG_KEY_Y);
    return iniparser_getint(configDictionary, searchStr, DISTANCE_LINE_CONFIG_DEFAULT_Y);
}

/**
 * Set vehicle rear line y
 *
 * @param y
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_vehicle_rear_line_y_to_config(int y) {
    print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set vehicle rear line y to %d\n", y);

    char* yStr = int_to_str(y);
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", VEHICLE_REAR_LINE_CONFIG_ROOT_KEY, DISTANCE_LINE_CONFIG_KEY_Y);
    int ret = set_value_to_msi_e_mirror_config(searchStr, yStr);
    if (ret == 0) print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set vehicle rear line y succeeded.\n");
    else print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set vehicle rear line y failed.\n");
    free(yStr);

    return ret;
}

/**
 * Get vehicle rear line width
 *
 * @return [int]
 */
int get_vehicle_rear_line_width_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", VEHICLE_REAR_LINE_CONFIG_ROOT_KEY, DISTANCE_LINE_CONFIG_KEY_WIDTH);
    return iniparser_getint(configDictionary, searchStr, DISTANCE_LINE_CONFIG_DEFAULT_WIDTH);
}

/**
 * Get vehicle rear line height
 *
 * @return [int]
 */
int get_vehicle_rear_line_height_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", VEHICLE_REAR_LINE_CONFIG_ROOT_KEY, DISTANCE_LINE_CONFIG_KEY_HEIGHT);
    return iniparser_getint(configDictionary, searchStr, DISTANCE_LINE_CONFIG_DEFAULT_HEIGHT);
}

/**
 * Get vehicle rear line yuv color
 *
 * @return [int*]
 */
int* get_vehicle_rear_line_yuv_color_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", VEHICLE_REAR_LINE_CONFIG_ROOT_KEY, DISTANCE_LINE_CONFIG_KEY_YUV_COLOR);
    tmp = iniparser_getstring(configDictionary, searchStr, DISTANCE_LINE_CONFIG_DEFAULT_YUV_COLOR);
    int* yuv = malloc(sizeof(int) * 3);
    sscanf(tmp, "%d,%d,%d", &yuv[0], &yuv[1], &yuv[2]);
    return yuv;
}

/**
 * Get distance 10 meter line x
 *
 * @return [int]
 */
int get_distance_10_m_line_x_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", DISTANCE_LINE_10_M_CONFIG_ROOT_KEY, DISTANCE_LINE_CONFIG_KEY_X);
    return iniparser_getint(configDictionary, searchStr, DISTANCE_LINE_CONFIG_DEFAULT_X);
}

/**
 * Get distance 10 meter line y
 *
 * @return [int]
 */
int get_distance_10_m_line_y_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", DISTANCE_LINE_10_M_CONFIG_ROOT_KEY, DISTANCE_LINE_CONFIG_KEY_Y);
    return iniparser_getint(configDictionary, searchStr, DISTANCE_LINE_CONFIG_DEFAULT_Y);
}

/**
 * Set distance 10 meter line y
 *
 * @param y
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_distance_10_m_line_y_to_config(int y) {
    print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set distance 10m line y to %d\n", y);

    char* yStr = int_to_str(y);
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", DISTANCE_LINE_10_M_CONFIG_ROOT_KEY, DISTANCE_LINE_CONFIG_KEY_Y);
    int ret = set_value_to_msi_e_mirror_config(searchStr, yStr);
    if (ret == 0) print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set distance 10m line y succeeded.\n");
    else print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set distance 10m line y failed.\n");
    free(yStr);

    return ret;
}

/**
 * Get distance 10 meter line width
 *
 * @return [int]
 */
int get_distance_10_m_line_width_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", DISTANCE_LINE_10_M_CONFIG_ROOT_KEY, DISTANCE_LINE_CONFIG_KEY_WIDTH);
    return iniparser_getint(configDictionary, searchStr, DISTANCE_LINE_CONFIG_DEFAULT_WIDTH);
}

/**
 * Get distance 10 meter line height
 *
 * @return [int]
 */
int get_distance_10_m_line_height_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", DISTANCE_LINE_10_M_CONFIG_ROOT_KEY, DISTANCE_LINE_CONFIG_KEY_HEIGHT);
    return iniparser_getint(configDictionary, searchStr, DISTANCE_LINE_CONFIG_DEFAULT_HEIGHT);
}

/**
 * Get distance 10 meter line yuv color
 *
 * @return [int*]
 */
int* get_distance_10_m_line_yuv_color_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", DISTANCE_LINE_10_M_CONFIG_ROOT_KEY, DISTANCE_LINE_CONFIG_KEY_YUV_COLOR);
    tmp = iniparser_getstring(configDictionary, searchStr, DISTANCE_LINE_CONFIG_DEFAULT_YUV_COLOR);
    int* yuv = malloc(sizeof(int) * 3);
    sscanf(tmp, "%d,%d,%d", &yuv[0], &yuv[1], &yuv[2]);
    return yuv;
}

/**
 * Get distance 15 meter line x
 *
 * @return [int]
 */
int get_distance_15_m_line_x_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", DISTANCE_LINE_15_M_CONFIG_ROOT_KEY, DISTANCE_LINE_CONFIG_KEY_X);
    return iniparser_getint(configDictionary, searchStr, DISTANCE_LINE_CONFIG_DEFAULT_X);
}

/**
 * Get distance 15 meter line y
 *
 * @return [int]
 */
int get_distance_15_m_line_y_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", DISTANCE_LINE_15_M_CONFIG_ROOT_KEY, DISTANCE_LINE_CONFIG_KEY_Y);
    return iniparser_getint(configDictionary, searchStr, DISTANCE_LINE_CONFIG_DEFAULT_Y);
}

/**
 * Set distance 15 meter line y
 *
 * @param y
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_distance_15_m_line_y_to_config(int y) {
    print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set distance 15m line y to %d\n", y);

    char* yStr = int_to_str(y);
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", DISTANCE_LINE_15_M_CONFIG_ROOT_KEY, DISTANCE_LINE_CONFIG_KEY_Y);
    int ret = set_value_to_msi_e_mirror_config(searchStr, yStr);
    if (ret == 0) print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set distance 15m line y succeeded.\n");
    else print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set distance 15m line y failed.\n");
    free(yStr);

    return ret;
}

/**
 * Get distance 15 meter line width
 *
 * @return [int]
 */
int get_distance_15_m_line_width_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", DISTANCE_LINE_15_M_CONFIG_ROOT_KEY, DISTANCE_LINE_CONFIG_KEY_WIDTH);
    return iniparser_getint(configDictionary, searchStr, DISTANCE_LINE_CONFIG_DEFAULT_WIDTH);
}

/**
 * Get distance 15 meter line height
 *
 * @return [int]
 */
int get_distance_15_m_line_height_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", DISTANCE_LINE_15_M_CONFIG_ROOT_KEY, DISTANCE_LINE_CONFIG_KEY_HEIGHT);
    return iniparser_getint(configDictionary, searchStr, DISTANCE_LINE_CONFIG_DEFAULT_HEIGHT);
}

/**
 * Get distance 15 meter line yuv color
 *
 * @return [int*]
 */
int* get_distance_15_m_line_yuv_color_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", DISTANCE_LINE_15_M_CONFIG_ROOT_KEY, DISTANCE_LINE_CONFIG_KEY_YUV_COLOR);
    tmp = iniparser_getstring(configDictionary, searchStr, DISTANCE_LINE_CONFIG_DEFAULT_YUV_COLOR);
    int* yuv = malloc(sizeof(int) * 3);
    sscanf(tmp, "%d,%d,%d", &yuv[0], &yuv[1], &yuv[2]);
    return yuv;
}

/**
 * Get distance 20 meter line x
 *
 * @return [int]
 */
int get_distance_20_m_line_x_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", DISTANCE_LINE_20_M_CONFIG_ROOT_KEY, DISTANCE_LINE_CONFIG_KEY_X);
    return iniparser_getint(configDictionary, searchStr, DISTANCE_LINE_CONFIG_DEFAULT_X);
}

/**
 * Get distance 20 meter line y
 *
 * @return [int]
 */
int get_distance_20_m_line_y_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", DISTANCE_LINE_20_M_CONFIG_ROOT_KEY, DISTANCE_LINE_CONFIG_KEY_Y);
    return iniparser_getint(configDictionary, searchStr, DISTANCE_LINE_CONFIG_DEFAULT_Y);
}

/**
 * Set distance 20 meter line y
 *
 * @param y
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_distance_20_m_line_y_to_config(int y) {
    print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set distance 20m line y to %d\n", y);

    char* yStr = int_to_str(y);
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", DISTANCE_LINE_20_M_CONFIG_ROOT_KEY, DISTANCE_LINE_CONFIG_KEY_Y);
    int ret = set_value_to_msi_e_mirror_config(searchStr, yStr);
    if (ret == 0) print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set distance 20m line y succeeded.\n");
    else print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set distance 20m line y failed.\n");
    free(yStr);

    return ret;
}

/**
 * Get distance 20 meter line width
 *
 * @return [int]
 */
int get_distance_20_m_line_width_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", DISTANCE_LINE_20_M_CONFIG_ROOT_KEY, DISTANCE_LINE_CONFIG_KEY_WIDTH);
    return iniparser_getint(configDictionary, searchStr, DISTANCE_LINE_CONFIG_DEFAULT_WIDTH);
}

/**
 * Get distance 20 meter line height
 *
 * @return [int]
 */
int get_distance_20_m_line_height_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", DISTANCE_LINE_20_M_CONFIG_ROOT_KEY, DISTANCE_LINE_CONFIG_KEY_HEIGHT);
    return iniparser_getint(configDictionary, searchStr, DISTANCE_LINE_CONFIG_DEFAULT_HEIGHT);
}

/**
 * Get distance 20 meter line yuv color
 *
 * @return [int*]
 */
int* get_distance_20_m_line_yuv_color_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", DISTANCE_LINE_20_M_CONFIG_ROOT_KEY, DISTANCE_LINE_CONFIG_KEY_YUV_COLOR);
    tmp = iniparser_getstring(configDictionary, searchStr, DISTANCE_LINE_CONFIG_DEFAULT_YUV_COLOR);
    int* yuv = malloc(sizeof(int) * 3);
    sscanf(tmp, "%d,%d,%d", &yuv[0], &yuv[1], &yuv[2]);
    return yuv;
}


/**
 * Get record camera1 uid
 *
 * @return [char*]
 */
char* get_record_camera1_uid_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", RECORD_CONFIG_ROOT_KEY, RECORD_CONFIG_KEY_CAMERA1_UID);
    tmp = iniparser_getstring(configDictionary, searchStr, RECORD_CONFIG_DEFAULT_CAMERA1_UID);
    return tmp ? strdup(tmp) : RECORD_CONFIG_DEFAULT_CAMERA1_UID;
}

/**
 * Get record camera1 enable
 *
 * @return [int]
 */
int get_record_camera1_enable_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", RECORD_CONFIG_ROOT_KEY, RECORD_CONFIG_KEY_CAMERA1_ENABLE);
    return iniparser_getint(configDictionary, searchStr, RECORD_CONFIG_DEFAULT_CAMERA1_ENABLE);
}

/**
 * Get record camera2 uid
 *
 * @return [char*]
 */
char* get_record_camera2_uid_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", RECORD_CONFIG_ROOT_KEY, RECORD_CONFIG_KEY_CAMERA2_UID);
    tmp = iniparser_getstring(configDictionary, searchStr, RECORD_CONFIG_DEFAULT_CAMERA2_UID);
    return tmp ? strdup(tmp) : RECORD_CONFIG_DEFAULT_CAMERA2_UID;
}

/**
 * Get record camera2 enable
 *
 * @return [int]
 */
int get_record_camera2_enable_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", RECORD_CONFIG_ROOT_KEY, RECORD_CONFIG_KEY_CAMERA2_ENABLE);
    return iniparser_getint(configDictionary, searchStr, RECORD_CONFIG_DEFAULT_CAMERA2_ENABLE);
}

/**
 * Get record camera1 config path
 *
 * @return [char*]
 */
char* get_record_camera1_config_path_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", RECORD_CONFIG_ROOT_KEY, RECORD_CONFIG_KEY_CAMERA1_CONFIG_PATH);
    tmp = iniparser_getstring(configDictionary, searchStr, RECORD_CONFIG_DEFAULT_CAMERA1_CONFIG_PATH);
    return tmp ? strdup(tmp) : RECORD_CONFIG_DEFAULT_CAMERA1_CONFIG_PATH;
}

/**
 * Get record camera2 config path
 *
 * @return [char*]
 */
char* get_record_camera2_config_path_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", RECORD_CONFIG_ROOT_KEY, RECORD_CONFIG_KEY_CAMERA2_CONFIG_PATH);
    tmp = iniparser_getstring(configDictionary, searchStr, RECORD_CONFIG_DEFAULT_CAMERA2_CONFIG_PATH);
    return tmp ? strdup(tmp) : RECORD_CONFIG_DEFAULT_CAMERA2_CONFIG_PATH;
}


/**
 * Load MSI e mirror config
 *
 * @param msiEMirrorConfigInfo
 */
void load_msi_e_mirror_config(MSI_E_MIRROR_CONFIG_INFO_T* msiEMirrorConfigInfo) {
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "=====>          Load MSI E Mirror Config          <=====\n");

    /** MSI **/
    msiEMirrorConfigInfo->eMirrorSide = get_msi_e_mirror_side_by_config();
    msiEMirrorConfigInfo->verbose = get_msi_e_mirror_verbose_by_config();
    msiEMirrorConfigInfo->warningSoundPath = get_msi_e_mirror_warning_sound_path_by_config();
    msiEMirrorConfigInfo->settingTestSoundPath = get_msi_e_mirror_setting_test_sound_path_by_config();
    msiEMirrorConfigInfo->accOffShutdownDelaySec = get_msi_e_mirror_acc_off_shutdown_delay_sec_by_config();

    /** Speaker **/
    msiEMirrorConfigInfo->speakerEnable = get_speaker_enable_by_config();
    msiEMirrorConfigInfo->speakerVolumeLevel = get_speaker_volume_level_by_config();

    /** Screen **/
    msiEMirrorConfigInfo->screenAutoDimming = get_screen_auto_dimming_by_config();
    msiEMirrorConfigInfo->screenBrightnessLevel = get_screen_brightness_level_by_config();

    /** Sensor Show Info **/
    for (int sensorIndex = 0; sensorIndex < MAX_SENSOR_NUM; ++sensorIndex) {
        msiEMirrorConfigInfo->sensorShowInfo[sensorIndex].resizeWidth = get_sensor_show_info_resize_width_by_config(sensorIndex);
        msiEMirrorConfigInfo->sensorShowInfo[sensorIndex].resizeHeight = get_sensor_show_info_resize_height_by_config(sensorIndex);
        msiEMirrorConfigInfo->sensorShowInfo[sensorIndex].cropStartX = get_sensor_show_info_crop_start_x_by_config(sensorIndex);
        msiEMirrorConfigInfo->sensorShowInfo[sensorIndex].cropStartY = get_sensor_show_info_crop_start_y_by_config(sensorIndex);
        msiEMirrorConfigInfo->sensorShowInfo[sensorIndex].cropWidth = get_sensor_show_info_crop_width_by_config(sensorIndex);
        msiEMirrorConfigInfo->sensorShowInfo[sensorIndex].cropHeight = get_sensor_show_info_crop_height_by_config(sensorIndex);
        msiEMirrorConfigInfo->sensorShowInfo[sensorIndex].showVocStartX = get_sensor_show_info_show_voc_start_x_by_config(sensorIndex);
        msiEMirrorConfigInfo->sensorShowInfo[sensorIndex].showVocStartY = get_sensor_show_info_show_voc_start_y_by_config(sensorIndex);
    }

    /** Dividing Line **/
    msiEMirrorConfigInfo->dividingLine.x = get_dividing_line_x_by_config();
    msiEMirrorConfigInfo->dividingLine.y = get_dividing_line_y_by_config();
    msiEMirrorConfigInfo->dividingLine.width = get_dividing_line_width_by_config();
    msiEMirrorConfigInfo->dividingLine.height = get_dividing_line_height_by_config();
    int* dividingLineYUVColor = get_dividing_line_yuv_color_by_config();
    msiEMirrorConfigInfo->dividingLine.yuvColor[0] = dividingLineYUVColor[0];
    msiEMirrorConfigInfo->dividingLine.yuvColor[1] = dividingLineYUVColor[1];
    msiEMirrorConfigInfo->dividingLine.yuvColor[2] = dividingLineYUVColor[2];
    free(dividingLineYUVColor);

    /** Vehicle Rear Line **/
    msiEMirrorConfigInfo->vehicleRearLine.x = get_vehicle_rear_line_x_by_config();
    msiEMirrorConfigInfo->vehicleRearLine.y = get_vehicle_rear_line_y_by_config();
    msiEMirrorConfigInfo->vehicleRearLine.width = get_vehicle_rear_line_width_by_config();
    msiEMirrorConfigInfo->vehicleRearLine.height = get_vehicle_rear_line_height_by_config();
    int* vehicleRearLineYUVColor = get_vehicle_rear_line_yuv_color_by_config();
    msiEMirrorConfigInfo->vehicleRearLine.yuvColor[0] = vehicleRearLineYUVColor[0];
    msiEMirrorConfigInfo->vehicleRearLine.yuvColor[1] = vehicleRearLineYUVColor[1];
    msiEMirrorConfigInfo->vehicleRearLine.yuvColor[2] = vehicleRearLineYUVColor[2];
    free(vehicleRearLineYUVColor);

    /** Distance 10M Line **/
    msiEMirrorConfigInfo->distanceLine10m.x = get_distance_10_m_line_x_by_config();
    msiEMirrorConfigInfo->distanceLine10m.y = get_distance_10_m_line_y_by_config();
    msiEMirrorConfigInfo->distanceLine10m.width = get_distance_10_m_line_width_by_config();
    msiEMirrorConfigInfo->distanceLine10m.height = get_distance_10_m_line_height_by_config();
    int* distanceLine10mYUVColor = get_distance_10_m_line_yuv_color_by_config();
    msiEMirrorConfigInfo->distanceLine10m.yuvColor[0] = distanceLine10mYUVColor[0];
    msiEMirrorConfigInfo->distanceLine10m.yuvColor[1] = distanceLine10mYUVColor[1];
    msiEMirrorConfigInfo->distanceLine10m.yuvColor[2] = distanceLine10mYUVColor[2];
    free(distanceLine10mYUVColor);

    /** Distance 15M Line **/
    msiEMirrorConfigInfo->distanceLine15m.x = get_distance_15_m_line_x_by_config();
    msiEMirrorConfigInfo->distanceLine15m.y = get_distance_15_m_line_y_by_config();
    msiEMirrorConfigInfo->distanceLine15m.width = get_distance_15_m_line_width_by_config();
    msiEMirrorConfigInfo->distanceLine15m.height = get_distance_15_m_line_height_by_config();
    int* distanceLine15mYUVColor = get_distance_15_m_line_yuv_color_by_config();
    msiEMirrorConfigInfo->distanceLine15m.yuvColor[0] = distanceLine15mYUVColor[0];
    msiEMirrorConfigInfo->distanceLine15m.yuvColor[1] = distanceLine15mYUVColor[1];
    msiEMirrorConfigInfo->distanceLine15m.yuvColor[2] = distanceLine15mYUVColor[2];
    free(distanceLine15mYUVColor);

    /** Distance 20M Line **/
    msiEMirrorConfigInfo->distanceLine20m.x = get_distance_20_m_line_x_by_config();
    msiEMirrorConfigInfo->distanceLine20m.y = get_distance_20_m_line_y_by_config();
    msiEMirrorConfigInfo->distanceLine20m.width = get_distance_20_m_line_width_by_config();
    msiEMirrorConfigInfo->distanceLine20m.height = get_distance_20_m_line_height_by_config();
    int* distanceLine20mYUVColor = get_distance_20_m_line_yuv_color_by_config();
    msiEMirrorConfigInfo->distanceLine20m.yuvColor[0] = distanceLine20mYUVColor[0];
    msiEMirrorConfigInfo->distanceLine20m.yuvColor[1] = distanceLine20mYUVColor[1];
    msiEMirrorConfigInfo->distanceLine20m.yuvColor[2] = distanceLine20mYUVColor[2];
    free(distanceLine20mYUVColor);

    /** Record **/
    msiEMirrorConfigInfo->recordCamera[0].enable     = get_record_camera1_enable_by_config();
    msiEMirrorConfigInfo->recordCamera[0].uid        = get_record_camera1_uid_by_config();
    msiEMirrorConfigInfo->recordCamera[0].configPath = get_record_camera1_config_path_by_config();
    msiEMirrorConfigInfo->recordCamera[1].enable     = get_record_camera2_enable_by_config();
    msiEMirrorConfigInfo->recordCamera[1].uid        = get_record_camera2_uid_by_config();
    msiEMirrorConfigInfo->recordCamera[1].configPath = get_record_camera2_config_path_by_config();


    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "[ MSI E Mirror ]\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  E mirror size: %d\n", msiEMirrorConfigInfo->eMirrorSide);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Verbose: %d\n", msiEMirrorConfigInfo->verbose);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Warning sound path: %s\n", msiEMirrorConfigInfo->warningSoundPath);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Setting test sound path: %s\n", msiEMirrorConfigInfo->settingTestSoundPath);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  ACC off shutdown delay: %d sec\n", msiEMirrorConfigInfo->accOffShutdownDelaySec);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "[ Speaker ]\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Enable: %d\n", msiEMirrorConfigInfo->speakerEnable);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Volume level: %d\n", msiEMirrorConfigInfo->speakerVolumeLevel);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "[ Screen ]\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Auto dimming: %d\n", msiEMirrorConfigInfo->screenAutoDimming);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Brightness level: %d\n", msiEMirrorConfigInfo->screenBrightnessLevel);
    for (int sensorIndex = 0; sensorIndex < MAX_SENSOR_NUM; ++sensorIndex) {
        print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "\n");
        print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "[ Sensor %d show info ]\n", sensorIndex);
        print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Resize width: %d\n", msiEMirrorConfigInfo->sensorShowInfo[sensorIndex].resizeWidth);
        print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Resize height: %d\n", msiEMirrorConfigInfo->sensorShowInfo[sensorIndex].resizeHeight);
        print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Crop start X: %d\n", msiEMirrorConfigInfo->sensorShowInfo[sensorIndex].cropStartX);
        print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Crop start Y: %d\n", msiEMirrorConfigInfo->sensorShowInfo[sensorIndex].cropStartY);
        print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Crop width: %d\n", msiEMirrorConfigInfo->sensorShowInfo[sensorIndex].cropWidth);
        print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Crop height: %d\n", msiEMirrorConfigInfo->sensorShowInfo[sensorIndex].cropHeight);
        print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Show voc start X: %d\n", msiEMirrorConfigInfo->sensorShowInfo[sensorIndex].showVocStartX);
        print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Show voc start Y: %d\n", msiEMirrorConfigInfo->sensorShowInfo[sensorIndex].showVocStartY);
    }
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "[ Dividing Line ]\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  X: %d\n", msiEMirrorConfigInfo->dividingLine.x);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Y: %d\n", msiEMirrorConfigInfo->dividingLine.y);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Width: %d\n", msiEMirrorConfigInfo->dividingLine.width);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Height: %d\n", msiEMirrorConfigInfo->dividingLine.height);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  YUV color: %u, %u, %u\n", msiEMirrorConfigInfo->dividingLine.yuvColor[0], msiEMirrorConfigInfo->dividingLine.yuvColor[1], msiEMirrorConfigInfo->dividingLine.yuvColor[2]);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "[ Distance 10M Line ]\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  X: %d\n", msiEMirrorConfigInfo->distanceLine10m.x);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Y: %d\n", msiEMirrorConfigInfo->distanceLine10m.y);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Width: %d\n", msiEMirrorConfigInfo->distanceLine10m.width);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Height: %d\n", msiEMirrorConfigInfo->distanceLine10m.height);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  YUV color: %u, %u, %u\n", msiEMirrorConfigInfo->distanceLine10m.yuvColor[0], msiEMirrorConfigInfo->distanceLine10m.yuvColor[1], msiEMirrorConfigInfo->distanceLine10m.yuvColor[2]);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "[ Distance 15M Line ]\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  X: %d\n", msiEMirrorConfigInfo->distanceLine15m.x);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Y: %d\n", msiEMirrorConfigInfo->distanceLine15m.y);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Width: %d\n", msiEMirrorConfigInfo->distanceLine15m.width);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Height: %d\n", msiEMirrorConfigInfo->distanceLine15m.height);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  YUV color: %u, %u, %u\n", msiEMirrorConfigInfo->distanceLine15m.yuvColor[0], msiEMirrorConfigInfo->distanceLine15m.yuvColor[1], msiEMirrorConfigInfo->distanceLine15m.yuvColor[2]);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "[ Distance 20M Line ]\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  X: %d\n", msiEMirrorConfigInfo->distanceLine20m.x);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Y: %d\n", msiEMirrorConfigInfo->distanceLine20m.y);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Width: %d\n", msiEMirrorConfigInfo->distanceLine20m.width);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Height: %d\n", msiEMirrorConfigInfo->distanceLine20m.height);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  YUV color: %u, %u, %u\n", msiEMirrorConfigInfo->distanceLine20m.yuvColor[0], msiEMirrorConfigInfo->distanceLine20m.yuvColor[1], msiEMirrorConfigInfo->distanceLine20m.yuvColor[2]);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "[ Record ]\n");
    for (int i = 0; i < 2; i++) {
        print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Camera %d enable: %d\n",      i + 1, msiEMirrorConfigInfo->recordCamera[i].enable);
        print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Camera %d uid: %s\n",         i + 1, msiEMirrorConfigInfo->recordCamera[i].uid);
        print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Camera %d config path: %s\n", i + 1, msiEMirrorConfigInfo->recordCamera[i].configPath);
    }
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "========================================================\n");
}



/***********************************************************************************************/
/**                                         Unit Test                                         **/
/***********************************************************************************************/
/**
 * MSI E Mirror config utils unit test
 */
void msi_e_mirror_config_utils_unit_test() {
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "=====>          [Unit Test] MSI E Mirror Config Utils          <=====\n");
    int getRet = -1;
    int setRet = -1;
    int intGetTestValue = -1;
    int intSetTestValue = -2;

    // e mirror side
    getRet = (get_msi_e_mirror_side_by_config() == intGetTestValue) ? 0 : -1;
    setRet = set_msi_e_mirror_side_to_config(intSetTestValue) | ((get_msi_e_mirror_side_by_config() == intSetTestValue) ? 0 : -1);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "[MSI E Mirror Side] \t\tGet: %s, \tSet: %s\n", (getRet == 0) ? "Success" : "Fail", (setRet == 0) ? "Success" : "Fail");

    // e mirror verbose
    getRet = (get_msi_e_mirror_verbose_by_config() == intGetTestValue) ? 0 : -1;
    setRet = set_msi_e_mirror_verbose_to_config(intSetTestValue) | ((get_msi_e_mirror_verbose_by_config() == intSetTestValue) ? 0 : -1);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "[MSI E Mirror Verbose] \t\tGet: %s, \tSet: %s\n", (getRet == 0) ? "Success" : "Fail", (setRet == 0) ? "Success" : "Fail");

    // speaker enable
    getRet = (get_speaker_enable_by_config() == intGetTestValue) ? 0 : -1;
    setRet = set_speaker_enable_to_config(intSetTestValue) | ((get_speaker_enable_by_config() == intSetTestValue) ? 0 : -1);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "[Speaker Enable] \t\tGet: %s, \tSet: %s\n", (getRet == 0) ? "Success" : "Fail", (setRet == 0) ? "Success" : "Fail");

    // speaker volume level
    getRet = (get_speaker_volume_level_by_config() == intGetTestValue) ? 0 : -1;
    setRet = set_speaker_volume_level_to_config(intSetTestValue) | ((get_speaker_volume_level_by_config() == intSetTestValue) ? 0 : -1);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "[Speaker Volume Level] \t\tGet: %s, \tSet: %s\n", (getRet == 0) ? "Success" : "Fail", (setRet == 0) ? "Success" : "Fail");

    // screen auto dimming
    getRet = (get_screen_auto_dimming_by_config() == intGetTestValue) ? 0 : -1;
    setRet = set_screen_auto_dimming_to_config(intSetTestValue) | ((get_screen_auto_dimming_by_config() == intSetTestValue) ? 0 : -1);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "[Screen Auto Dimming] \t\tGet: %s, \tSet: %s\n", (getRet == 0) ? "Success" : "Fail", (setRet == 0) ? "Success" : "Fail");

    // screen brightness level
    getRet = (get_screen_brightness_level_by_config() == intGetTestValue) ? 0 : -1;
    setRet = set_screen_brightness_level_to_config(intSetTestValue) | ((get_screen_brightness_level_by_config() == intSetTestValue) ? 0 : -1);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "[Screen Brightness Level] \tGet: %s, \tSet: %s\n", (getRet == 0) ? "Success" : "Fail", (setRet == 0) ? "Success" : "Fail");

    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "=====================================================================\n");
}