//
// Created by meimei on 2026/1/8.
//

#ifndef SDK_SETTINGS_SIDE_UTILS_H
#define SDK_SETTINGS_SIDE_UTILS_H

#include "settings_utils.h"
#include "button_utils.h"
#include "../config/include/msi_e_mirror_config_utils.h"
#include "../config/include/warning_area_config_utils.h"

/**
 * Initialize side
 *
 * @param msiEMirrorConfig
 * @param settingsConfig
 */
void init_side(MSI_E_MIRROR_CONFIG_INFO_T* msiEMirrorConfig,
               SETTINGS_CONFIG_INFO_T settingsConfig[]);

/**
 * Set side by button
 *
 * @param msiEMirrorConfig
 * @param settingsConfig
 * @param currentSetting
 * @param buttonInfo
 * @param side
 * @param msiEMirrorConfigPath
 * @param warningAreaConfig
 * @param warningAreaConfigPath
 *
 * @return [SETTINGS_CONFIG_INFO_T]*
 */
SETTINGS_CONFIG_INFO_T* set_side_by_button(MSI_E_MIRROR_CONFIG_INFO_T* msiEMirrorConfig,
                                           SETTINGS_CONFIG_INFO_T settingsConfig[],
                                           SETTINGS_CONFIG_INFO_T* currentSetting,
                                           BUTTON_INFO_T buttonInfo,
                                           int side,
                                           char* msiEMirrorConfigPath,
                                           WARNING_AREA_CONFIG_INFO_T* warningAreaConfig,
                                           char* warningAreaConfigPath);

#endif //SDK_SETTINGS_SIDE_UTILS_H
