//
// Created by meimei on 2025/12/23.
//

#include "include/settings_alert_area_utils.h"
#include "include/button_utils.h"
#include "include/settings_utils.h"
#include "config/include/msi_e_mirror_config_utils.h"
#include "config/include/warning_area_config_utils.h"

#include "../msi_common/include/video_display_voc_utils.h"
#include "../msi_common/log/include/log.h"

/**
 * Set alert area caution zone
 *
 * @param msiEMirrorConfig
 * @param vocInfo
 * @param warningAreaConfig
 * @param settingsType
 * @param setPoint
 * @param buttonInfo
 * @param verbose
 */
void set_alert_area_caution_zone(MSI_E_MIRROR_CONFIG_INFO_T* msiEMirrorConfig,
                                 VOC_INFO_T* vocInfo,
                                 WARNING_AREA_CONFIG_INFO_T warningAreaConfig[],
                                 SETTINGS_TYPE settingsType,
                                 int setPoint,
                                 BUTTON_INFO_T buttonInfo,
                                 int verbose) {
    int setX;
    int setY;
    switch (buttonInfo.type) {
        case BUTTON_TYPE_BUTTON_2:
            if (settingsType == SETTINGS_TYPE_ALERT_AREA_CAUTION_ZONE_SET_POINT_2 ||
                settingsType == SETTINGS_TYPE_ALERT_AREA_CAUTION_ZONE_SET_POINT_3) {
                setY = warningAreaConfig[0].areaPoint[setPoint].y - SET_ALERT_AREA_DISTANCE;
                if (setY >= msiEMirrorConfig->sensorShowInfo[1].showVocStartY) {
                    warningAreaConfig[0].areaPoint[setPoint].y = setY;
                    set_warning_area_point_y_to_config(WARNING_AREA_LEVEL_CAUTION, setPoint, warningAreaConfig[0].areaPoint[setPoint].y);
                }
                if (verbose) print_logs(LL_DEBUG, true, "Set alert area caution zone y: %d\n", warningAreaConfig[0].areaPoint[setPoint].y);
            }
            break;

        case BUTTON_TYPE_BUTTON_3:
            if (settingsType == SETTINGS_TYPE_ALERT_AREA_CAUTION_ZONE_SET_POINT_2 ||
                settingsType == SETTINGS_TYPE_ALERT_AREA_CAUTION_ZONE_SET_POINT_3) {
                setY = warningAreaConfig[0].areaPoint[setPoint].y + SET_ALERT_AREA_DISTANCE;
                if (setY <= (int) vocInfo->width) {
                    warningAreaConfig[0].areaPoint[setPoint].y = setY;
                    set_warning_area_point_y_to_config(WARNING_AREA_LEVEL_CAUTION, setPoint, warningAreaConfig[0].areaPoint[setPoint].y);
                }
                if (verbose) print_logs(LL_DEBUG, true, "Set alert area caution zone y: %d\n", warningAreaConfig[0].areaPoint[setPoint].y);
            }
            break;

        case BUTTON_TYPE_BUTTON_4:
            if (settingsType == SETTINGS_TYPE_ALERT_AREA_CAUTION_ZONE_SET_POINT_1 ||
                settingsType == SETTINGS_TYPE_ALERT_AREA_CAUTION_ZONE_SET_POINT_2) {
                setX = warningAreaConfig[0].areaPoint[setPoint].x - SET_ALERT_AREA_DISTANCE;
                if (setX >= 0) {
                    warningAreaConfig[0].areaPoint[setPoint].x = setX;
                    set_warning_area_point_x_to_config(WARNING_AREA_LEVEL_CAUTION, setPoint, warningAreaConfig[0].areaPoint[setPoint].x);
                }
                if (verbose) print_logs(LL_DEBUG, true, "Set alert area caution zone x: %d\n", warningAreaConfig[0].areaPoint[setPoint].x);
            }
            break;

        case BUTTON_TYPE_BUTTON_5:
            if (settingsType == SETTINGS_TYPE_ALERT_AREA_CAUTION_ZONE_SET_POINT_1 ||
                settingsType == SETTINGS_TYPE_ALERT_AREA_CAUTION_ZONE_SET_POINT_2) {
                setX = warningAreaConfig[0].areaPoint[setPoint].x + SET_ALERT_AREA_DISTANCE;
                if (setX <= (int) vocInfo->height) {
                    warningAreaConfig[0].areaPoint[setPoint].x = setX;
                    set_warning_area_point_x_to_config(WARNING_AREA_LEVEL_CAUTION, setPoint, warningAreaConfig[0].areaPoint[setPoint].x);
                }
                if (verbose) print_logs(LL_DEBUG, true, "Set alert area caution zone x: %d\n", warningAreaConfig[0].areaPoint[setPoint].x);
            }
            break;

        default:
            break;
    }
}

/**
 * Set alert area danger zone
 *
 * @param config
 * @param vocInfo
 * @param warningAreaConfig
 * @param settingsType
 * @param setPoint
 * @param buttonInfo
 * @param verbose
 */
void set_alert_area_danger_zone(MSI_E_MIRROR_CONFIG_INFO_T* msiEMirrorConfig,
                                VOC_INFO_T* vocInfo,
                                WARNING_AREA_CONFIG_INFO_T warningAreaConfig[],
                                SETTINGS_TYPE settingsType,
                                int setPoint,
                                BUTTON_INFO_T buttonInfo,
                                int verbose) {
    int setX;
    int setY;
    switch (buttonInfo.type) {
        case BUTTON_TYPE_BUTTON_2:
            if (settingsType == SETTINGS_TYPE_ALERT_AREA_DANGER_ZONE_SET_POINT_2 ||
                settingsType == SETTINGS_TYPE_ALERT_AREA_DANGER_ZONE_SET_POINT_3) {
                setY = warningAreaConfig[1].areaPoint[setPoint].y - SET_ALERT_AREA_DISTANCE;
                if (setY >= msiEMirrorConfig->sensorShowInfo[1].showVocStartY) {
                    warningAreaConfig[1].areaPoint[setPoint].y = setY;
                    set_warning_area_point_y_to_config(WARNING_AREA_LEVEL_DANGER, setPoint, warningAreaConfig[1].areaPoint[setPoint].y);
                }
                if (verbose) print_logs(LL_DEBUG, true, "Set alert area caution zone y: %d\n", warningAreaConfig[1].areaPoint[setPoint].y);
            }
            break;

        case BUTTON_TYPE_BUTTON_3:
            if (settingsType == SETTINGS_TYPE_ALERT_AREA_DANGER_ZONE_SET_POINT_2 ||
                settingsType == SETTINGS_TYPE_ALERT_AREA_DANGER_ZONE_SET_POINT_3) {
                setY = warningAreaConfig[1].areaPoint[setPoint].y + SET_ALERT_AREA_DISTANCE;
                if (setY <= (int) vocInfo->width) {
                    warningAreaConfig[1].areaPoint[setPoint].y = setY;
                    set_warning_area_point_y_to_config(WARNING_AREA_LEVEL_DANGER, setPoint, warningAreaConfig[1].areaPoint[setPoint].y);
                }
                if (verbose) print_logs(LL_DEBUG, true, "Set alert area caution zone y: %d\n", warningAreaConfig[1].areaPoint[setPoint].y);
            }
            break;

        case BUTTON_TYPE_BUTTON_4:
            if (settingsType == SETTINGS_TYPE_ALERT_AREA_DANGER_ZONE_SET_POINT_1 ||
                settingsType == SETTINGS_TYPE_ALERT_AREA_DANGER_ZONE_SET_POINT_2) {
                setX = warningAreaConfig[1].areaPoint[setPoint].x - SET_ALERT_AREA_DISTANCE;
                if (setX >= 0) {
                    warningAreaConfig[1].areaPoint[setPoint].x = setX;
                    set_warning_area_point_x_to_config(WARNING_AREA_LEVEL_DANGER, setPoint, warningAreaConfig[1].areaPoint[setPoint].x);
                }
                if (verbose) print_logs(LL_DEBUG, true, "Set alert area caution zone x: %d\n", warningAreaConfig[1].areaPoint[setPoint].x);
            }
            break;

        case BUTTON_TYPE_BUTTON_5:
            if (settingsType == SETTINGS_TYPE_ALERT_AREA_DANGER_ZONE_SET_POINT_1 ||
                settingsType == SETTINGS_TYPE_ALERT_AREA_DANGER_ZONE_SET_POINT_2) {
                setX = warningAreaConfig[1].areaPoint[setPoint].x + SET_ALERT_AREA_DISTANCE;
                if (setX <= (int) vocInfo->height) {
                    warningAreaConfig[1].areaPoint[setPoint].x = setX;
                    set_warning_area_point_x_to_config(WARNING_AREA_LEVEL_DANGER, setPoint, warningAreaConfig[1].areaPoint[setPoint].x);
                }
                if (verbose) print_logs(LL_DEBUG, true, "Set alert area caution zone x: %d\n", warningAreaConfig[1].areaPoint[setPoint].x);
            }
            break;

        default:
            break;
    }
}