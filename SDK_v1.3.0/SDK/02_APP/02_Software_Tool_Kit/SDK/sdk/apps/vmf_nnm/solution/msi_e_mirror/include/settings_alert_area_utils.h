//
// Created by meimei on 2025/12/23.
//

#ifndef SDK_SETTINGS_ALERT_AREA_UTILS_H
#define SDK_SETTINGS_ALERT_AREA_UTILS_H

#include "button_utils.h"
#include "msi_e_mirror.h"
#include "warning_area_utils.h"
#include "settings_utils.h"
#include "../config/include/msi_e_mirror_config_utils.h"
#include "../config/include/warning_area_config_utils.h"

#include "../../msi_common/include/video_display_voc_utils.h"

#define SET_ALERT_AREA_DISTANCE         100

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
                                 int verbose);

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
                                int verbose);

#endif //SDK_SETTINGS_ALERT_AREA_UTILS_H
