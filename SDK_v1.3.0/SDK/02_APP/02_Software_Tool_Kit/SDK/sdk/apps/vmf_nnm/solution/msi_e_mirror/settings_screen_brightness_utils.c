//
// Created by meimei on 2025/12/24.
//

#include "include/settings_screen_brightness_utils.h"
#include "include/button_utils.h"
#include "include/settings_utils.h"
#include "config/include/msi_e_mirror_config_utils.h"

#include "../msi_common/log/include/log.h"
#include "../msi_common/include/led_utils.h"

static SCREEN_BRIGHTNESS_INFO_T screenBrightnessInfoList[] = {
        {SCREEN_BRIGHTNESS_LEVEL_1, SCREEN_BRIGHTNESS_LEVEL_1, SCREEN_BRIGHTNESS_LEVEL_25, 1, SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_SET_1},
        {SCREEN_BRIGHTNESS_LEVEL_25, SCREEN_BRIGHTNESS_LEVEL_1, SCREEN_BRIGHTNESS_LEVEL_50, 10, SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_SET_25},
        {SCREEN_BRIGHTNESS_LEVEL_50, SCREEN_BRIGHTNESS_LEVEL_25, SCREEN_BRIGHTNESS_LEVEL_75, 20, SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_SET_50},
        {SCREEN_BRIGHTNESS_LEVEL_75, SCREEN_BRIGHTNESS_LEVEL_50, SCREEN_BRIGHTNESS_LEVEL_100, 50, SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_SET_75},
        {SCREEN_BRIGHTNESS_LEVEL_100, SCREEN_BRIGHTNESS_LEVEL_75, SCREEN_BRIGHTNESS_LEVEL_100, 100, SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_SET_100},
};

/**
 * Set auto dimming settings control type flow
 *
 * @param msiEMirrorConfig
 * @param settingsConfig
 */
void set_screen_auto_dimming_settings_control_type_flow(MSI_E_MIRROR_CONFIG_INFO_T* msiEMirrorConfig,
                                                        SETTINGS_CONFIG_INFO_T settingsConfig[]) {
    if (msiEMirrorConfig->screenAutoDimming == 0) {
        get_settings(settingsConfig, SETTINGS_TYPE_ROOT_BRIGHTNESS)->controlTypeFlow[0] = SETTINGS_TYPE_BRIGHTNESS_AUTO_DIMMING_DISABLE;
        get_settings(settingsConfig, SETTINGS_TYPE_BRIGHTNESS_AUTO_DIMMING_ENABLE)->controlTypeFlow[0] = SETTINGS_TYPE_BRIGHTNESS_AUTO_DIMMING_DISABLE;
        get_settings(settingsConfig, SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_SET_1)->controlTypeFlow[0] = SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_AUTO_DIMMING_DISABLE;
        get_settings(settingsConfig, SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_SET_25)->controlTypeFlow[0] = SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_AUTO_DIMMING_DISABLE;
        get_settings(settingsConfig, SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_SET_50)->controlTypeFlow[0] = SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_AUTO_DIMMING_DISABLE;
        get_settings(settingsConfig, SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_SET_75)->controlTypeFlow[0] = SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_AUTO_DIMMING_DISABLE;
        get_settings(settingsConfig, SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_SET_100)->controlTypeFlow[0] = SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_AUTO_DIMMING_DISABLE;
    } else {
        get_settings(settingsConfig, SETTINGS_TYPE_ROOT_BRIGHTNESS)->controlTypeFlow[0] = SETTINGS_TYPE_BRIGHTNESS_AUTO_DIMMING_ENABLE;
        get_settings(settingsConfig, SETTINGS_TYPE_BRIGHTNESS_AUTO_DIMMING_DISABLE)->controlTypeFlow[0] = SETTINGS_TYPE_BRIGHTNESS_AUTO_DIMMING_ENABLE;
        get_settings(settingsConfig, SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_SET_1)->controlTypeFlow[0] = SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_AUTO_DIMMING_ENABLE;
        get_settings(settingsConfig, SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_SET_25)->controlTypeFlow[0] = SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_AUTO_DIMMING_ENABLE;
        get_settings(settingsConfig, SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_SET_50)->controlTypeFlow[0] = SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_AUTO_DIMMING_ENABLE;
        get_settings(settingsConfig, SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_SET_75)->controlTypeFlow[0] = SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_AUTO_DIMMING_ENABLE;
        get_settings(settingsConfig, SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_SET_100)->controlTypeFlow[0] = SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_AUTO_DIMMING_ENABLE;
    }
}

/**
 * Set screen auto dimming
 *
 * @param msiEMirrorConfig
 * @param settingsConfig
 * @param autoDimmingEnable
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_screen_auto_dimming(MSI_E_MIRROR_CONFIG_INFO_T* msiEMirrorConfig,
                            SETTINGS_CONFIG_INFO_T settingsConfig[],
                            int autoDimmingEnable) {
    // set screen auto dimming to config file
    int ret = set_screen_auto_dimming_to_config(autoDimmingEnable);

    if (ret == 0) {
        // set to config
        msiEMirrorConfig->screenAutoDimming = autoDimmingEnable;

        // set settings control button
        set_screen_auto_dimming_settings_control_type_flow(msiEMirrorConfig, settingsConfig);

        // if auto dimming is disable need to set screen brightness by config
        if (!autoDimmingEnable) {
            SCREEN_BRIGHTNESS_INFO_T* brightness = get_screen_brightness_info_by_level(msiEMirrorConfig->screenBrightnessLevel);
            set_led_brightness(brightness->brightnessValue);
        }
    }
    return ret;
}



/**
 * Set auto dimming by button
 *
 * @param msiEMirrorConfig
 * @param settingsConfig
 * @param currentSetting
 * @param buttonInfo
 *
 * @return [SETTINGS_CONFIG_INFO_T]*
 */
SETTINGS_CONFIG_INFO_T* set_auto_dimming_by_button(MSI_E_MIRROR_CONFIG_INFO_T* msiEMirrorConfig,
                                                   SETTINGS_CONFIG_INFO_T settingsConfig[],
                                                   SETTINGS_CONFIG_INFO_T* currentSetting,
                                                   BUTTON_INFO_T buttonInfo) {
    SETTINGS_TYPE nextSettingType = currentSetting->type;

    switch (buttonInfo.type) {
        case BUTTON_TYPE_BUTTON_1:
            set_screen_auto_dimming(msiEMirrorConfig, settingsConfig, !msiEMirrorConfig->screenAutoDimming);
            nextSettingType = get_settings(settingsConfig, currentSetting->type)->controlTypeFlow[0];
            get_settings(settingsConfig, SETTINGS_TYPE_BRIGHTNESS_AUTO_DIMMING_ENABLE)->controlTypeFlow[0] = SETTINGS_TYPE_NONE;
            get_settings(settingsConfig, SETTINGS_TYPE_BRIGHTNESS_AUTO_DIMMING_DISABLE)->controlTypeFlow[0] = SETTINGS_TYPE_NONE;
            break;

        default:
            break;
    }

    return get_settings(settingsConfig, nextSettingType);
}

/**
 * Initialize screen auto dimming
 *
 * @param msiEMirrorConfig
 * @param settingsConfig
 */
void init_screen_auto_dimming(MSI_E_MIRROR_CONFIG_INFO_T* msiEMirrorConfig,
                              SETTINGS_CONFIG_INFO_T settingsConfig[]) {
    set_screen_auto_dimming(msiEMirrorConfig, settingsConfig, msiEMirrorConfig->screenAutoDimming);
}


/**
 * Get screen brightness info by level
 *
 * @param level
 *
 * @return [SCREEN_BRIGHTNESS_INFO_T*]
 */
SCREEN_BRIGHTNESS_INFO_T* get_screen_brightness_info_by_level(SCREEN_BRIGHTNESS_LEVEL level) {
    SCREEN_BRIGHTNESS_INFO_T* screenBrightnessInfo = NULL;
    for (int brightnessIndex = 0; brightnessIndex < 5; ++brightnessIndex) {
        if (screenBrightnessInfoList[brightnessIndex].level == level) {
            screenBrightnessInfo = &screenBrightnessInfoList[brightnessIndex];
            break;
        }
    }

    if (screenBrightnessInfo == NULL) {
        print_logs(LL_ERROR, true, "[%s] Get screen brightness info by level error. Level is %d.\n", __FUNCTION__, level);
    }
    return screenBrightnessInfo;
}

/**
 * Get screen brightness info by settings type
 *
 * @param type
 *
 * @return [SCREEN_BRIGHTNESS_INFO_T*]
 */
SCREEN_BRIGHTNESS_INFO_T* get_screen_brightness_info_by_settings_type(SETTINGS_TYPE type) {
    SCREEN_BRIGHTNESS_INFO_T* screenBrightnessInfo = NULL;
    for (int brightnessIndex = 0; brightnessIndex < 5; ++brightnessIndex) {
        if (screenBrightnessInfoList[brightnessIndex].settingsType == type) {
            screenBrightnessInfo = &screenBrightnessInfoList[brightnessIndex];
            break;
        }
    }

    if (screenBrightnessInfo == NULL) {
        print_logs(LL_ERROR, true, "[%s] Get screen brightness info by settings type error. Type is %d.\n", __FUNCTION__, type);
    }
    return screenBrightnessInfo;
}


/**
 * Set screen brightness settings control type flow
 *
 * @param msiEMirrorConfig
 * @param settingsConfig
 */
void set_screen_brightness_settings_control_type_flow(MSI_E_MIRROR_CONFIG_INFO_T* msiEMirrorConfig,
                                                      SETTINGS_CONFIG_INFO_T settingsConfig[]) {
    SCREEN_BRIGHTNESS_INFO_T* brightness = get_screen_brightness_info_by_level(msiEMirrorConfig->screenBrightnessLevel);
    if (brightness != NULL) {
        get_settings(settingsConfig, SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_AUTO_DIMMING_DISABLE)->controlTypeFlow[0] = brightness->settingsType;
        get_settings(settingsConfig, SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_AUTO_DIMMING_ENABLE)->controlTypeFlow[0] = brightness->settingsType;
    }
}


/**
 * Set screen brightness
 *
 * @param msiEMirrorConfig
 * @param settingsConfig
 * @param nextBrightness
 *
 * @return [int]
 */
int set_screen_brightness(MSI_E_MIRROR_CONFIG_INFO_T* msiEMirrorConfig,
                          SETTINGS_CONFIG_INFO_T settingsConfig[],
                          SCREEN_BRIGHTNESS_INFO_T nextBrightness) {

    // result
    int ret = 0;                        
    
    // if auto dimming is disable
    if (!msiEMirrorConfig->screenAutoDimming) {
        // set screen brightness
        ret = set_led_brightness(nextBrightness.brightnessValue);
    }

    // if set screen brightness succeeded, set settings type and config
    if (ret == 0) {
        msiEMirrorConfig->screenBrightnessLevel = nextBrightness.level;
        set_screen_brightness_settings_control_type_flow(msiEMirrorConfig, settingsConfig);
        set_screen_brightness_level_to_config(msiEMirrorConfig->screenBrightnessLevel);
    }

    return ret;
}


/**
 * Initialize screen brightness
 *
 * @param msiEMirrorConfig
 * @param settingsConfig
 */
void init_screen_brightness(MSI_E_MIRROR_CONFIG_INFO_T* msiEMirrorConfig,
                            SETTINGS_CONFIG_INFO_T settingsConfig[]) {
    SCREEN_BRIGHTNESS_INFO_T* brightness = get_screen_brightness_info_by_level(msiEMirrorConfig->screenBrightnessLevel);
    if (brightness != NULL) {
        set_screen_brightness(msiEMirrorConfig, settingsConfig, *brightness);
    }
}


/**
 * Set screen brightness by button
 *
 * @param msiEMirrorConfig
 * @param settingsConfig
 * @param currentSetting
 * @param buttonInfo
 *
 * @return [SETTINGS_CONFIG_INFO_T*]
 */
SETTINGS_CONFIG_INFO_T* set_screen_brightness_by_button(MSI_E_MIRROR_CONFIG_INFO_T* msiEMirrorConfig,
                                                        SETTINGS_CONFIG_INFO_T settingsConfig[],
                                                        SETTINGS_CONFIG_INFO_T* currentSetting,
                                                        BUTTON_INFO_T buttonInfo) {
    SCREEN_BRIGHTNESS_INFO_T* currentBrightness = get_screen_brightness_info_by_settings_type(currentSetting->type);
    SCREEN_BRIGHTNESS_INFO_T* nextBrightness = NULL;

    switch (buttonInfo.type) {
        case BUTTON_TYPE_BUTTON_2:
            nextBrightness = get_screen_brightness_info_by_level(currentBrightness->nextLevel);
            break;

        case BUTTON_TYPE_BUTTON_3:
            nextBrightness = get_screen_brightness_info_by_level(currentBrightness->previousLevel);
            break;

        default:
            break;
    }

    if (nextBrightness == NULL) {
        nextBrightness = currentBrightness;
    }
    if (currentBrightness->level != nextBrightness->level) {
        int ret = set_screen_brightness(msiEMirrorConfig, settingsConfig, *nextBrightness);
        if (ret != 0) {
            nextBrightness = currentBrightness;
        }
    }

    return get_settings(settingsConfig, nextBrightness->settingsType);
}