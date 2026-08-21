//
// Created by meimei on 2025/12/23.
//

#ifndef SDK_SETTINGS_VIEW_ADJUST_UTILS_H
#define SDK_SETTINGS_VIEW_ADJUST_UTILS_H

#include "button_utils.h"
#include "../config/include/msi_e_mirror_config_utils.h"

#define SET_VIEW_DISTANCE       10

/**
 * Set tele view
 *
 * @param msiEMirrorConfig
 * @param buttonInfo
 * @param verbose
 */
void set_tele_view(MSI_E_MIRROR_CONFIG_INFO_T* msiEMirrorConfig,
                   BUTTON_INFO_T buttonInfo,
                   int verbose);

/**
 * Set wide view
 *
 * @param config
 * @param buttonInfo
 * @param verbose
 */
void set_wide_view(MSI_E_MIRROR_CONFIG_INFO_T* msiEMirrorConfig,
                   BUTTON_INFO_T buttonInfo,
                   int verbose);

#endif //SDK_SETTINGS_VIEW_ADJUST_UTILS_H
