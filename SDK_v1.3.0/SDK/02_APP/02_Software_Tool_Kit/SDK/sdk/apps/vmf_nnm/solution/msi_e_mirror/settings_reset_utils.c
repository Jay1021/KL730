//
// Created by meimei on 2026/1/8.
//

#include "include/settings_reset_utils.h"
#include "include/button_utils.h"
#include "include/settings_utils.h"
#include "config/include/msi_e_mirror_config_utils.h"
#include "config/include/warning_area_config_utils.h"

#include "../msi_common/include/file_utils.h"
#include "../msi_common/log/include/log.h"


/**
 * Reset msi e mirror config
 *
 * @param msiEMirrorConfig
 * @param msiEMirrorConfigPath
 *
 * @return  0: Success
 *         -1: Fail
 */
int reset_msi_e_mirror_config(MSI_E_MIRROR_CONFIG_INFO_T* msiEMirrorConfig,
                              char* msiEMirrorConfigPath,
                              WARNING_AREA_CONFIG_INFO_T* warningAreaConfig,
                              char* warningAreaConfigPath) {
    // copy msi e mirror default config
    char* msiEMirrorDefaultConfigPath = (msiEMirrorConfig->eMirrorSide == 0) ? DEFAULT_MSI_E_MIRROR_CONFIG_LEFT_PATH : DEFAULT_MSI_E_MIRROR_CONFIG_RIGHT_PATH;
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
    char* warningAreaDefaultConfigPath = (msiEMirrorConfig->eMirrorSide == 0) ? DEFAULT_WARNING_AREA_CONFIG_LEFT_PATH : DEFAULT_WARNING_AREA_CONFIG_RIGHT_PATH;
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

    RETURN:
    return ret;
}



SETTINGS_CONFIG_INFO_T* reset(MSI_E_MIRROR_CONFIG_INFO_T* msiEMirrorConfig,
                              char* msiEMirrorConfigPath,
                              WARNING_AREA_CONFIG_INFO_T* warningAreaConfig,
                              char* warningAreaConfigPath,
                              SETTINGS_CONFIG_INFO_T settingsConfig[],
                              SETTINGS_CONFIG_INFO_T* currentSetting,
                              BUTTON_INFO_T buttonInfo) {
    SETTINGS_TYPE nextSettingType = currentSetting->type;

    switch (buttonInfo.type) {
        case BUTTON_TYPE_BUTTON_1:
            int ret = reset_msi_e_mirror_config(msiEMirrorConfig, msiEMirrorConfigPath, warningAreaConfig, warningAreaConfigPath);
            if (ret == 0) {
                nextSettingType = SETTINGS_TYPE_SYSTEM_RESET_SET_COMPLETED;
            }
            break;

        default:
            break;
    }

    return get_settings(settingsConfig, nextSettingType);;
}