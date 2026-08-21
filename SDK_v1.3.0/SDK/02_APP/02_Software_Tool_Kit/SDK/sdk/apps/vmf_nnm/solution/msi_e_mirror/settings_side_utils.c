//
// Created by meimei on 2026/1/8.
//

#include "include/settings_side_utils.h"
#include "include/button_utils.h"
#include "include/settings_utils.h"
#include "config/include/msi_e_mirror_config_utils.h"
#include "config/include/warning_area_config_utils.h"

#include "../msi_common/include/file_utils.h"
#include "../msi_common/log/include/log.h"


/**
 * Set side settings control type flow
 *
 * @param msiEMirrorConfig
 * @param settingsConfig
 */
void set_side_settings_control_type_flow(MSI_E_MIRROR_CONFIG_INFO_T* msiEMirrorConfig,
                                         SETTINGS_CONFIG_INFO_T settingsConfig[]) {
    if (msiEMirrorConfig->eMirrorSide == 0) {
        get_settings(settingsConfig, SETTINGS_TYPE_SYSTEM_SIDE)->controlTypeFlow[0] = SETTINGS_TYPE_SYSTEM_SIDE_LEFT_SET_LEFT;

        get_settings(settingsConfig, SETTINGS_TYPE_SYSTEM_SIDE_LEFT_SET_LEFT)->controlTypeFlow[0] = SETTINGS_TYPE_NONE;
        get_settings(settingsConfig, SETTINGS_TYPE_SYSTEM_SIDE_RIGHT_SET_LEFT)->controlTypeFlow[0] = SETTINGS_TYPE_SYSTEM_SIDE_SET_RIGHT_CANCEL;

        get_settings(settingsConfig, SETTINGS_TYPE_SYSTEM_SIDE_SET_RIGHT_CANCEL)->controlTypeFlow[0] = SETTINGS_TYPE_SYSTEM_SIDE_LEFT_SET_LEFT;
        get_settings(settingsConfig, SETTINGS_TYPE_SYSTEM_SIDE_SET_RIGHT_CANCEL)->controlTypeFlow[3] = SETTINGS_TYPE_SYSTEM_SIDE_LEFT_SET_LEFT;
        get_settings(settingsConfig, SETTINGS_TYPE_SYSTEM_SIDE_SET_RIGHT_OK)->controlTypeFlow[3] = SETTINGS_TYPE_SYSTEM_SIDE_LEFT_SET_LEFT;
        get_settings(settingsConfig, SETTINGS_TYPE_SYSTEM_SIDE_SET_RIGHT_COMPLETED)->controlTypeFlow[0] = SETTINGS_TYPE_SYSTEM_SIDE_RIGHT_SET_RIGHT;

    } else {
        get_settings(settingsConfig, SETTINGS_TYPE_SYSTEM_SIDE)->controlTypeFlow[0] = SETTINGS_TYPE_SYSTEM_SIDE_RIGHT_SET_RIGHT;

        get_settings(settingsConfig, SETTINGS_TYPE_SYSTEM_SIDE_LEFT_SET_RIGHT)->controlTypeFlow[0] = SETTINGS_TYPE_SYSTEM_SIDE_SET_LEFT_CANCEL;
        get_settings(settingsConfig, SETTINGS_TYPE_SYSTEM_SIDE_RIGHT_SET_RIGHT)->controlTypeFlow[0] = SETTINGS_TYPE_NONE;

        get_settings(settingsConfig, SETTINGS_TYPE_SYSTEM_SIDE_SET_LEFT_CANCEL)->controlTypeFlow[0] = SETTINGS_TYPE_SYSTEM_SIDE_RIGHT_SET_RIGHT;
        get_settings(settingsConfig, SETTINGS_TYPE_SYSTEM_SIDE_SET_LEFT_CANCEL)->controlTypeFlow[3] = SETTINGS_TYPE_SYSTEM_SIDE_RIGHT_SET_RIGHT;
        get_settings(settingsConfig, SETTINGS_TYPE_SYSTEM_SIDE_SET_LEFT_OK)->controlTypeFlow[3] = SETTINGS_TYPE_SYSTEM_SIDE_RIGHT_SET_RIGHT;
        get_settings(settingsConfig, SETTINGS_TYPE_SYSTEM_SIDE_SET_LEFT_COMPLETED)->controlTypeFlow[0] = SETTINGS_TYPE_SYSTEM_SIDE_LEFT_SET_LEFT;
    }
}


/**
 * Initialize side
 *
 * @param msiEMirrorConfig
 * @param settingsConfig
 */
void init_side(MSI_E_MIRROR_CONFIG_INFO_T* msiEMirrorConfig,
               SETTINGS_CONFIG_INFO_T settingsConfig[]) {
    set_side_settings_control_type_flow(msiEMirrorConfig, settingsConfig);
}


/**
 * Set side
 *
 * @param msiEMirrorConfig
 * @param settingsConfig
 * @param side
 * @param msiEMirrorConfigPath
 * @param warningAreaConfig
 * @param warningAreaConfigPath
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_side(MSI_E_MIRROR_CONFIG_INFO_T* msiEMirrorConfig,
             SETTINGS_CONFIG_INFO_T settingsConfig[],
             int side,
             char* msiEMirrorConfigPath,
             WARNING_AREA_CONFIG_INFO_T* warningAreaConfig,
             char* warningAreaConfigPath) {

    // copy msi e mirror default config
    char* msiEMirrorDefaultConfigPath = (side == 0) ? DEFAULT_MSI_E_MIRROR_CONFIG_LEFT_PATH : DEFAULT_MSI_E_MIRROR_CONFIG_RIGHT_PATH;
    int ret = copy_file(msiEMirrorDefaultConfigPath, msiEMirrorConfigPath);
    if (ret == 0) {
        // set msi e mirror to default
        set_msi_e_mirror_config_dictionary(msiEMirrorConfigPath);
        load_msi_e_mirror_config(msiEMirrorConfig);

    } else {
        print_logs_and_name(LL_ERROR, __FILE__, __FUNCTION__,
                            "Copy msi e mirror default config (%s) to (%d) failed.", msiEMirrorDefaultConfigPath, msiEMirrorConfigPath);
        goto RETURN;
    }

    // copy warning area default config
    char* warningAreaDefaultConfigPath = (side == 0) ? DEFAULT_WARNING_AREA_CONFIG_LEFT_PATH : DEFAULT_WARNING_AREA_CONFIG_RIGHT_PATH;
    ret = copy_file(warningAreaDefaultConfigPath, warningAreaConfigPath);
    if (ret == 0) {
        // set warning area config to default
        set_warning_area_config_dictionary(warningAreaConfigPath);
        load_warning_area_config(warningAreaConfig);

    } else {
        print_logs_and_name(LL_ERROR, __FILE__, __FUNCTION__,
                            "Copy warning area default config (%s) to (%s) failed.", warningAreaDefaultConfigPath, warningAreaConfigPath);
        goto RETURN;
    }

    // set settings control flow
    set_side_settings_control_type_flow(msiEMirrorConfig, settingsConfig);

    RETURN:
    return ret;
}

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
                                           char* warningAreaConfigPath) {
    SETTINGS_TYPE nextSettingType = currentSetting->type;

    switch (buttonInfo.type) {
        case BUTTON_TYPE_BUTTON_1:
            int ret = set_side(msiEMirrorConfig, settingsConfig, side, msiEMirrorConfigPath, warningAreaConfig, warningAreaConfigPath);
            if (ret == 0) {
                nextSettingType = (msiEMirrorConfig->eMirrorSide == 0) ? SETTINGS_TYPE_SYSTEM_SIDE_SET_LEFT_COMPLETED : SETTINGS_TYPE_SYSTEM_SIDE_SET_RIGHT_COMPLETED;
            }
            break;

        default:
            break;
    }

    return get_settings(settingsConfig, nextSettingType);
}