//
// Created by meimei on 2025/12/23.
//

#ifndef SDK_SETTINGS_REAR_DISTANCE_GUIDE_UTILS_H
#define SDK_SETTINGS_REAR_DISTANCE_GUIDE_UTILS_H

#include "button_utils.h"
#include "../config/include/msi_e_mirror_config_utils.h"

#define SET_REAR_DISTANCE_GUIDE_DISTANCE        10

/**
 * Set rear distance guide
 *
 * @param msiEMirrorConfig
 * @param buttonInfo
 * @param verbose
 */
void set_rear_distance_guide(MSI_E_MIRROR_CONFIG_INFO_T* msiEMirrorConfig,
                             BUTTON_INFO_T buttonInfo,
                             int verbose);

/**
 * Set 10 meter line
 *
 * @param msiEMirrorConfig
 * @param buttonInfo
 * @param verbose
 */
void set_10_meter_line(MSI_E_MIRROR_CONFIG_INFO_T* msiEMirrorConfig,
                       BUTTON_INFO_T buttonInfo,
                       int verbose);

/**
 * Set 15 meter line
 *
 * @param msiEMirrorConfig
 * @param buttonInfo
 * @param verbose
 */
void set_15_meter_line(MSI_E_MIRROR_CONFIG_INFO_T* msiEMirrorConfig,
                       BUTTON_INFO_T buttonInfo,
                       int verbose);

/**
 * Set 20 meter line
 *
 * @param msiEMirrorConfig
 * @param buttonInfo
 * @param verbose
 */
void set_20_meter_line(MSI_E_MIRROR_CONFIG_INFO_T* msiEMirrorConfig,
                       BUTTON_INFO_T buttonInfo,
                       int verbose);

#endif //SDK_SETTINGS_REAR_DISTANCE_GUIDE_UTILS_H
