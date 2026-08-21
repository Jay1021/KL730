//
// Created by meimei on 2026/1/8.
//

#ifndef SDK_SETTINGS_RESET_UTILS_H
#define SDK_SETTINGS_RESET_UTILS_H

#include "settings_utils.h"
#include "button_utils.h"
#include "../config/include/msi_e_mirror_config_utils.h"
#include "../config/include/warning_area_config_utils.h"

SETTINGS_CONFIG_INFO_T* reset(MSI_E_MIRROR_CONFIG_INFO_T* msiEMirrorConfig,
                              char* msiEMirrorConfigPath,
                              WARNING_AREA_CONFIG_INFO_T* warningAreaConfig,
                              char* warningAreaConfigPath,
                              SETTINGS_CONFIG_INFO_T settingsConfig[],
                              SETTINGS_CONFIG_INFO_T* currentSetting,
                              BUTTON_INFO_T buttonInfo) ;

#endif //SDK_SETTINGS_RESET_UTILS_H
