//
// Created by meimei on 2025/12/19.
//

#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "include/warning_area_utils.h"
#include "include/icon_utils.h"
#include "config/include/warning_area_config_utils.h"

#include "../msi_common/log/include/log.h"
#include "../msi_common/include/location_utils.h"
#include "../msi_common/include/bgra8888_utils.h"

#include "iniparser/iniparser.h"
#include "mem_broker.h"


///****************************************************/
///**           Warning Area Level [String]          **/
///****************************************************/
//const char* WARNING_AREA_LEVEL_STRING[] = {
//        "NONE",
//        "CAUTION",
//        "DANGER"
//};
//
///**
// * Warning area level to string
// *
// * @param level
// *
// * @return [const char*]
// */
//const char* warning_area_level_to_string(WARNING_AREA_LEVEL level) {
//    if (level >= sizeof(WARNING_AREA_LEVEL_STRING) / sizeof(char*)) {
//        return "UNKNOWN_WARNING_AREA_LEVEL";
//    }
//    return WARNING_AREA_LEVEL_STRING[level];
//}
//
//
///****************************************************/
///**               Warning Area Config              **/
///****************************************************/
//WARNING_AREA_INFO_T initWarningAreaConfig[WARNING_AREA_NUM] = {
//        {WARNING_AREA_LEVEL_CAUTION, "warning_area_level_caution", 0, {{0}, {0}, {0}, {0}},
//            6, {0, 149, 255, 255}, {163, 35, 193},
//            {
//                {WARNING_AREA_ICON_TYPE_CAUTION_POINT, "warning_area_level_caution_point", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},
//                {WARNING_AREA_ICON_TYPE_CAUTION_POINT_SET, "warning_area_level_caution_point_set", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}}}},
//        {WARNING_AREA_LEVEL_DANGER, "warning_area_level_danger", 0, {{0}, {0}, {0}, {0}},
//            6, {0, 30, 255, 255}, {93, 75, 242},
//            {
//                {WARNING_AREA_ICON_TYPE_DANGER_POINT, "warning_area_level_danger_point", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},
//                {WARNING_AREA_ICON_TYPE_DANGER_POINT_SET, "warning_area_level_danger_point_set", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}}}},
//};
//
///**
// * Load warning area config
// *
// * @param configPath
// * @param warningAreaConfig
// * @param verbose
// */
//void load_warning_area_config(char* configPath, WARNING_AREA_INFO_T warningAreaConfig[], int verbose) {
//    if (verbose) {
//        print_logs(LL_INFO, true, "\n");
//        print_logs(LL_INFO, true, "=====>           Load Warning Area         <=====\n");
//        print_logs(LL_INFO, true, "Warning area config path: %s\n", configPath);
//    }
//
//    struct stat info;
//    dictionary* ini = NULL;
//
//    //! check config exist
//    if (stat(configPath, &info) != 0) {
//        print_logs(LL_ERROR, true, "Configuration (%s) is not exist !!!\n", configPath);
//        goto RETURN;;
//    }
//    //! check config path is file
//    if (!(info.st_mode & S_IFREG)) {
//        print_logs(LL_ERROR, true, "Configuration (%s) is not a file !!!\n", configPath);
//        goto RETURN;
//    }
//
//    // load config
//    ini = iniparser_load(configPath);
//    const char* tmp = NULL;
//
//    // icon directory
//    const char* iconDir = iniparser_getstring(ini, "icon:icon_dir", NULL);
//    if (iconDir == NULL) {
//        print_logs(LL_ERROR, true, "Icon directory is NULL !!!\n");
//        goto RETURN;
//    }
//    print_logs(LL_INFO, true, "Icon directory: %s\n", iconDir);
//
//    char searchStr[SEARCH_STRING_LENGTH] = {0};
//    for (int areaIndex = 0; areaIndex < WARNING_AREA_NUM; ++areaIndex) {
//        // enable
//        snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:enable", initWarningAreaConfig[areaIndex].configTag);
//        initWarningAreaConfig[areaIndex].enable = iniparser_getint(ini, searchStr, DEFAULT_WARNING_AREA_ENABLE);
//
//        if (initWarningAreaConfig[areaIndex].enable == 0) continue;
//
//        // point
//        for (int pointIndex = 0; pointIndex < 4; ++pointIndex) {
//            snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:point_%d", initWarningAreaConfig[areaIndex].configTag, pointIndex);
//            tmp = iniparser_getstring(ini, searchStr, NULL);
//            initWarningAreaConfig[areaIndex].areaPoint[pointIndex] =
//                    (tmp) ? string_to_point(tmp) : (Point){DEFAULT_WARNING_AREA_POINT_X_Y, DEFAULT_WARNING_AREA_POINT_X_Y};
//        }
//
//        // point icon
//        for (int pointIndex = 0; pointIndex < 2; ++pointIndex) {
//            // icon path
//            snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:name", initWarningAreaConfig[areaIndex].pointIcon[pointIndex].configTag);
//            const char* tmp = iniparser_getstring(ini, searchStr, NULL);
//            if (tmp == NULL) continue;
//            char* iconPath = malloc(strlen(iconDir) + strlen(tmp) + 1);
//            strcpy(iconPath, iconDir);
//            strcat(iconPath, tmp);
//            initWarningAreaConfig[areaIndex].pointIcon[pointIndex].icon.filePath = iconPath;
//
//            // width
//            snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:width", initWarningAreaConfig[areaIndex].pointIcon[pointIndex].configTag);
//            initWarningAreaConfig[areaIndex].pointIcon[pointIndex].icon.width = iniparser_getint(ini, searchStr, 0);
//
//            // height
//            snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:height", initWarningAreaConfig[areaIndex].pointIcon[pointIndex].configTag);
//            initWarningAreaConfig[areaIndex].pointIcon[pointIndex].icon.height = iniparser_getint(ini, searchStr, 0);
//
//            // load bgra8888 icon
//            initWarningAreaConfig[areaIndex].pointIcon[pointIndex].icon.buffer =
//                    load_bgra8888_image(initWarningAreaConfig[areaIndex].pointIcon[pointIndex].icon.filePath,
//                                        initWarningAreaConfig[areaIndex].pointIcon[pointIndex].icon.width,
//                                        initWarningAreaConfig[areaIndex].pointIcon[pointIndex].icon.height,
//                                        false);
//        }
//    }
//
//    RETURN:
//    memcpy(warningAreaConfig, initWarningAreaConfig, sizeof(WARNING_AREA_INFO_T) * WARNING_AREA_NUM);
//    if (verbose) {
//        for (int areaIndex = 0; areaIndex < WARNING_AREA_NUM; ++areaIndex) {
//            print_logs(LL_INFO, true, "\n");
//            print_logs(LL_INFO, true, "[%s]\n", warning_area_level_to_string(warningAreaConfig[areaIndex].level));
//            print_logs(LL_INFO, true, "  Enable: %d\n", warningAreaConfig[areaIndex].enable);
//            for (int pointIndex = 0; pointIndex < 4; ++pointIndex) {
//                print_logs(LL_INFO, true, "  Point %d (X, Y): (%d, %d)\n", pointIndex,
//                           warningAreaConfig[areaIndex].areaPoint[pointIndex].x, warningAreaConfig[areaIndex].areaPoint[pointIndex].y);
//            }
//
//            print_logs(LL_INFO, true, "\n");
//            print_logs(LL_INFO, true, "  [Point icon]\n");
//            for (int pointIndex = 0; pointIndex < 2; ++pointIndex) {
//                print_logs(LL_INFO, true, "    [%d] \n", pointIndex);
//                print_logs(LL_INFO, true, "         Config tag: %s\n", warningAreaConfig[areaIndex].pointIcon[pointIndex].configTag);
//                print_logs(LL_INFO, true, "         Icon path: %s\n", warningAreaConfig[areaIndex].pointIcon[pointIndex].icon.filePath);
//                print_logs(LL_INFO, true, "         Size width: %d, height: %d\n", warningAreaConfig[areaIndex].pointIcon[pointIndex].icon.width, warningAreaConfig[areaIndex].pointIcon[pointIndex].icon.height);
//                print_logs(LL_INFO, true, "         Buffer addr : %p\n", warningAreaConfig[areaIndex].pointIcon[pointIndex].icon.buffer);
//            }
//        }
//        print_logs(LL_INFO, true, "=================================================\n");
//    }
//}
//
///**
// * Get warning level
// *
// * @param warningAreaConfig
// * @param box
// *
// * @return [WARNING_AREA_LEVEL]
// */
//WARNING_AREA_LEVEL get_warning_level(WARNING_AREA_INFO_T warningAreaConfig[], Box box) {
//    WARNING_AREA_LEVEL warningAreaLevel = WARNING_AREA_LEVEL_NONE;
//    for (int areaIndex = 0; areaIndex < WARNING_AREA_NUM; ++areaIndex) {
//        if (check_box_intersect_rect(box, warningAreaConfig[areaIndex].areaPoint)) {
//            if (warningAreaConfig[areaIndex].level > warningAreaLevel) warningAreaLevel = warningAreaConfig[areaIndex].level;
//        }
//    }
//    return warningAreaLevel;
//}
//
/**
 * Draw warning area
 *
 * @param dst
 * @param dstWidth
 * @param dstHeight
 * @param warningAreaConfig
 * @param pointScreenWidth
 * @param pointScreenHeight
 */
void draw_warning_area(void* dst, int dstWidth, int dstHeight,
                       WARNING_AREA_CONFIG_INFO_T warningAreaConfig,
                       int setPointIndex) {
    for (int pointIndex = 0; pointIndex < 3; ++pointIndex) {
        if (pointIndex < 2) {
            draw_diagonal_line_on_bgra8888_image(dst, dstWidth, dstHeight,
                                                 point_rotate_convert(warningAreaConfig.areaPoint[pointIndex], dstWidth, dstHeight),
                                                 point_rotate_convert(warningAreaConfig.areaPoint[pointIndex + 1], dstWidth, dstHeight),
                                                 warningAreaConfig.lineWidth,
                                                 warningAreaConfig.lineBRAGColor);
        }

        if (pointIndex == setPointIndex) {
            warningAreaConfig.pointIcon[1].icon.x = warningAreaConfig.areaPoint[pointIndex].x - warningAreaConfig.pointIcon[1].icon.width / 2;
            warningAreaConfig.pointIcon[1].icon.y = warningAreaConfig.areaPoint[pointIndex].y - warningAreaConfig.pointIcon[1].icon.height / 2;
            draw_icon(warningAreaConfig.pointIcon[1].icon,
                      dst, dstWidth, dstHeight,
                      0);

        } else {
            warningAreaConfig.pointIcon[0].icon.x = warningAreaConfig.areaPoint[pointIndex].x - warningAreaConfig.pointIcon[0].icon.width / 2;
            warningAreaConfig.pointIcon[0].icon.y = warningAreaConfig.areaPoint[pointIndex].y - warningAreaConfig.pointIcon[0].icon.height / 2;
            draw_icon(warningAreaConfig.pointIcon[0].icon,
                      dst, dstWidth, dstHeight,
                      0);
        }
    }
}

///**
// * Release warning area utils
// *
// * @param warningAreaConfig
// */
//void release_warning_area_utils(WARNING_AREA_INFO_T warningAreaConfig[]) {
//    for (int areaIndex = 0; areaIndex < WARNING_AREA_NUM; ++areaIndex) {
//        for (int pointIndex = 0; pointIndex < 2; ++pointIndex) {
//            // release icon buffer
//            MemBroker_FreeMemory(warningAreaConfig[areaIndex].pointIcon[pointIndex].icon.buffer);
//        }
//    }
//}