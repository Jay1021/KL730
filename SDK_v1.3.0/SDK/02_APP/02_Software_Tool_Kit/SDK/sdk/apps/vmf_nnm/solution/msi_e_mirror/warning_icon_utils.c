//
// Created by meimei on 2025/12/8.
//

#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "include/warning_icon_utils.h"
#include "../msi_common/log/include/log.h"
#include "../msi_common/include/bgra8888_utils.h"

#include "../../../../vtcs_root_leipzig/include/iniparser/iniparser.h"
#include "../../../../vtcs_root_leipzig/include/util/mem_broker.h"


#define SEARCH_STRING_LENGTH    512

/*******************************************************/
/*****             Warning Icon Config             *****/
/*******************************************************/
WARNING_ICON_CONFIG_INFO_T initWarningIconConfig[WARNING_ICON_TYPE_NUM] = {
        {WARNING_ICON_TYPE_BIKE_RED_LEFT, "bike_red_left", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},
        {WARNING_ICON_TYPE_BIKE_RED_RIGHT, "bike_red_right", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},
        {WARNING_ICON_TYPE_BIKE_YELLOW_LEFT, "bike_yellow_left", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},
        {WARNING_ICON_TYPE_BIKE_YELLOW_RIGHT, "bike_yellow_right", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},
        {WARNING_ICON_TYPE_TURN_BIKE_LEFT, "turn_bike_left", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},
        {WARNING_ICON_TYPE_TURN_BIKE_RIGHT, "turn_bike_right", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},

        {WARNING_ICON_TYPE_CAR_RED_LEFT, "car_red_left", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},
        {WARNING_ICON_TYPE_CAR_RED_RIGHT, "car_red_right", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},
        {WARNING_ICON_TYPE_CAR_YELLOW_LEFT, "car_yellow_left", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},
        {WARNING_ICON_TYPE_CAR_YELLOW_RIGHT, "car_yellow_right", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},
        {WARNING_ICON_TYPE_TURN_CAR_LEFT, "turn_car_left", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},
        {WARNING_ICON_TYPE_TURN_CAR_RIGHT, "turn_car_right", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},

        {WARNING_ICON_TYPE_PEOPLE_RED_LEFT, "people_red_left", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},
        {WARNING_ICON_TYPE_PEOPLE_RED_RIGHT, "people_red_right", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},
        {WARNING_ICON_TYPE_PEOPLE_YELLOW_LEFT, "people_yellow_left", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},
        {WARNING_ICON_TYPE_PEOPLE_YELLOW_RIGHT, "people_yellow_right", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},
        {WARNING_ICON_TYPE_TURN_PEOPLE_LEFT, "turn_people_left", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},
        {WARNING_ICON_TYPE_TURN_PEOPLE_RIGHT, "turn_people_right", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},

        {WARNING_ICON_TYPE_SCOOTER_RED_LEFT, "scooter_red_left", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},
        {WARNING_ICON_TYPE_SCOOTER_RED_RIGHT, "scooter_red_right", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},
        {WARNING_ICON_TYPE_SCOOTER_YELLOW_LEFT, "scooter_yellow_left", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},
        {WARNING_ICON_TYPE_SCOOTER_YELLOW_RIGHT, "scooter_yellow_right", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},
        {WARNING_ICON_TYPE_TURN_SCOOTER_LEFT, "turn_scooter_left", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},
        {WARNING_ICON_TYPE_TURN_SCOOTER_RIGHT, "turn_scooter_right", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},

        {WARNING_ICON_TYPE_WARNING_RED_LEFT, "warning_red_left", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},
        {WARNING_ICON_TYPE_WARNING_RED_RIGHT, "warning_red_right", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},
        {WARNING_ICON_TYPE_WARNING_YELLOW_LEFT, "warning_yellow_left", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},
        {WARNING_ICON_TYPE_WARNING_YELLOW_RIGHT, "warning_yellow_right", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},
};


const char* ICON_TYPE_STR[] = {
        "NONE",

        // BIKE
        "BIKE_RED_LEFT",
        "BIKE_RED_RIGHT",
        "BIKE_YELLOW_LEFT",
        "BIKE_YELLOW_RIGHT",
        "TURN_BIKE_LEFT",
        "TURN_BIKE_RIGHT",

        // CAR
        "CAR_RED_LEFT",
        "CAR_RED_RIGHT",
        "CAR_YELLOW_LEFT",
        "CAR_YELLOW_RIGHT",
        "TURN_CAR_LEFT",
        "TURN_CAR_RIGHT",

        // PEOPLE
        "PEOPLE_RED_LEFT",
        "PEOPLE_RED_RIGHT",
        "PEOPLE_YELLOW_LEFT",
        "PEOPLE_YELLOW_RIGHT",
        "TURN_PEOPLE_LEFT",
        "TURN_PEOPLE_RIGHT",

        // SCOOTER
        "SCOOTER_RED_LEFT",
        "SCOOTER_RED_RIGHT",
        "SCOOTER_YELLOW_LEFT",
        "SCOOTER_YELLOW_RIGHT",
        "TURN_SCOOTER_LEFT",
        "TURN_SCOOTER_RIGHT",

        // WARNING
        "WARNING_RED_LEFT",
        "WARNING_RED_RIGHT",
        "WARNING_YELLOW_LEFT",
        "WARNING_YELLOW_RIGHT",
};
/**
 * Icon type to string
 *
 * @param iconType
 *
 * @return [const char*]
 */
const char* warning_icon_type_to_string(WARNING_ICON_TYPE iconType) {
    if (iconType <= WARNING_ICON_TYPE_WARNING_YELLOW_RIGHT) {
        return ICON_TYPE_STR[iconType];
    }
    return "UNKNOWN_ICON_TYPE";
}


/**
 * Load warning icon
 *
 * @param configPath
 * @param warningIconConfig
 */
void load_warning_icon(char* configPath, WARNING_ICON_CONFIG_INFO_T warningIconConfig[], int verbose) {
    if (verbose) {
        print_logs(LL_INFO, true, "\n");
        print_logs(LL_INFO, true, "=====>           Load Warning Icon         <=====\n");
        print_logs(LL_INFO, true, "Warning icon config path: %s\n", configPath);
    }

    struct stat info;
    dictionary* ini = NULL;

    //! check config exist
    if (stat(configPath, &info) != 0) {
        print_logs(LL_ERROR, true, "Configuration (%s) is not exist !!!\n", configPath);
        goto RETURN;;
    }
    //! check config path is file
    if (!(info.st_mode & S_IFREG)) {
        print_logs(LL_ERROR, true, "Configuration (%s) is not a file !!!\n", configPath);
        goto RETURN;
    }

    // load config
    ini = iniparser_load(configPath);

    // icon directory
    const char* iconDir = iniparser_getstring(ini, "warning_icon:icon_dir", NULL);
    if (iconDir == NULL) {
        print_logs(LL_ERROR, true, "Icon directory is NULL !!!\n");
        goto RETURN;
    }
    print_logs(LL_INFO, true, "Icon directory: %s\n", iconDir);

    // get all icon
    char searchStr[SEARCH_STRING_LENGTH] = {0};
    for (int i = 0; i < WARNING_ICON_TYPE_NUM; ++i) {
        // icon path
        snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:name", initWarningIconConfig[i].configTag);
        const char* tmp = iniparser_getstring(ini, searchStr, NULL);
        if (tmp == NULL) continue;
        char* iconPath = malloc(strlen(iconDir) + strlen(tmp) + 1);
        strcpy(iconPath, iconDir);
        strcat(iconPath, tmp);
        initWarningIconConfig[i].icon.filePath = iconPath;

        // width
        snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:width", initWarningIconConfig[i].configTag);
        initWarningIconConfig[i].icon.width = iniparser_getint(ini, searchStr, 0);

        // height
        snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:height", initWarningIconConfig[i].configTag);
        initWarningIconConfig[i].icon.height = iniparser_getint(ini, searchStr, 0);

        // x
        snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:x", initWarningIconConfig[i].configTag);
        initWarningIconConfig[i].icon.x = iniparser_getint(ini, searchStr, 0);

        // y
        snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:y", initWarningIconConfig[i].configTag);
        initWarningIconConfig[i].icon.y = iniparser_getint(ini, searchStr, 0);

        // load bgra8888 icon
        initWarningIconConfig[i].icon.buffer = load_bgra8888_image(initWarningIconConfig[i].icon.filePath,
                                                                   initWarningIconConfig[i].icon.width,
                                                                   initWarningIconConfig[i].icon.height,
                                                                   false);
    }

    // print all icon info
    if (verbose) {
        for (int i = 0; i < WARNING_ICON_TYPE_NUM; ++i) {
            if (initWarningIconConfig[i].type == WARNING_ICON_TYPE_NONE) continue;
            print_logs(LL_INFO, true, "\n");
            print_logs(LL_INFO, true, "(%d) [%s]\n", i, warning_icon_type_to_string(initWarningIconConfig[i].type));
            print_logs(LL_INFO, true, "  Config tag: %s\n", initWarningIconConfig[i].configTag);
            print_logs(LL_INFO, true, "  Icon path: %s\n", initWarningIconConfig[i].icon.filePath);
            print_logs(LL_INFO, true, "  Size width: %d, height: %d\n", initWarningIconConfig[i].icon.width, initWarningIconConfig[i].icon.height);
            print_logs(LL_INFO, true, "  Location x: %d, y: %d\n", initWarningIconConfig[i].icon.x, initWarningIconConfig[i].icon.y);
            print_logs(LL_INFO, true, "  Buffer addr: %p\n", initWarningIconConfig[i].icon.buffer);
        }
    }

    RETURN:
    iniparser_freedict(ini);
    memcpy(warningIconConfig, initWarningIconConfig, sizeof(WARNING_ICON_CONFIG_INFO_T) * WARNING_ICON_TYPE_NUM);
    if (verbose) {
        print_logs(LL_INFO, true, "=================================================\n");
    }
}

/**
 * Get warning icon
 *
 * @param warningIconConfig
 * @param type
 *
 * @return [WARNING_ICON_CONFIG_INFO_T*]
 */
WARNING_ICON_CONFIG_INFO_T* get_warning_icon(WARNING_ICON_CONFIG_INFO_T warningIconConfig[],
                                             WARNING_ICON_TYPE type) {
    for (int iconIndex = 0; iconIndex < WARNING_ICON_TYPE_NUM; ++iconIndex) {
        if (warningIconConfig[iconIndex].type == type) {
            return &warningIconConfig[iconIndex];
        }
    }
    return NULL;
}

/**
 * Release warning icon utils
 *
 * @param warningIconConfig
 */
void release_warning_icon_utils(WARNING_ICON_CONFIG_INFO_T warningIconConfig[]) {
    for (int i = 0; i < WARNING_ICON_TYPE_NUM; ++i) {
        // warning icon
        MemBroker_FreeMemory(warningIconConfig[i].icon.buffer);
    }
}