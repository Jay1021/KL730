//
// Created by meimei on 2025/12/31.
//

#include <string.h>
#include <sys/stat.h>

#include "include/warning_area_config_utils.h"

#include "../../msi_common/log/include/log.h"
#include "../../msi_common/include/string_utils.h"
#include "../../msi_common/include/bgra8888_utils.h"

#include "iniparser/iniparser.h"
#include "mem_broker.h"

/****************************************************/
/**           Warning Area Level [String]          **/
/****************************************************/
const char* WARNING_AREA_LEVEL_STRING[] = {
        "NONE",
        "CAUTION",
        "DANGER"
};

/**
 * Warning area level to string
 *
 * @param level
 *
 * @return [const char*]
 */
const char* warning_area_level_to_string(WARNING_AREA_LEVEL level) {
    if (level >= sizeof(WARNING_AREA_LEVEL_STRING) / sizeof(char*)) {
        return "UNKNOWN_WARNING_AREA_LEVEL";
    }
    return WARNING_AREA_LEVEL_STRING[level];
}


/****************************************************/
/**      Warning Area Point Icon Type [String]     **/
/****************************************************/
const char* WARNING_AREA_POINT_ICON_TYPE_STRING[] = {
        "CAUTION_POINT",
        "CAUTION_POINT_SET",
        "DANGER_POINT",
        "DANGER_POINT_SET"
};

/**
 * Warning area point icon type to string
 *
 * @param type
 *
 * @return [const char*]
 */
const char* warning_area_point_icon_type_to_string(WARNING_AREA_ICON_TYPE type) {
    if (type >= sizeof(WARNING_AREA_POINT_ICON_TYPE_STRING) / sizeof(char*)) {
        return "UNKNOWN_WARNING_AREA_POINT_ICON_TYPE";
    }
    return WARNING_AREA_POINT_ICON_TYPE_STRING[type];
}


static char* configPath = NULL;
static dictionary* configDictionary = NULL;
static char searchStr[SEARCH_STRING_LENGTH] = {0};
static const char* tmp = NULL;

/**
 * Set warning area config dictionary
 *
 * @param path
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_warning_area_config_dictionary(char* path) {
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "=====>   Set Warning Area Config Dictionary   <=====\n");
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
    print_logs_and_name(LL_SUCCESS, __FILE__, __FUNCTION__,  "Set Warning Area config dictionary succeeded.\n");

    RETURN:
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "====================================================\n");
    return ret;
}

/**
 * Save warning area config
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int save_warning_area_config() {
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
 * Set value to warning area config
 *
 * @param configKey
 * @param value
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_value_to_warning_area_config(char* configKey, char* value) {
    int ret = -1;
    if (configPath == NULL || configDictionary == NULL) goto RETURN;

    ret = iniparser_set(configDictionary, configKey, value);
    if (ret != 0) goto RETURN;

    ret = save_warning_area_config();

    RETURN:
    return ret;
}

/**
 * Get warning area icon path
 *
 * @return [char*]
 */
char* get_warning_area_icon_dir_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s", WARNING_AREA_CONFIG_KEY_ICON_DIR);
    tmp = iniparser_getstring(configDictionary, searchStr, NULL);
    return tmp ? strdup(tmp) : NULL;
}

/**
 * Get warning area enable
 *
 * @return [int]
 */
int get_warning_area_enable_by_config(WARNING_AREA_LEVEL level) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s",
             (level == WARNING_AREA_LEVEL_CAUTION) ? WARNING_AREA_CAUTION_CONFIG_ROOT_KEY : WARNING_AREA_DANGER_CONFIG_ROOT_KEY,
             WARNING_AREA_CONFIG_KEY_ENABLE);
    return iniparser_getint(configDictionary, searchStr, WARNING_AREA_CONFIG_DEFAULT_ENABLE);
}

/**
 * Get warning area caution line width
 *
 * @return [int]
 */
int get_warning_area_line_width_by_config(WARNING_AREA_LEVEL level) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s",
             (level == WARNING_AREA_LEVEL_CAUTION) ? WARNING_AREA_CAUTION_CONFIG_ROOT_KEY : WARNING_AREA_DANGER_CONFIG_ROOT_KEY,
             WARNING_AREA_CONFIG_KEY_LINE_WIDTH);
    return iniparser_getint(configDictionary, searchStr, WARNING_AREA_CONFIG_DEFAULT_LINE_WIDTH);
}

/**
 * Get warning area caution line bgra color
 *
 * @return [int*]
 */
int* get_warning_area_line_bgra_color_by_config(WARNING_AREA_LEVEL level) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s",
             (level == WARNING_AREA_LEVEL_CAUTION) ? WARNING_AREA_CAUTION_CONFIG_ROOT_KEY : WARNING_AREA_DANGER_CONFIG_ROOT_KEY,
             WARNING_AREA_CONFIG_KEY_LINE_BGRA_COLOR);
    tmp = iniparser_getstring(configDictionary, searchStr, WARNING_AREA_CONFIG_DEFAULT_LINE_BGRA_COLOR);
    int* yuv = malloc(sizeof(int) * 4);
    sscanf(tmp, "%d,%d,%d,%d", &yuv[0], &yuv[1], &yuv[2], &yuv[3]);
    return yuv;
}

/**
 * Get warning area caution line yuv color
 *
 * @return [int*]
 */
int* get_warning_area_line_yuv_color_by_config(WARNING_AREA_LEVEL level) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s",
             (level == WARNING_AREA_LEVEL_CAUTION) ? WARNING_AREA_CAUTION_CONFIG_ROOT_KEY : WARNING_AREA_DANGER_CONFIG_ROOT_KEY,
             WARNING_AREA_CONFIG_KEY_LINE_YUV_COLOR);
    tmp = iniparser_getstring(configDictionary, searchStr, WARNING_AREA_CONFIG_DEFAULT_LINE_YUV_COLOR);
    int* yuv = malloc(sizeof(int) * 3);
    sscanf(tmp, "%d,%d,%d", &yuv[0], &yuv[1], &yuv[2]);
    return yuv;
}


/**
 * Get warning area caution point x
 *
 * @param pointIndex
 *
 * @return [int]
 */
int get_warning_area_point_x_by_config(WARNING_AREA_LEVEL level, int pointIndex) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s%d:%s",
             (level == WARNING_AREA_LEVEL_CAUTION) ? WARNING_AREA_CAUTION_POINT_CONFIG_ROOT_KEY : WARNING_AREA_DANGER_POINT_CONFIG_ROOT_KEY,
             pointIndex, WARNING_AREA_CONFIG_KEY_POINT_X);
    return iniparser_getint(configDictionary, searchStr, WARNING_AREA_POINT_CONFIG_DEFAULT_X);
}

/**
 * Set warning area caution point x
 *
 * @param x
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_warning_area_point_x_to_config(WARNING_AREA_LEVEL level, int pointIndex, int x) {
    print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set warning area caution point %d x to %d\n", pointIndex, x);

    char* xStr = int_to_str(x);
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s%d:%s",
             (level == WARNING_AREA_LEVEL_CAUTION) ? WARNING_AREA_CAUTION_POINT_CONFIG_ROOT_KEY : WARNING_AREA_DANGER_POINT_CONFIG_ROOT_KEY,
             pointIndex, WARNING_AREA_CONFIG_KEY_POINT_X);
    int ret = set_value_to_warning_area_config(searchStr, xStr);
    if (ret == 0) print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set warning area caution point %d x succeeded.\n", pointIndex);
    else print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set warning area caution point %d x failed.\n", pointIndex);
    free(xStr);

    return ret;
}

/**
 * Get warning area caution point y
 *
 * @param pointIndex
 *
 * @return [int]
 */
int get_warning_area_point_y_by_config(WARNING_AREA_LEVEL level, int pointIndex) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s%d:%s",
             (level == WARNING_AREA_LEVEL_CAUTION) ? WARNING_AREA_CAUTION_POINT_CONFIG_ROOT_KEY : WARNING_AREA_DANGER_POINT_CONFIG_ROOT_KEY,
             pointIndex, WARNING_AREA_CONFIG_KEY_POINT_Y);
    return iniparser_getint(configDictionary, searchStr, WARNING_AREA_POINT_CONFIG_DEFAULT_Y);
}

/**
 * Set warning area caution point y
 *
 * @param y
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_warning_area_point_y_to_config(WARNING_AREA_LEVEL level, int pointIndex, int y) {
    print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set warning area caution point %d y to %d\n", pointIndex, y);

    char* yStr = int_to_str(y);
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s%d:%s",
             (level == WARNING_AREA_LEVEL_CAUTION) ? WARNING_AREA_CAUTION_POINT_CONFIG_ROOT_KEY : WARNING_AREA_DANGER_POINT_CONFIG_ROOT_KEY,
             pointIndex, WARNING_AREA_CONFIG_KEY_POINT_Y);
    int ret = set_value_to_warning_area_config(searchStr, yStr);
    if (ret == 0) print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set warning area caution point %d y succeeded.\n", pointIndex);
    else print_logs_and_name(LL_DEBUG, __FILE__, __FUNCTION__, "Set warning area caution point %d y failed.\n", pointIndex);
    free(yStr);

    return ret;
}

/**
 * Get warning area caution point icon name
 *
 * @return [char*]
 */
char* get_warning_area_point_icon_name_by_config(WARNING_AREA_LEVEL level) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s",
             (level == WARNING_AREA_LEVEL_CAUTION) ? WARNING_AREA_CAUTION_POINT_ICON_CONFIG_ROOT_KEY : WARNING_AREA_DANGER_POINT_ICON_CONFIG_ROOT_KEY,
             WARNING_AREA_POINT_ICON_CONFIG_KEY_NAME);
    tmp = iniparser_getstring(configDictionary, searchStr, NULL);
    return tmp ? strdup(tmp) : NULL;
}

/**
 * Get warning area caution point icon width
 *
 * @return [int]
 */
int get_warning_area_point_icon_width_by_config(WARNING_AREA_LEVEL level) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s",
             (level == WARNING_AREA_LEVEL_CAUTION) ? WARNING_AREA_CAUTION_POINT_ICON_CONFIG_ROOT_KEY : WARNING_AREA_DANGER_POINT_ICON_CONFIG_ROOT_KEY,
             WARNING_AREA_POINT_ICON_CONFIG_KEY_WIDTH);
    return iniparser_getint(configDictionary, searchStr, WARNING_AREA_POINT_CONFIG_DEFAULT_WIDTH);
}

/**
 * Get warning area caution point icon height
 *
 * @return [int]
 */
int get_warning_area_point_icon_height_by_config(WARNING_AREA_LEVEL level) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s",
             (level == WARNING_AREA_LEVEL_CAUTION) ? WARNING_AREA_CAUTION_POINT_ICON_CONFIG_ROOT_KEY : WARNING_AREA_DANGER_POINT_ICON_CONFIG_ROOT_KEY,
             WARNING_AREA_POINT_ICON_CONFIG_KEY_HEIGHT);
    return iniparser_getint(configDictionary, searchStr, WARNING_AREA_POINT_CONFIG_DEFAULT_HEIGHT);
}

/**
 * Get warning area caution point set icon name
 *
 * @return [char*]
 */
char* get_warning_area_point_set_icon_name_by_config(WARNING_AREA_LEVEL level) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s",
             (level == WARNING_AREA_LEVEL_CAUTION) ? WARNING_AREA_CAUTION_POINT_SET_ICON_CONFIG_ROOT_KEY : WARNING_AREA_DANGER_POINT_SET_ICON_CONFIG_ROOT_KEY,
             WARNING_AREA_POINT_ICON_CONFIG_KEY_NAME);
    tmp = iniparser_getstring(configDictionary, searchStr, NULL);
    return tmp ? strdup(tmp) : NULL;
}

/**
 * Get warning area caution point set icon width
 *
 * @return [int]
 */
int get_warning_area_point_set_icon_width_by_config(WARNING_AREA_LEVEL level) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s",
             (level == WARNING_AREA_LEVEL_CAUTION) ? WARNING_AREA_CAUTION_POINT_SET_ICON_CONFIG_ROOT_KEY : WARNING_AREA_DANGER_POINT_SET_ICON_CONFIG_ROOT_KEY,
             WARNING_AREA_POINT_ICON_CONFIG_KEY_WIDTH);
    return iniparser_getint(configDictionary, searchStr, WARNING_AREA_POINT_CONFIG_DEFAULT_WIDTH);
}

/**
 * Get warning area caution point set icon height
 *
 * @return [int]
 */
int get_warning_area_point_set_icon_height_by_config(WARNING_AREA_LEVEL level) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s",
             (level == WARNING_AREA_LEVEL_CAUTION) ? WARNING_AREA_CAUTION_POINT_SET_ICON_CONFIG_ROOT_KEY : WARNING_AREA_DANGER_POINT_SET_ICON_CONFIG_ROOT_KEY,
             WARNING_AREA_POINT_ICON_CONFIG_KEY_HEIGHT);
    return iniparser_getint(configDictionary, searchStr, WARNING_AREA_POINT_CONFIG_DEFAULT_HEIGHT);
}


/**
 * Load warning area config
 *
 * @param warningAreaConfig
 */
void load_warning_area_config(WARNING_AREA_CONFIG_INFO_T warningAreaConfig[]) {
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "=====>          Load Warning Area Config          <=====\n");

    /** Icon Path **/
    char* iconDir = get_warning_area_icon_dir_by_config();
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "Icon dir: %s\n", iconDir);

    /** Caution **/
    warningAreaConfig[0].level = WARNING_AREA_LEVEL_CAUTION;
    warningAreaConfig[0].enable = get_warning_area_enable_by_config(WARNING_AREA_LEVEL_CAUTION);
    warningAreaConfig[0].lineWidth = get_warning_area_line_width_by_config(WARNING_AREA_LEVEL_CAUTION);
    int* cautionLineBGRAColor = get_warning_area_line_bgra_color_by_config(WARNING_AREA_LEVEL_CAUTION);
    warningAreaConfig[0].lineBRAGColor[0] = cautionLineBGRAColor[0];
    warningAreaConfig[0].lineBRAGColor[1] = cautionLineBGRAColor[1];
    warningAreaConfig[0].lineBRAGColor[2] = cautionLineBGRAColor[2];
    warningAreaConfig[0].lineBRAGColor[3] = cautionLineBGRAColor[3];
    free(cautionLineBGRAColor);
    int* cautionLineYUVColor = get_warning_area_line_yuv_color_by_config(WARNING_AREA_LEVEL_CAUTION);
    warningAreaConfig[0].lineYUVColor[0] = cautionLineYUVColor[0];
    warningAreaConfig[0].lineYUVColor[1] = cautionLineYUVColor[1];
    warningAreaConfig[0].lineYUVColor[2] = cautionLineYUVColor[2];
    free(cautionLineYUVColor);
    for (int pointIndex = 0; pointIndex < WARNING_AREA_POINT_NUM; ++pointIndex) {
        warningAreaConfig[0].areaPoint[pointIndex].x = get_warning_area_point_x_by_config(WARNING_AREA_LEVEL_CAUTION, pointIndex);
        warningAreaConfig[0].areaPoint[pointIndex].y = get_warning_area_point_y_by_config(WARNING_AREA_LEVEL_CAUTION, pointIndex);
    }

    /** Caution Point Icon **/
    warningAreaConfig[0].pointIcon[0].type = WARNING_AREA_ICON_TYPE_CAUTION_POINT;
    char* cautionPointIconName = get_warning_area_point_icon_name_by_config(WARNING_AREA_LEVEL_CAUTION);
    warningAreaConfig[0].pointIcon[0].icon.filePath = malloc(strlen(iconDir) + strlen(cautionPointIconName) + 1);
    strcpy(warningAreaConfig[0].pointIcon[0].icon.filePath, iconDir);
    strcat(warningAreaConfig[0].pointIcon[0].icon.filePath, cautionPointIconName);
    free(cautionPointIconName);
    warningAreaConfig[0].pointIcon[0].icon.width = get_warning_area_point_icon_width_by_config(WARNING_AREA_LEVEL_CAUTION);
    warningAreaConfig[0].pointIcon[0].icon.height = get_warning_area_point_icon_height_by_config(WARNING_AREA_LEVEL_CAUTION);
    warningAreaConfig[0].pointIcon[0].icon.formatType = ICON_FORMAT_BGRA8888;
    warningAreaConfig[0].pointIcon[0].icon.buffer =
            load_bgra8888_image(warningAreaConfig[0].pointIcon[0].icon.filePath,
                                warningAreaConfig[0].pointIcon[0].icon.width,
                                warningAreaConfig[0].pointIcon[0].icon.height,
                                0);

    warningAreaConfig[0].pointIcon[1].type = WARNING_AREA_ICON_TYPE_CAUTION_POINT_SET;
    char* cautionPointSetIconName = get_warning_area_point_set_icon_name_by_config(WARNING_AREA_LEVEL_CAUTION);
    warningAreaConfig[0].pointIcon[1].icon.filePath = malloc(strlen(iconDir) + strlen(cautionPointSetIconName) + 1);
    strcpy(warningAreaConfig[0].pointIcon[1].icon.filePath, iconDir);
    strcat(warningAreaConfig[0].pointIcon[1].icon.filePath, cautionPointSetIconName);
    free(cautionPointSetIconName);
    warningAreaConfig[0].pointIcon[1].icon.width = get_warning_area_point_set_icon_width_by_config(WARNING_AREA_LEVEL_CAUTION);
    warningAreaConfig[0].pointIcon[1].icon.height = get_warning_area_point_set_icon_height_by_config(WARNING_AREA_LEVEL_CAUTION);
    warningAreaConfig[0].pointIcon[1].icon.formatType = ICON_FORMAT_BGRA8888;
    warningAreaConfig[0].pointIcon[1].icon.buffer =
            load_bgra8888_image(warningAreaConfig[0].pointIcon[1].icon.filePath,
                                warningAreaConfig[0].pointIcon[1].icon.width,
                                warningAreaConfig[0].pointIcon[1].icon.height,
                                0);


    /** Danger **/
    warningAreaConfig[1].level = WARNING_AREA_LEVEL_DANGER;
    warningAreaConfig[1].enable = get_warning_area_enable_by_config(WARNING_AREA_LEVEL_DANGER);
    warningAreaConfig[1].lineWidth = get_warning_area_line_width_by_config(WARNING_AREA_LEVEL_DANGER);
    int* dangerLineBGRAColor = get_warning_area_line_bgra_color_by_config(WARNING_AREA_LEVEL_DANGER);
    warningAreaConfig[1].lineBRAGColor[0] = dangerLineBGRAColor[0];
    warningAreaConfig[1].lineBRAGColor[1] = dangerLineBGRAColor[1];
    warningAreaConfig[1].lineBRAGColor[2] = dangerLineBGRAColor[2];
    warningAreaConfig[1].lineBRAGColor[3] = dangerLineBGRAColor[3];
    free(dangerLineBGRAColor);
    int* dangerLineYUVColor = get_warning_area_line_yuv_color_by_config(WARNING_AREA_LEVEL_DANGER);
    warningAreaConfig[1].lineYUVColor[0] = dangerLineYUVColor[0];
    warningAreaConfig[1].lineYUVColor[1] = dangerLineYUVColor[1];
    warningAreaConfig[1].lineYUVColor[2] = dangerLineYUVColor[2];
    free(dangerLineYUVColor);
    for (int pointIndex = 0; pointIndex < WARNING_AREA_POINT_NUM; ++pointIndex) {
        warningAreaConfig[1].areaPoint[pointIndex].x = get_warning_area_point_x_by_config(WARNING_AREA_LEVEL_DANGER, pointIndex);
        warningAreaConfig[1].areaPoint[pointIndex].y = get_warning_area_point_y_by_config(WARNING_AREA_LEVEL_DANGER, pointIndex);
    }

    /** Danger Point Icon **/
    warningAreaConfig[1].pointIcon[0].type = WARNING_AREA_ICON_TYPE_DANGER_POINT;
    char* dangerPointIconName = get_warning_area_point_icon_name_by_config(WARNING_AREA_LEVEL_DANGER);
    warningAreaConfig[1].pointIcon[0].icon.filePath = malloc(strlen(iconDir) + strlen(dangerPointIconName) + 1);
    strcpy(warningAreaConfig[1].pointIcon[0].icon.filePath, iconDir);
    strcat(warningAreaConfig[1].pointIcon[0].icon.filePath, dangerPointIconName);
    free(dangerPointIconName);
    warningAreaConfig[1].pointIcon[0].icon.width = get_warning_area_point_icon_width_by_config(WARNING_AREA_LEVEL_DANGER);
    warningAreaConfig[1].pointIcon[0].icon.height = get_warning_area_point_icon_height_by_config(WARNING_AREA_LEVEL_DANGER);
    warningAreaConfig[1].pointIcon[0].icon.formatType = ICON_FORMAT_BGRA8888;
    warningAreaConfig[1].pointIcon[0].icon.buffer =
            load_bgra8888_image(warningAreaConfig[1].pointIcon[0].icon.filePath,
                                warningAreaConfig[1].pointIcon[0].icon.width,
                                warningAreaConfig[1].pointIcon[0].icon.height,
                                0);

    warningAreaConfig[1].pointIcon[1].type = WARNING_AREA_ICON_TYPE_DANGER_POINT_SET;
    char* dangerPointSetIconName = get_warning_area_point_set_icon_name_by_config(WARNING_AREA_LEVEL_DANGER);
    warningAreaConfig[1].pointIcon[1].icon.filePath = malloc(strlen(iconDir) + strlen(dangerPointSetIconName) + 1);
    strcpy(warningAreaConfig[1].pointIcon[1].icon.filePath, iconDir);
    strcat(warningAreaConfig[1].pointIcon[1].icon.filePath, dangerPointSetIconName);
    free(dangerPointSetIconName);
    warningAreaConfig[1].pointIcon[1].icon.width = get_warning_area_point_set_icon_width_by_config(WARNING_AREA_LEVEL_DANGER);
    warningAreaConfig[1].pointIcon[1].icon.height = get_warning_area_point_set_icon_height_by_config(WARNING_AREA_LEVEL_DANGER);
    warningAreaConfig[1].pointIcon[1].icon.formatType = ICON_FORMAT_BGRA8888;
    warningAreaConfig[1].pointIcon[1].icon.buffer =
            load_bgra8888_image(warningAreaConfig[1].pointIcon[1].icon.filePath,
                                warningAreaConfig[1].pointIcon[1].icon.width,
                                warningAreaConfig[1].pointIcon[1].icon.height,
                                0);

    free(iconDir);

    for (int warningAreaIndex = 0; warningAreaIndex < WARNING_AREA_NUM; ++warningAreaIndex) {
        print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "\n");
        print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "[%s]\n", warning_area_level_to_string(warningAreaConfig[warningAreaIndex].level));
        print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Enable: %d\n", warningAreaConfig[warningAreaIndex].enable);
        print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Line width: %d\n", warningAreaConfig[warningAreaIndex].lineWidth);
        print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Line BGRA color: %d, %d, %d, %d\n",
                            warningAreaConfig[warningAreaIndex].lineBRAGColor[0], warningAreaConfig[warningAreaIndex].lineBRAGColor[1],
                            warningAreaConfig[warningAreaIndex].lineBRAGColor[2], warningAreaConfig[warningAreaIndex].lineBRAGColor[3]);
        print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Line YUV color: %u, %u, %u\n",
                            warningAreaConfig[warningAreaIndex].lineYUVColor[0], warningAreaConfig[warningAreaIndex].lineYUVColor[1],
                            warningAreaConfig[warningAreaIndex].lineYUVColor[2]);
        for (int pointIndex = 0; pointIndex < WARNING_AREA_POINT_NUM; ++pointIndex) {
            print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Point %d: [%d, %d]\n", pointIndex,
                                warningAreaConfig[warningAreaIndex].areaPoint[pointIndex].x, warningAreaConfig[warningAreaIndex].areaPoint[pointIndex].y);
        }
        for (int pointIconIndex = 0; pointIconIndex < WARNING_AREA_POINT_ICON_NUM; ++pointIconIndex) {
            print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Point icon [%d]: Type: %s\n", pointIconIndex,
                                warning_area_point_icon_type_to_string(warningAreaConfig[warningAreaIndex].pointIcon[pointIconIndex].type));
            print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "    File path: %s\n", warningAreaConfig[warningAreaIndex].pointIcon[pointIconIndex].icon.filePath);
            print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "    Size (width x height): %d x %d\n",
                                warningAreaConfig[warningAreaIndex].pointIcon[pointIconIndex].icon.width, warningAreaConfig[warningAreaIndex].pointIcon[pointIconIndex].icon.height);
            print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "    Buffer addr: %p\n", warningAreaConfig[warningAreaIndex].pointIcon[pointIconIndex].icon.buffer);
        }
    }
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "========================================================\n");
}

/**
 * Release warning area config
 *
 * @param warningAreaConfig
 */
void release_warning_area_config(WARNING_AREA_CONFIG_INFO_T warningAreaConfig[]) {
    for (int warningAreaIndex = 0; warningAreaIndex < WARNING_AREA_NUM; ++warningAreaIndex) {
        for (int pointIndex = 0; pointIndex < WARNING_AREA_POINT_ICON_NUM; ++pointIndex) {
            // release icon buffer
            MemBroker_FreeMemory(warningAreaConfig[warningAreaIndex].pointIcon[pointIndex].icon.buffer);
        }
    }
}