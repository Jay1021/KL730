//
// Created by meimei on 2025/12/24.
//

#ifndef SDK_SETTINGS_SCREEN_BRIGHTNESS_UTILS_H
#define SDK_SETTINGS_SCREEN_BRIGHTNESS_UTILS_H

#include "settings_utils.h"
#include "button_utils.h"
#include "../config/include/msi_e_mirror_config_utils.h"

/****************************************************/
/**            Screen Brightness Level             **/
/****************************************************/
typedef enum {
    SCREEN_BRIGHTNESS_LEVEL_1,
    SCREEN_BRIGHTNESS_LEVEL_25,
    SCREEN_BRIGHTNESS_LEVEL_50,
    SCREEN_BRIGHTNESS_LEVEL_75,
    SCREEN_BRIGHTNESS_LEVEL_100,
} SCREEN_BRIGHTNESS_LEVEL;

/****************************************************/
/**         Screen Brightness Information          **/
/****************************************************/
typedef struct {
    SCREEN_BRIGHTNESS_LEVEL level;
    SCREEN_BRIGHTNESS_LEVEL previousLevel;
    SCREEN_BRIGHTNESS_LEVEL nextLevel;
    int brightnessValue;
    SETTINGS_TYPE settingsType;
} SCREEN_BRIGHTNESS_INFO_T;

/**
 * Set auto dimming settings control type flow
 *
 * @param msiEMirrorConfig
 * @param settingsConfig
 */
void set_auto_dimming_settings_control_type_flow(MSI_E_MIRROR_CONFIG_INFO_T* msiEMirrorConfig,
                                                 SETTINGS_CONFIG_INFO_T settingsConfig[]);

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
                                                   BUTTON_INFO_T buttonInfo);

/**
 * Initialize screen auto dimming
 *
 * @param msiEMirrorConfig
 * @param settingsConfig
 */
void init_screen_auto_dimming(MSI_E_MIRROR_CONFIG_INFO_T* msiEMirrorConfig,
                              SETTINGS_CONFIG_INFO_T settingsConfig[]);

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
                          SCREEN_BRIGHTNESS_INFO_T nextBrightness);

/**
 * Initialize screen brightness
 *
 * @param msiEMirrorConfig
 * @param settingsConfig
 */
void init_screen_brightness(MSI_E_MIRROR_CONFIG_INFO_T* msiEMirrorConfig,
                            SETTINGS_CONFIG_INFO_T settingsConfig[]);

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
                                                        BUTTON_INFO_T buttonInfo);


/**
 * Get screen brightness info by level
 *
 * @param level
 *
 * @return [SCREEN_BRIGHTNESS_INFO_T*]
 */
SCREEN_BRIGHTNESS_INFO_T* get_screen_brightness_info_by_level(SCREEN_BRIGHTNESS_LEVEL level);                                                        

#endif //SDK_SETTINGS_SCREEN_BRIGHTNESS_UTILS_H
