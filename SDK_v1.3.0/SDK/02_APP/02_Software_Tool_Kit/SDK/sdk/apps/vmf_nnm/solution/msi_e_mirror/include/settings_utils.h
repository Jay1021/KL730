//
// Created by meimei on 2025/12/9.
//

#ifndef SDK_SETTINGS_UTILS_H
#define SDK_SETTINGS_UTILS_H

#include "icon_utils.h"
#include "button_utils.h"

#define SETTINGS_ICON_NUM           54
#define SETTINGS_MENU_NUM           14
#define SETTINGS_TYPE_NUM           55
#define SETTINGS_CONTROL_BAR_NUM    6


/****************************************************/
/**               Settings Menu Type               **/
/****************************************************/
typedef enum {
    SETTINGS_MENU_TYPE_ROOT,
    SETTINGS_MENU_TYPE_VIEW_ADJUST,
    SETTINGS_MENU_TYPE_VIEW_ADJUST_SETTING,
    SETTINGS_MENU_TYPE_REAR_DISTANCE_GUIDE,
    SETTINGS_MENU_TYPE_REAR_DISTANCE_GUIDE_SETTING,
    SETTINGS_MENU_TYPE_ALERT_AREA,
    SETTINGS_MENU_TYPE_ALERT_AREA_SETTING_POINT_1,
    SETTINGS_MENU_TYPE_ALERT_AREA_SETTING_POINT_2,
    SETTINGS_MENU_TYPE_ALERT_AREA_SETTING_POINT_3,
    SETTINGS_MENU_TYPE_VOLUME,
    SETTINGS_MENU_TYPE_BRIGHTNESS,
    SETTINGS_MENU_TYPE_BRIGHTNESS_SETTING,
    SETTINGS_MENU_TYPE_SYSTEM,
    SETTINGS_MENU_TYPE_SYSTEM_RESET_FINISH,
} SETTINGS_MENU_TYPE;


/****************************************************/
/**                 Settings Type                  **/
/****************************************************/
typedef enum {
    SETTINGS_TYPE_NONE,
    SETTINGS_TYPE_EXIT,

    /** Root **/
    SETTINGS_TYPE_ROOT_VIEW_ADJUST,
    SETTINGS_TYPE_ROOT_REAR_DISTANCE_GUIDE,
    SETTINGS_TYPE_ROOT_ALERT_AREA,
    SETTINGS_TYPE_ROOT_VOLUME,
    SETTINGS_TYPE_ROOT_BRIGHTNESS,
    SETTINGS_TYPE_ROOT_SYSTEM,

    /** View Adjust **/
    SETTINGS_TYPE_VIEW_ADJUST_TELE_VIEW,
    SETTINGS_TYPE_VIEW_ADJUST_TELE_VIEW_SET,
    SETTINGS_TYPE_VIEW_ADJUST_WIDE_VIEW,
    SETTINGS_TYPE_VIEW_ADJUST_WIDE_VIEW_SET,

    /** Rear Distance Guide **/
    SETTINGS_TYPE_REAR_DISTANCE_GUIDE_END_OF_TRAILER,
    SETTINGS_TYPE_REAR_DISTANCE_GUIDE_END_OF_TRAILER_SET,
    SETTINGS_TYPE_REAR_DISTANCE_GUIDE_10_METER_LINE,
    SETTINGS_TYPE_REAR_DISTANCE_GUIDE_10_METER_LINE_SET,
    SETTINGS_TYPE_REAR_DISTANCE_GUIDE_15_METER_LINE,
    SETTINGS_TYPE_REAR_DISTANCE_GUIDE_15_METER_LINE_SET,
    SETTINGS_TYPE_REAR_DISTANCE_GUIDE_20_METER_LINE,
    SETTINGS_TYPE_REAR_DISTANCE_GUIDE_20_METER_LINE_SET,

    /** Alert Area **/
    SETTINGS_TYPE_ALERT_AREA_CAUTION_ZONE,
    SETTINGS_TYPE_ALERT_AREA_CAUTION_ZONE_SET_POINT_1,
    SETTINGS_TYPE_ALERT_AREA_CAUTION_ZONE_SET_POINT_2,
    SETTINGS_TYPE_ALERT_AREA_CAUTION_ZONE_SET_POINT_3,
    SETTINGS_TYPE_ALERT_AREA_DANGER_ZONE,
    SETTINGS_TYPE_ALERT_AREA_DANGER_ZONE_SET_POINT_1,
    SETTINGS_TYPE_ALERT_AREA_DANGER_ZONE_SET_POINT_2,
    SETTINGS_TYPE_ALERT_AREA_DANGER_ZONE_SET_POINT_3,

    /** Volume **/
    SETTINGS_TYPE_VOLUME_SET_SEEKBAR_0,
    SETTINGS_TYPE_VOLUME_SET_SEEKBAR_25,
    SETTINGS_TYPE_VOLUME_SET_SEEKBAR_50,
    SETTINGS_TYPE_VOLUME_SET_SEEKBAR_75,
    SETTINGS_TYPE_VOLUME_SET_SEEKBAR_100,

    /** Brightness **/
    SETTINGS_TYPE_BRIGHTNESS_AUTO_DIMMING_DISABLE,
    SETTINGS_TYPE_BRIGHTNESS_AUTO_DIMMING_ENABLE,
    SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_AUTO_DIMMING_DISABLE,
    SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_AUTO_DIMMING_ENABLE,
    SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_SET_1,
    SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_SET_25,
    SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_SET_50,
    SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_SET_75,
    SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_SET_100,

    /** System Setting **/
    SETTINGS_TYPE_SYSTEM_SIDE,
    SETTINGS_TYPE_SYSTEM_RESET,

    /** System Setting - Side **/
    SETTINGS_TYPE_SYSTEM_SIDE_LEFT_SET_LEFT,
    SETTINGS_TYPE_SYSTEM_SIDE_LEFT_SET_RIGHT,
    SETTINGS_TYPE_SYSTEM_SIDE_RIGHT_SET_LEFT,
    SETTINGS_TYPE_SYSTEM_SIDE_RIGHT_SET_RIGHT,
    SETTINGS_TYPE_SYSTEM_SIDE_SET_LEFT_CANCEL,
    SETTINGS_TYPE_SYSTEM_SIDE_SET_LEFT_OK,
    SETTINGS_TYPE_SYSTEM_SIDE_SET_LEFT_COMPLETED,
    SETTINGS_TYPE_SYSTEM_SIDE_SET_RIGHT_CANCEL,
    SETTINGS_TYPE_SYSTEM_SIDE_SET_RIGHT_OK,
    SETTINGS_TYPE_SYSTEM_SIDE_SET_RIGHT_COMPLETED,

    /** System Setting - Rest **/
    SETTINGS_TYPE_SYSTEM_RESET_SET_CANCEL,
    SETTINGS_TYPE_SYSTEM_RESET_SET_RESET,
    SETTINGS_TYPE_SYSTEM_RESET_SET_COMPLETED,
} SETTINGS_TYPE;


/****************************************************/
/**           Settings Control Bar Type            **/
/****************************************************/
typedef enum {
    /** Control Bar (Up / Down / Left / Right) **/
    SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_LEFT_RIGHT,

    /** Control Bar (Up / Down) **/
    SETTINGS_CONTROL_BAR_TYPE_UP_DOWN,

    /** Control Bar (UP / Down / Exit) **/
    SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_EXIT,

    /** Control Bar (Up / Down / Back / Exit) **/
    SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_BACK_EXIT,

    /** Control Bar (Left / Right) **/
    SETTINGS_CONTROL_BAR_TYPE_LEFT_RIGHT,

    /** Control Bar (Exit) **/
    SETTINGS_CONTROL_BAR_TYPE_EXIT,
} SETTINGS_CONTROL_BAR_TYPE;


/****************************************************/
/**     Settings Control Bar Button Information    **/
/****************************************************/
typedef struct {
    const char* configTag;
    ICON_CONFIG_INFO_T icon;
    BUTTON_TYPE buttonType;
} SETTINGS_CONTROL_BAR_BUTTON_INFO_T;


/****************************************************/
/**         Settings Control Bar Information       **/
/****************************************************/
typedef struct {
    SETTINGS_CONTROL_BAR_TYPE type;
    const char* configTag;
    ICON_CONFIG_INFO_T icon;
    SETTINGS_CONTROL_BAR_BUTTON_INFO_T settingsControlBarButtonInfo[BUTTON_NUM];
} SETTINGS_CONTROL_BAR_INFO_T;


/****************************************************/
/**        Settings Menu Config Information        **/
/****************************************************/
typedef struct {
    SETTINGS_TYPE type;
    const char* configTag;
    ICON_CONFIG_INFO_T icon;
    SETTINGS_CONTROL_BAR_TYPE controlBarType;
    SETTINGS_TYPE controlTypeFlow[BUTTON_NUM];
} SETTINGS_CONFIG_INFO_T;


/**
 * Settings type to string
 *
 * @param type
 *
 * @return [const char*]
 */
const char* settings_type_to_string(SETTINGS_TYPE type);

/**
 * Settings config info to string
 *
 * @param settingsConfigInfo
 *
 * @return [const char*]
 */
const char* settings_config_info_to_string(SETTINGS_CONFIG_INFO_T settingsConfigInfo);

/**
 * Load settings config
 *
 * @param configPath
 * @param settingsControlBar
 * @param settingsConfig
 * @param verbose
 */
void load_settings_config(char* configPath,
                          SETTINGS_CONTROL_BAR_INFO_T settingsControlBar[],
                          SETTINGS_CONFIG_INFO_T settingsConfig[],
                          int verbose);

/**
 * Get settings
 *
 * @param settingsConfig
 * @param type
 *
 * @return [SETTINGS_CONFIG_INFO_T*]
 */
SETTINGS_CONFIG_INFO_T* get_settings(SETTINGS_CONFIG_INFO_T settingsConfig[],
                                     SETTINGS_TYPE type);

/**
 * Set settings
 *
 * @param settingsConfig
 * @param currentSetting
 * @param buttonInfo
 *
 * @return [SETTINGS_CONFIG_INFO_T*]
 */
SETTINGS_CONFIG_INFO_T* set_settings(SETTINGS_CONFIG_INFO_T settingsConfig[],
                                     SETTINGS_CONFIG_INFO_T* currentSetting,
                                     BUTTON_INFO_T buttonInfo);

/**
 * Get settings control bar icon
 *
 * @param settingsControlBar
 * @param type
 * @param buttonInfo
 *
 * @return [ICON_CONFIG_INFO_T*]
 */
ICON_CONFIG_INFO_T* get_settings_control_bar_icon(SETTINGS_CONTROL_BAR_INFO_T settingsControlBar[],
                                                  SETTINGS_CONTROL_BAR_TYPE type,
                                                  BUTTON_INFO_T buttonInfo);

/**
 * Release settings utils
 *
 * @param settingsControlBar
 * @param settingsConfig
 */
void release_settings_utils(SETTINGS_CONTROL_BAR_INFO_T settingsControlBar[],
                            SETTINGS_CONFIG_INFO_T settingsConfig[]);


#endif //SDK_SETTINGS_UTILS_H
