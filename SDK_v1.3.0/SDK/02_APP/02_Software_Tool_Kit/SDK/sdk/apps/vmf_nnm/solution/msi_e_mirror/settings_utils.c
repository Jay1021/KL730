//
// Created by meimei on 2025/12/9.
//

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "include/settings_utils.h"
#include "include/icon_utils.h"
#include "include/button_utils.h"
#include "../msi_common/log/include/log.h"
#include "../msi_common/include/bgra8888_utils.h"

#include "iniparser/iniparser.h"
#include "mem_broker.h"

#define SEARCH_STRING_LENGTH    512


/****************************************************/
/**      Settings Control Bar Type [String]        **/
/****************************************************/
static const char* SETTINGS_CONTROL_BAR_TYPE_STRING[] = {
        "UP_DOWN_LEFT_RIGHT",   // 0  SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_LEFT_RIGHT
        "UP_DOWN",              // 1  SETTINGS_CONTROL_BAR_TYPE_UP_DOWN
        "UP_DOWN_EXIT",         // 2  SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_EXIT
        "UP_DOWN_BACK_EXIT",    // 3  SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_BACK_EXIT
        "LEFT_RIGHT",           // 4  SETTINGS_CONTROL_BAR_TYPE_LEFT_RIGHT
        "EXIT"                  // 5  SETTINGS_CONTROL_BAR_TYPE_EXIT
};

/**
 * Settings control bar type to string
 *
 * @param type
 *
 * @return [const char*]
 */
const char* settings_control_bar_type_to_string(SETTINGS_CONTROL_BAR_TYPE type) {
    if (type >= sizeof(SETTINGS_CONTROL_BAR_TYPE_STRING) / sizeof(char*)) {
        return "UNKNOWN_SETTINGS_CONTROL_BAR_TYPE";
    }
    return SETTINGS_CONTROL_BAR_TYPE_STRING[type];
}

const char* settings_control_bar_button_info_to_string(SETTINGS_CONTROL_BAR_BUTTON_INFO_T settingsControlBarButtonInfo) {
    static char stringBuffer[512];
    snprintf(stringBuffer, sizeof(stringBuffer),
             "Config tag: %s, Icon: %s, Button type: %d\n",
             settingsControlBarButtonInfo.configTag,
             icon_config_info_to_string(settingsControlBarButtonInfo.icon),
             settingsControlBarButtonInfo.buttonType);
    return stringBuffer;
}

const char* settings_control_bar_info_to_string(SETTINGS_CONTROL_BAR_INFO_T settingsControlBarInfo) {
    static char stringBuffer[512];
    snprintf(stringBuffer, sizeof(stringBuffer),
             "Type: %s, Config tag: %s, Icon: %s\n"
             "  [0]: %s" ,
             settings_control_bar_type_to_string(settingsControlBarInfo.type),
             settingsControlBarInfo.configTag,
             icon_config_info_to_string(settingsControlBarInfo.icon),
             settings_control_bar_button_info_to_string(settingsControlBarInfo.settingsControlBarButtonInfo[0]));
    return stringBuffer;
}


/****************************************************/
/**          Settings Icon Type [String]           **/
/****************************************************/
static const char* SETTINGS_TYPE_STRING[] = {
        "NONE",
        "EXIT",

        "ROOT_VIEW_ADJUST",
        "ROOT_REAR_DISTANCE_GUIDE",
        "ROOT_ALERT_AREA",
        "ROOT_VOLUME",
        "ROOT_BRIGHTNESS",
        "ROOT_SYSTEM",

        "VIEW_ADJUST_TELE_VIEW",
        "VIEW_ADJUST_TELE_VIEW_SET",
        "VIEW_ADJUST_WIDE_VIEW",
        "VIEW_ADJUST_WIDE_VIEW_SET",

        "REAR_DISTANCE_GUIDE_END_OF_TRAILER",
        "REAR_DISTANCE_GUIDE_END_OF_TRAILER_SET",
        "REAR_DISTANCE_GUIDE_10_METER_LINE",
        "REAR_DISTANCE_GUIDE_10_METER_LINE_SET",
        "REAR_DISTANCE_GUIDE_15_METER_LINE",
        "REAR_DISTANCE_GUIDE_15_METER_LINE_SET",
        "REAR_DISTANCE_GUIDE_20_METER_LINE",
        "REAR_DISTANCE_GUIDE_20_METER_LINE_SET",

        "ALERT_AREA_CAUTION_ZONE",
        "ALERT_AREA_CAUTION_ZONE_SET_POINT_1",
        "ALERT_AREA_CAUTION_ZONE_SET_POINT_2",
        "ALERT_AREA_CAUTION_ZONE_SET_POINT_3",
        "ALERT_AREA_DANGER_ZONE",
        "ALERT_AREA_DANGER_ZONE_SET_POINT_1",
        "ALERT_AREA_DANGER_ZONE_SET_POINT_2",
        "ALERT_AREA_DANGER_ZONE_SET_POINT_3",

        "VOLUME_SET_SEEKBAR_0",
        "VOLUME_SET_SEEKBAR_25",
        "VOLUME_SET_SEEKBAR_50",
        "VOLUME_SET_SEEKBAR_75",
        "VOLUME_SET_SEEKBAR_100",

        "BRIGHTNESS_AUTO_DIMMING_DISABLE",
        "BRIGHTNESS_AUTO_DIMMING_ENABLE",
        "BRIGHTNESS_SCREEN_BRIGHTNESS_AUTO_DIMMING_DISABLE",
        "BRIGHTNESS_SCREEN_BRIGHTNESS_AUTO_DIMMING_ENABLE",
        "BRIGHTNESS_SCREEN_BRIGHTNESS_SET_SEEKBAR_1",
        "BRIGHTNESS_SCREEN_BRIGHTNESS_SET_SEEKBAR_25",
        "BRIGHTNESS_SCREEN_BRIGHTNESS_SET_SEEKBAR_50",
        "BRIGHTNESS_SCREEN_BRIGHTNESS_SET_SEEKBAR_75",
        "BRIGHTNESS_SCREEN_BRIGHTNESS_SET_SEEKBAR_100",

        "SYSTEM_SIDE",
        "SYSTEM_RESET",

        "SYSTEM_SIDE_SET",
        "SYSTEM_SIDE_LEFT_SET_LEFT",
        "SYSTEM_SIDE_LEFT_SET_RIGHT",
        "SYSTEM_SIDE_RIGHT_SET_LEFT",
        "SYSTEM_SIDE_RIGHT_SET_RIGHT",

        "SYSTEM_RESET_SET_CANCEL",
        "SYSTEM_RESET_SET_RESET",
        "SYSTEM_RESET_SET_COMPLETE"
};
/**
 * Settings type to string
 *
 * @param type
 *
 * @return [const char*]
 */
const char* settings_type_to_string(SETTINGS_TYPE type) {
    if (type >= sizeof(SETTINGS_TYPE_STRING)/sizeof(char*)) {
        return "UNKNOWN_SETTINGS_TYPE";
    }
    return SETTINGS_TYPE_STRING[type];
}

/**
 * Settings config info to string
 *
 * @param settingsConfigInfo
 *
 * @return [const char*]
 */
const char* settings_config_info_to_string(SETTINGS_CONFIG_INFO_T settingsConfigInfo) {
    static char stringBuffer[512];
    snprintf(stringBuffer, sizeof(stringBuffer),
             "Type: %s, Config tag: %s, Icon: %s, Control bar type: %s",
             settings_type_to_string(settingsConfigInfo.type),
             settingsConfigInfo.configTag,
             icon_config_info_to_string(settingsConfigInfo.icon),
             settings_control_bar_type_to_string(settingsConfigInfo.controlBarType));
    return stringBuffer;
}


/*******************************************************/
/*****               Settings Config               *****/
/*******************************************************/
SETTINGS_CONFIG_INFO_T initSettingsConfig[60] = {
        /** Root **/
        {SETTINGS_TYPE_ROOT_VIEW_ADJUST, "root_view_adjust",
            {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
            SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_EXIT,
                {
                        SETTINGS_TYPE_VIEW_ADJUST_TELE_VIEW,
                        SETTINGS_TYPE_ROOT_SYSTEM,
                        SETTINGS_TYPE_ROOT_REAR_DISTANCE_GUIDE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_EXIT}},
        {SETTINGS_TYPE_ROOT_REAR_DISTANCE_GUIDE, "root_rear_distance_guide",
            {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
            SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_EXIT,
                {
                        SETTINGS_TYPE_REAR_DISTANCE_GUIDE_END_OF_TRAILER,
                        SETTINGS_TYPE_ROOT_VIEW_ADJUST,
                        SETTINGS_TYPE_ROOT_ALERT_AREA,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_EXIT}},
        {SETTINGS_TYPE_ROOT_ALERT_AREA, "root_alert_area",
            {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
            SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_EXIT,
                {
                        SETTINGS_TYPE_ALERT_AREA_CAUTION_ZONE,
                        SETTINGS_TYPE_ROOT_REAR_DISTANCE_GUIDE,
                        SETTINGS_TYPE_ROOT_VOLUME,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_EXIT}},
        {SETTINGS_TYPE_ROOT_VOLUME, "root_volume",
            {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
            SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_EXIT,
                {
                        SETTINGS_TYPE_VOLUME_SET_SEEKBAR_0,
                        SETTINGS_TYPE_ROOT_ALERT_AREA,
                        SETTINGS_TYPE_ROOT_BRIGHTNESS,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_EXIT}},
        {SETTINGS_TYPE_ROOT_BRIGHTNESS, "root_brightness",
            {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
            SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_EXIT,
                {
                        SETTINGS_TYPE_BRIGHTNESS_AUTO_DIMMING_DISABLE,
                        SETTINGS_TYPE_ROOT_VOLUME,
                        SETTINGS_TYPE_ROOT_SYSTEM,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_EXIT}},
        {SETTINGS_TYPE_ROOT_SYSTEM, "root_view_system",
            {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
            SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_EXIT,
                {
                        SETTINGS_TYPE_SYSTEM_SIDE,
                        SETTINGS_TYPE_ROOT_BRIGHTNESS,
                        SETTINGS_TYPE_ROOT_VIEW_ADJUST,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_EXIT}},

        /** View Adjust **/
        {SETTINGS_TYPE_VIEW_ADJUST_TELE_VIEW, "view_adjust_tele",
            {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
            SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_BACK_EXIT,
                {
                        SETTINGS_TYPE_VIEW_ADJUST_TELE_VIEW_SET,
                        SETTINGS_TYPE_VIEW_ADJUST_WIDE_VIEW,
                        SETTINGS_TYPE_VIEW_ADJUST_WIDE_VIEW,
                        SETTINGS_TYPE_ROOT_VIEW_ADJUST,
                        SETTINGS_TYPE_EXIT}},
        {SETTINGS_TYPE_VIEW_ADJUST_TELE_VIEW_SET, "view_adjust_wide_mask",
            {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
            SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_LEFT_RIGHT,
                {
                        SETTINGS_TYPE_VIEW_ADJUST_TELE_VIEW,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE}},
        {SETTINGS_TYPE_VIEW_ADJUST_WIDE_VIEW, "view_adjust_wide",
            {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
            SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_BACK_EXIT,
                {
                        SETTINGS_TYPE_VIEW_ADJUST_WIDE_VIEW_SET,
                        SETTINGS_TYPE_VIEW_ADJUST_TELE_VIEW,
                        SETTINGS_TYPE_VIEW_ADJUST_TELE_VIEW,
                        SETTINGS_TYPE_ROOT_VIEW_ADJUST,
                        SETTINGS_TYPE_EXIT}},
        {SETTINGS_TYPE_VIEW_ADJUST_WIDE_VIEW_SET, "view_adjust_tele_mask",
            {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
                SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_LEFT_RIGHT,
                {
                        SETTINGS_TYPE_VIEW_ADJUST_WIDE_VIEW,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE}},

        /** Rear Distance **/
        {SETTINGS_TYPE_REAR_DISTANCE_GUIDE_END_OF_TRAILER, "rear_distance_end",
            {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
            SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_BACK_EXIT,
                {
                        SETTINGS_TYPE_REAR_DISTANCE_GUIDE_END_OF_TRAILER_SET,
                        SETTINGS_TYPE_REAR_DISTANCE_GUIDE_20_METER_LINE,
                        SETTINGS_TYPE_REAR_DISTANCE_GUIDE_10_METER_LINE,
                        SETTINGS_TYPE_ROOT_REAR_DISTANCE_GUIDE,
                        SETTINGS_TYPE_EXIT}},
        {SETTINGS_TYPE_REAR_DISTANCE_GUIDE_END_OF_TRAILER_SET, NULL,
            {0},
            SETTINGS_CONTROL_BAR_TYPE_UP_DOWN,
                {
                        SETTINGS_TYPE_REAR_DISTANCE_GUIDE_END_OF_TRAILER,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE}},
        {SETTINGS_TYPE_REAR_DISTANCE_GUIDE_10_METER_LINE, "rear_distance_10_m",
            {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
            SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_BACK_EXIT,
                {
                        SETTINGS_TYPE_REAR_DISTANCE_GUIDE_10_METER_LINE_SET,
                        SETTINGS_TYPE_REAR_DISTANCE_GUIDE_END_OF_TRAILER,
                        SETTINGS_TYPE_REAR_DISTANCE_GUIDE_15_METER_LINE,
                        SETTINGS_TYPE_ROOT_REAR_DISTANCE_GUIDE,
                        SETTINGS_TYPE_EXIT}},
        {SETTINGS_TYPE_REAR_DISTANCE_GUIDE_10_METER_LINE_SET, NULL,
            {0},
            SETTINGS_CONTROL_BAR_TYPE_UP_DOWN,
                {
                        SETTINGS_TYPE_REAR_DISTANCE_GUIDE_10_METER_LINE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE}},
        {SETTINGS_TYPE_REAR_DISTANCE_GUIDE_15_METER_LINE, "rear_distance_15_m",
            {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
            SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_BACK_EXIT,
                {
                        SETTINGS_TYPE_REAR_DISTANCE_GUIDE_15_METER_LINE_SET,
                        SETTINGS_TYPE_REAR_DISTANCE_GUIDE_10_METER_LINE,
                        SETTINGS_TYPE_REAR_DISTANCE_GUIDE_20_METER_LINE,
                        SETTINGS_TYPE_ROOT_REAR_DISTANCE_GUIDE,
                        SETTINGS_TYPE_EXIT}},
        {SETTINGS_TYPE_REAR_DISTANCE_GUIDE_15_METER_LINE_SET, NULL,
            {0},
            SETTINGS_CONTROL_BAR_TYPE_UP_DOWN,
                {
                        SETTINGS_TYPE_REAR_DISTANCE_GUIDE_15_METER_LINE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE}},
        {SETTINGS_TYPE_REAR_DISTANCE_GUIDE_20_METER_LINE, "rear_distance_20_m",
            {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
            SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_BACK_EXIT,
                {
                        SETTINGS_TYPE_REAR_DISTANCE_GUIDE_20_METER_LINE_SET,
                        SETTINGS_TYPE_REAR_DISTANCE_GUIDE_15_METER_LINE,
                        SETTINGS_TYPE_REAR_DISTANCE_GUIDE_END_OF_TRAILER,
                        SETTINGS_TYPE_ROOT_REAR_DISTANCE_GUIDE,
                        SETTINGS_TYPE_EXIT}},
        {SETTINGS_TYPE_REAR_DISTANCE_GUIDE_20_METER_LINE_SET, NULL,
            {0},
            SETTINGS_CONTROL_BAR_TYPE_UP_DOWN,
                {
                        SETTINGS_TYPE_REAR_DISTANCE_GUIDE_20_METER_LINE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE}},

        /** Alert Area **/
        {SETTINGS_TYPE_ALERT_AREA_CAUTION_ZONE, "alert_area_caution",
            {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
            SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_BACK_EXIT,
                {
                        SETTINGS_TYPE_ALERT_AREA_CAUTION_ZONE_SET_POINT_1,
                        SETTINGS_TYPE_ALERT_AREA_DANGER_ZONE,
                        SETTINGS_TYPE_ALERT_AREA_DANGER_ZONE,
                        SETTINGS_TYPE_ROOT_ALERT_AREA,
                        SETTINGS_TYPE_EXIT}},
        {SETTINGS_TYPE_ALERT_AREA_CAUTION_ZONE_SET_POINT_1, NULL,
            {0},
            SETTINGS_CONTROL_BAR_TYPE_LEFT_RIGHT,
                {
                        SETTINGS_TYPE_ALERT_AREA_CAUTION_ZONE_SET_POINT_2,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE}},
        {SETTINGS_TYPE_ALERT_AREA_CAUTION_ZONE_SET_POINT_2, NULL,
            {0},
                SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_LEFT_RIGHT,
                {
                        SETTINGS_TYPE_ALERT_AREA_CAUTION_ZONE_SET_POINT_3,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE}},
        {SETTINGS_TYPE_ALERT_AREA_CAUTION_ZONE_SET_POINT_3, NULL,
            {0},
            SETTINGS_CONTROL_BAR_TYPE_UP_DOWN,
                {
                        SETTINGS_TYPE_ALERT_AREA_CAUTION_ZONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE}},
        {SETTINGS_TYPE_ALERT_AREA_DANGER_ZONE, "alert_area_danger",
            {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
            SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_BACK_EXIT,
                {
                        SETTINGS_TYPE_ALERT_AREA_DANGER_ZONE_SET_POINT_1,
                        SETTINGS_TYPE_ALERT_AREA_CAUTION_ZONE,
                        SETTINGS_TYPE_ALERT_AREA_CAUTION_ZONE,
                        SETTINGS_TYPE_ROOT_ALERT_AREA,
                        SETTINGS_TYPE_EXIT}},
        {SETTINGS_TYPE_ALERT_AREA_DANGER_ZONE_SET_POINT_1, NULL,
            {0},
                SETTINGS_CONTROL_BAR_TYPE_LEFT_RIGHT,
                {
                        SETTINGS_TYPE_ALERT_AREA_DANGER_ZONE_SET_POINT_2,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE}},
        {SETTINGS_TYPE_ALERT_AREA_DANGER_ZONE_SET_POINT_2, NULL,
            {0},
            SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_LEFT_RIGHT,
                {
                        SETTINGS_TYPE_ALERT_AREA_DANGER_ZONE_SET_POINT_3,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE}},
        {SETTINGS_TYPE_ALERT_AREA_DANGER_ZONE_SET_POINT_3, NULL,
            {0},
                SETTINGS_CONTROL_BAR_TYPE_UP_DOWN,
                {
                        SETTINGS_TYPE_ALERT_AREA_DANGER_ZONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE}},

        /** Volume **/
        {SETTINGS_TYPE_VOLUME_SET_SEEKBAR_0, "volume_set_seekbar_0",
            {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
            SETTINGS_CONTROL_BAR_TYPE_UP_DOWN,
                {
                        SETTINGS_TYPE_ROOT_VOLUME,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE}},
        {SETTINGS_TYPE_VOLUME_SET_SEEKBAR_25, "volume_set_seekbar_25",
            {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
            SETTINGS_CONTROL_BAR_TYPE_UP_DOWN,
                {
                        SETTINGS_TYPE_ROOT_VOLUME,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE}},
        {SETTINGS_TYPE_VOLUME_SET_SEEKBAR_50, "volume_set_seekbar_50",
            {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
            SETTINGS_CONTROL_BAR_TYPE_UP_DOWN,
                {
                        SETTINGS_TYPE_ROOT_VOLUME,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE}},
        {SETTINGS_TYPE_VOLUME_SET_SEEKBAR_75, "volume_set_seekbar_75",
            {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
            SETTINGS_CONTROL_BAR_TYPE_UP_DOWN,
                {
                        SETTINGS_TYPE_ROOT_VOLUME,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE}},
        {SETTINGS_TYPE_VOLUME_SET_SEEKBAR_100, "volume_set_seekbar_100",
            {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
            SETTINGS_CONTROL_BAR_TYPE_UP_DOWN,
                {
                        SETTINGS_TYPE_ROOT_VOLUME,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE}},

        /** Brightness **/
    {SETTINGS_TYPE_BRIGHTNESS_AUTO_DIMMING_DISABLE, "brightness_auto_dimming_disable",
            {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
            SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_BACK_EXIT,
                {
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_AUTO_DIMMING_DISABLE,
                        SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_AUTO_DIMMING_DISABLE,
                        SETTINGS_TYPE_ROOT_BRIGHTNESS,
                        SETTINGS_TYPE_EXIT}},
        {SETTINGS_TYPE_BRIGHTNESS_AUTO_DIMMING_ENABLE, "brightness_auto_dimming_enable",
            {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
            SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_BACK_EXIT,
                {
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_AUTO_DIMMING_ENABLE,
                        SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_AUTO_DIMMING_ENABLE,
                        SETTINGS_TYPE_ROOT_BRIGHTNESS,
                        SETTINGS_TYPE_EXIT}},
        {SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_AUTO_DIMMING_DISABLE, "brightness_screen_brightness_auto_dimming_disable",
            {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
            SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_BACK_EXIT,
                {
                        SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_SET_1,
                        SETTINGS_TYPE_BRIGHTNESS_AUTO_DIMMING_DISABLE,
                        SETTINGS_TYPE_BRIGHTNESS_AUTO_DIMMING_DISABLE,
                        SETTINGS_TYPE_ROOT_BRIGHTNESS,
                        SETTINGS_TYPE_EXIT}},
        {SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_AUTO_DIMMING_ENABLE, "brightness_screen_brightness_auto_dimming_enable",
            {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
            SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_BACK_EXIT,
                {
                        SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_SET_1,
                        SETTINGS_TYPE_BRIGHTNESS_AUTO_DIMMING_ENABLE,
                        SETTINGS_TYPE_BRIGHTNESS_AUTO_DIMMING_ENABLE,
                        SETTINGS_TYPE_ROOT_BRIGHTNESS,
                        SETTINGS_TYPE_EXIT}},
        {SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_SET_1, "brightness_set_seekbar_1",
            {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
            SETTINGS_CONTROL_BAR_TYPE_UP_DOWN,
                {
                        SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_AUTO_DIMMING_DISABLE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE}},
        {SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_SET_25, "brightness_set_seekbar_25",
            {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
            SETTINGS_CONTROL_BAR_TYPE_UP_DOWN,
                {
                        SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_AUTO_DIMMING_DISABLE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE}},
        {SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_SET_50, "brightness_set_seekbar_50",
            {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
            SETTINGS_CONTROL_BAR_TYPE_UP_DOWN,
                {
                        SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_AUTO_DIMMING_DISABLE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE}},
        {SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_SET_75, "brightness_set_seekbar_75",
            {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
            SETTINGS_CONTROL_BAR_TYPE_UP_DOWN,
                {
                        SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_AUTO_DIMMING_DISABLE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE}},
        {SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_SET_100, "brightness_set_seekbar_100",
            {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
            SETTINGS_CONTROL_BAR_TYPE_UP_DOWN,
                {
                        SETTINGS_TYPE_BRIGHTNESS_SCREEN_BRIGHTNESS_AUTO_DIMMING_DISABLE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE}},

        /** System Setting **/
        {SETTINGS_TYPE_SYSTEM_SIDE, "system_side",
                {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
                SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_BACK_EXIT,
                {
                        SETTINGS_TYPE_SYSTEM_SIDE_LEFT_SET_LEFT,
                        SETTINGS_TYPE_SYSTEM_RESET,
                        SETTINGS_TYPE_SYSTEM_RESET,
                        SETTINGS_TYPE_ROOT_SYSTEM,
                        SETTINGS_TYPE_EXIT}},
        {SETTINGS_TYPE_SYSTEM_RESET, "system_reset",
            {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
            SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_BACK_EXIT,
                {
                        SETTINGS_TYPE_SYSTEM_RESET_SET_CANCEL,
                        SETTINGS_TYPE_SYSTEM_SIDE,
                        SETTINGS_TYPE_SYSTEM_SIDE,
                        SETTINGS_TYPE_ROOT_SYSTEM,
                        SETTINGS_TYPE_EXIT}},

        /** System Setting - Side **/
        {SETTINGS_TYPE_SYSTEM_SIDE_LEFT_SET_LEFT, "system_side_left_set_left",
                {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
                SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_BACK_EXIT,
                {
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_SYSTEM_SIDE_RIGHT_SET_LEFT,
                        SETTINGS_TYPE_SYSTEM_SIDE_RIGHT_SET_LEFT,
                        SETTINGS_TYPE_SYSTEM_SIDE,
                        SETTINGS_TYPE_EXIT}},
        {SETTINGS_TYPE_SYSTEM_SIDE_LEFT_SET_RIGHT, "system_side_left_set_right",
                {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
                SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_BACK_EXIT,
                {
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_SYSTEM_SIDE_RIGHT_SET_RIGHT,
                        SETTINGS_TYPE_SYSTEM_SIDE_RIGHT_SET_RIGHT,
                        SETTINGS_TYPE_SYSTEM_SIDE,
                        SETTINGS_TYPE_EXIT}},
        {SETTINGS_TYPE_SYSTEM_SIDE_RIGHT_SET_LEFT, "system_side_right_set_left",
                {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
                SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_BACK_EXIT,
                {
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_SYSTEM_SIDE_LEFT_SET_LEFT,
                        SETTINGS_TYPE_SYSTEM_SIDE_LEFT_SET_LEFT,
                        SETTINGS_TYPE_SYSTEM_SIDE,
                        SETTINGS_TYPE_EXIT}},
        {SETTINGS_TYPE_SYSTEM_SIDE_RIGHT_SET_RIGHT, "system_side_right_set_right",
                {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
                SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_BACK_EXIT,
                {
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_SYSTEM_SIDE_LEFT_SET_RIGHT,
                        SETTINGS_TYPE_SYSTEM_SIDE_LEFT_SET_RIGHT,
                        SETTINGS_TYPE_SYSTEM_SIDE,
                        SETTINGS_TYPE_EXIT}},
        {SETTINGS_TYPE_SYSTEM_SIDE_SET_LEFT_CANCEL, "system_side_set_left_cancel",
                {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
                SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_BACK_EXIT,
                {
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_SYSTEM_SIDE_SET_LEFT_OK,
                        SETTINGS_TYPE_SYSTEM_SIDE_SET_LEFT_OK,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_EXIT}},
        {SETTINGS_TYPE_SYSTEM_SIDE_SET_LEFT_OK, "system_side_set_left_ok",
                {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
                SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_BACK_EXIT,
                {
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_SYSTEM_SIDE_SET_LEFT_CANCEL,
                        SETTINGS_TYPE_SYSTEM_SIDE_SET_LEFT_CANCEL,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_EXIT}},
        {SETTINGS_TYPE_SYSTEM_SIDE_SET_LEFT_COMPLETED, "system_side_set_left_completed",
                {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
                SETTINGS_CONTROL_BAR_TYPE_EXIT,
                {
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_EXIT}},
        {SETTINGS_TYPE_SYSTEM_SIDE_SET_RIGHT_CANCEL, "system_side_set_right_cancel",
                {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
                SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_BACK_EXIT,
                {
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_SYSTEM_SIDE_SET_RIGHT_OK,
                        SETTINGS_TYPE_SYSTEM_SIDE_SET_RIGHT_OK,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_EXIT}},
        {SETTINGS_TYPE_SYSTEM_SIDE_SET_RIGHT_OK, "system_side_set_right_ok",
                {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
                SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_BACK_EXIT,
                {
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_SYSTEM_SIDE_SET_RIGHT_CANCEL,
                        SETTINGS_TYPE_SYSTEM_SIDE_SET_RIGHT_CANCEL,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_EXIT}},
        {SETTINGS_TYPE_SYSTEM_SIDE_SET_RIGHT_COMPLETED, "system_side_set_right_completed",
                {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
                SETTINGS_CONTROL_BAR_TYPE_EXIT,
                {
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_EXIT}},


        /** System Setting - Reset **/
        {SETTINGS_TYPE_SYSTEM_RESET_SET_CANCEL, "system_reset_set_cancel",
            {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
            SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_BACK_EXIT,
                {
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_SYSTEM_RESET_SET_RESET,
                        SETTINGS_TYPE_SYSTEM_RESET_SET_RESET,
                        SETTINGS_TYPE_SYSTEM_RESET,
                        SETTINGS_TYPE_EXIT}},
        {SETTINGS_TYPE_SYSTEM_RESET_SET_RESET, "system_reset_set_reset",
            {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
            SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_BACK_EXIT,
                {
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_SYSTEM_RESET_SET_CANCEL,
                        SETTINGS_TYPE_SYSTEM_RESET_SET_CANCEL,
                        SETTINGS_TYPE_SYSTEM_RESET,
                        SETTINGS_TYPE_EXIT}},
        {SETTINGS_TYPE_SYSTEM_RESET_SET_COMPLETED, "system_reset_set_complete",
            {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0},
            SETTINGS_CONTROL_BAR_TYPE_EXIT,
                {
                        SETTINGS_TYPE_ROOT_SYSTEM,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_NONE,
                        SETTINGS_TYPE_EXIT}},
};

SETTINGS_CONTROL_BAR_INFO_T initSettingsControlBar[] = {
        {SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_LEFT_RIGHT, "control_bar_up_down_left_right_default", {0},
         {{"control_bar_up_down_left_right_ok", {0}, BUTTON_TYPE_BUTTON_1},
                            {"control_bar_up_down_left_right_up", {0}, BUTTON_TYPE_BUTTON_2},
                            {"control_bar_up_down_left_right_down", {0}, BUTTON_TYPE_BUTTON_3},
                            {"control_bar_up_down_left_right_left", {0}, BUTTON_TYPE_BUTTON_4},
                            {"control_bar_up_down_left_right_right", {0}, BUTTON_TYPE_BUTTON_5}}},
        {SETTINGS_CONTROL_BAR_TYPE_UP_DOWN, "control_bar_up_down_default", {0},
         {{"control_bar_up_down_ok", {0}, BUTTON_TYPE_BUTTON_1},
                            {"control_bar_up_down_up", {0}, BUTTON_TYPE_BUTTON_2},
                            {"control_bar_up_down_down", {0}, BUTTON_TYPE_BUTTON_3},
                            {NULL, {0}, BUTTON_TYPE_BUTTON_4},
                            {NULL, {0}, BUTTON_TYPE_BUTTON_5}}},
        {SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_EXIT, "control_bar_up_down_exit_default", {0},
         {{"control_bar_up_down_exit_ok", {0}, BUTTON_TYPE_BUTTON_1},
                            {"control_bar_up_down_exit_up", {0}, BUTTON_TYPE_BUTTON_2},
                            {"control_bar_up_down_exit_down", {0}, BUTTON_TYPE_BUTTON_3},
                            {NULL, {0}, BUTTON_TYPE_BUTTON_4},
                            {"control_bar_up_down_exit_exit", {0}, BUTTON_TYPE_BUTTON_5}}},
        {SETTINGS_CONTROL_BAR_TYPE_UP_DOWN_BACK_EXIT, "control_bar_up_down_back_exit_default", {0},
         {{"control_bar_up_down_back_exit_ok", {0}, BUTTON_TYPE_BUTTON_1},
                            {"control_bar_up_down_back_exit_up", {0}, BUTTON_TYPE_BUTTON_2},
                            {"control_bar_up_down_back_exit_down", {0}, BUTTON_TYPE_BUTTON_3},
                            {"control_bar_up_down_back_exit_back", {0}, BUTTON_TYPE_BUTTON_4},
                            {"control_bar_up_down_back_exit_exit", {0}, BUTTON_TYPE_BUTTON_5}}},
        {SETTINGS_CONTROL_BAR_TYPE_LEFT_RIGHT, "control_bar_left_right_default", {0},
         {{"control_bar_left_right_ok", {0}, BUTTON_TYPE_BUTTON_1},
                            {NULL, {0}, BUTTON_TYPE_BUTTON_2},
                            {NULL, {0}, BUTTON_TYPE_BUTTON_3},
                            {"control_bar_left_right_left", {0}, BUTTON_TYPE_BUTTON_4},
                            {"control_bar_left_right_right", {0}, BUTTON_TYPE_BUTTON_5}}},
        {SETTINGS_CONTROL_BAR_TYPE_EXIT, "control_bar_exit_default", {0},
         {{"control_bar_exit_ok", {0}, BUTTON_TYPE_BUTTON_1},
                            {NULL, {0}, BUTTON_TYPE_BUTTON_2},
                            {NULL, {0}, BUTTON_TYPE_BUTTON_3},
                            {NULL, {0}, BUTTON_TYPE_BUTTON_4},
                            {"control_bar_exit_exit", {0}, BUTTON_TYPE_BUTTON_5}}},
};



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
                          int verbose) {
    if (verbose) {
        print_logs(LL_INFO, true, "\n");
        print_logs(LL_INFO, true, "=====>          Load Settings Config          <=====\n");
        print_logs(LL_INFO, true, "Settings icon config path: %s\n", configPath);
    }

    struct stat info;
    dictionary *ini = NULL;

    //! check config exist
    if (stat(configPath, &info) != 0) {
        print_logs(LL_ERROR, true, "Configuration (%s) is not exist !!!\n", configPath);
        goto RETURN;;
    }
    //! check config path is file
    if (!(info.st_mode & S_IFREG)) {
        print_logs(LL_ERROR, true, "Configuration (%s) is not a file !!!\n", configPath);
        goto RETURN;
    }

    // load config
    ini = iniparser_load(configPath);

    // icon directory
    const char* iconDir = iniparser_getstring(ini, "settings_icon:icon_dir", NULL);
    if (iconDir == NULL) {
        print_logs(LL_ERROR, true, "Icon directory is NULL !!!\n");
        goto RETURN;
    }
    print_logs(LL_INFO, true, "Icon directory: %s\n", iconDir);

    char searchStr[SEARCH_STRING_LENGTH] = {0};
    for (int i = 0; i < SETTINGS_TYPE_NUM; ++i) {
        if (initSettingsConfig[i].configTag == NULL) continue;

        // icon path
        snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:name", initSettingsConfig[i].configTag);
        const char* tmp = iniparser_getstring(ini, searchStr, NULL);
        if (tmp == NULL) continue;
        char* iconPath = malloc(strlen(iconDir) + strlen(tmp) + 1);
        strcpy(iconPath, iconDir);
        strcat(iconPath, tmp);
        initSettingsConfig[i].icon.filePath = iconPath;

        // width
        snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:width", initSettingsConfig[i].configTag);
        initSettingsConfig[i].icon.width = iniparser_getint(ini, searchStr, 0);

        // height
        snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:height", initSettingsConfig[i].configTag);
        initSettingsConfig[i].icon.height = iniparser_getint(ini, searchStr, 0);

        // x
        snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:x", initSettingsConfig[i].configTag);
        initSettingsConfig[i].icon.x = iniparser_getint(ini, searchStr, 0);

        // y
        snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:y", initSettingsConfig[i].configTag);
        initSettingsConfig[i].icon.y = iniparser_getint(ini, searchStr, 0);

        // load bgra8888 icon
        initSettingsConfig[i].icon.buffer = load_bgra8888_image(initSettingsConfig[i].icon.filePath, initSettingsConfig[i].icon.width, initSettingsConfig[i].icon.height, false);
    }


    for (int i = 0; i < SETTINGS_CONTROL_BAR_NUM; ++i) {
        /** default **/
        // icon path
        snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:name", initSettingsControlBar[i].configTag);
        const char* tmp = iniparser_getstring(ini, searchStr, NULL);
        if (tmp == NULL) continue;
        char* iconPath = malloc(strlen(iconDir) + strlen(tmp) + 1);
        strcpy(iconPath, iconDir);
        strcat(iconPath, tmp);
        initSettingsControlBar[i].icon.filePath = iconPath;

        // width
        snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:width", initSettingsControlBar[i].configTag);
        initSettingsControlBar[i].icon.width = iniparser_getint(ini, searchStr, 0);

        // height
        snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:height", initSettingsControlBar[i].configTag);
        initSettingsControlBar[i].icon.height = iniparser_getint(ini, searchStr, 0);

        // x
        snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:x", initSettingsControlBar[i].configTag);
        initSettingsControlBar[i].icon.x = iniparser_getint(ini, searchStr, 0);

        // y
        snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:y", initSettingsControlBar[i].configTag);
        initSettingsControlBar[i].icon.y = iniparser_getint(ini, searchStr, 0);

        // load bgra8888 icon
        initSettingsControlBar[i].icon.buffer =
                load_bgra8888_image(initSettingsControlBar[i].icon.filePath,
                                    initSettingsControlBar[i].icon.width,
                                    initSettingsControlBar[i].icon.height,
                                    false);

        /** button **/
        for (int j = 0; j < BUTTON_NUM; ++j) {
            // icon path
            snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:name", initSettingsControlBar[i].settingsControlBarButtonInfo[j].configTag);
            const char* tmp = iniparser_getstring(ini, searchStr, NULL);
            if (tmp == NULL) continue;
            char* iconPath = malloc(strlen(iconDir) + strlen(tmp) + 1);
            strcpy(iconPath, iconDir);
            strcat(iconPath, tmp);
            initSettingsControlBar[i].settingsControlBarButtonInfo[j].icon.filePath = iconPath;

            // width
            snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:width", initSettingsControlBar[i].settingsControlBarButtonInfo[j].configTag);
            initSettingsControlBar[i].settingsControlBarButtonInfo[j].icon.width = iniparser_getint(ini, searchStr, 0);

            // height
            snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:height", initSettingsControlBar[i].settingsControlBarButtonInfo[j].configTag);
            initSettingsControlBar[i].settingsControlBarButtonInfo[j].icon.height = iniparser_getint(ini, searchStr, 0);

            // x
            snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:x", initSettingsControlBar[i].settingsControlBarButtonInfo[j].configTag);
            initSettingsControlBar[i].settingsControlBarButtonInfo[j].icon.x = iniparser_getint(ini, searchStr, 0);

            // y
            snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:y", initSettingsControlBar[i].settingsControlBarButtonInfo[j].configTag);
            initSettingsControlBar[i].settingsControlBarButtonInfo[j].icon.y = iniparser_getint(ini, searchStr, 0);

            // load bgra8888 icon
            initSettingsControlBar[i].settingsControlBarButtonInfo[j].icon.buffer =
                    load_bgra8888_image(initSettingsControlBar[i].settingsControlBarButtonInfo[j].icon.filePath,
                                        initSettingsControlBar[i].settingsControlBarButtonInfo[j].icon.width,
                                        initSettingsControlBar[i].settingsControlBarButtonInfo[j].icon.height,
                                        false);

            // button type
            initSettingsControlBar[i].settingsControlBarButtonInfo[j].buttonType = j;
        }
    }

    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "Control bar\n");
    for (int barIndex = 0; barIndex < SETTINGS_CONTROL_BAR_NUM; ++barIndex) {
        print_logs(LL_INFO, true, "  [%d] Type: %s\n", barIndex, settings_control_bar_type_to_string(initSettingsControlBar[barIndex].type));
        print_logs(LL_INFO, true, "      Config tag: %s\n", initSettingsControlBar[barIndex].configTag);
        print_logs(LL_INFO, true, "      Icon: Format: %s\n", icon_format_type_to_string(initSettingsControlBar[barIndex].icon.formatType));
        print_logs(LL_INFO, true, "            File path: %s\n", initSettingsControlBar[barIndex].icon.filePath);
        print_logs(LL_INFO, true, "            Width: %d, Height: %d\n", initSettingsControlBar[barIndex].icon.width, initSettingsControlBar[barIndex].icon.height);
        print_logs(LL_INFO, true, "            X: %d, Y: %d\n", initSettingsControlBar[barIndex].icon.x, initSettingsControlBar[barIndex].icon.y);
        print_logs(LL_INFO, true, "            Buffer: %p\n", initSettingsControlBar[barIndex].icon.buffer);

        print_logs(LL_INFO, true, "      Button: \n");
        for (int buttonIndex = 0; buttonIndex < BUTTON_NUM; ++buttonIndex) {
            print_logs(LL_INFO, true, "         [%d] Config tag: %s\n", buttonIndex, initSettingsControlBar[barIndex].settingsControlBarButtonInfo[buttonIndex].configTag);
            print_logs(LL_INFO, true, "             Icon: Format: %s\n", icon_format_type_to_string(initSettingsControlBar[barIndex].settingsControlBarButtonInfo[buttonIndex].icon.formatType));
            print_logs(LL_INFO, true, "             File path: %s\n", initSettingsControlBar[barIndex].settingsControlBarButtonInfo[buttonIndex].icon.filePath);
            print_logs(LL_INFO, true, "             Width: %d, Height: %d\n", initSettingsControlBar[barIndex].settingsControlBarButtonInfo[buttonIndex].icon.width, initSettingsControlBar[barIndex].settingsControlBarButtonInfo[buttonIndex].icon.height);
            print_logs(LL_INFO, true, "             X: %d, Y: %d\n", initSettingsControlBar[barIndex].settingsControlBarButtonInfo[buttonIndex].icon.x, initSettingsControlBar[barIndex].settingsControlBarButtonInfo[buttonIndex].icon.y);
            print_logs(LL_INFO, true, "             Buffer: %p\n", initSettingsControlBar[barIndex].settingsControlBarButtonInfo[buttonIndex].icon.buffer);
            print_logs(LL_INFO, true, "             Button type: %d\n", initSettingsControlBar[barIndex].settingsControlBarButtonInfo[buttonIndex].buttonType);
        }
        print_logs(LL_INFO, true, "\n");
    }

    RETURN:
    iniparser_freedict(ini);
    memcpy(settingsControlBar, initSettingsControlBar, sizeof(SETTINGS_CONTROL_BAR_INFO_T) * SETTINGS_CONTROL_BAR_NUM);
    memcpy(settingsConfig, initSettingsConfig, sizeof(SETTINGS_CONFIG_INFO_T ) * SETTINGS_TYPE_NUM);
    if (verbose) {
        print_logs(LL_INFO, true, "====================================================\n");
    }
}


/**
 * Get settings
 *
 * @param settingsConfig
 * @param type
 *
 * @return [SETTINGS_CONFIG_INFO_T*]
 */
SETTINGS_CONFIG_INFO_T* get_settings(SETTINGS_CONFIG_INFO_T settingsConfig[],
                                     SETTINGS_TYPE type) {
    for (int i = 0; i < SETTINGS_TYPE_NUM; ++i) {
        if (settingsConfig[i].type == type) {
            return &settingsConfig[i];
        }
    }
    return NULL;
}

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
                                     BUTTON_INFO_T buttonInfo) {
    SETTINGS_TYPE nextSettingsType = currentSetting->controlTypeFlow[buttonInfo.type - 1];

    if (nextSettingsType == SETTINGS_TYPE_NONE) {
        return currentSetting;
    } else if (nextSettingsType == SETTINGS_TYPE_EXIT) {
        return NULL;
    } else {
        return get_settings(settingsConfig, nextSettingsType);
    }
}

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
                                                  BUTTON_INFO_T buttonInfo) {
    for (int barIndex = 0; barIndex < SETTINGS_CONTROL_BAR_NUM; ++barIndex) {
        if (settingsControlBar[barIndex].type == type) {
            if (buttonInfo.value == BUTTON_EVENT_VALUE_TYPE_NONE || buttonInfo.value == BUTTON_EVENT_VALUE_TYPE_SHORT_PRESS_RELEASE) {
                return &settingsControlBar[barIndex].icon;

            } else {
                if (settingsControlBar[barIndex].settingsControlBarButtonInfo[buttonInfo.type - 1].icon.buffer != NULL) {
                    return &settingsControlBar[barIndex].settingsControlBarButtonInfo[buttonInfo.type - 1].icon;

                } else {
                    return &settingsControlBar[barIndex].icon;
                }
            }
        }
    }
    return NULL;
}

/**
 * Release settings utils
 *
 * @param settingsControlBar
 * @param settingsConfig
 */
void release_settings_utils(SETTINGS_CONTROL_BAR_INFO_T settingsControlBar[],
                            SETTINGS_CONFIG_INFO_T settingsConfig[]) {
    for (int i = 0; i < SETTINGS_CONTROL_BAR_NUM; ++i) {
        // control bar icon
        MemBroker_FreeMemory(settingsControlBar[i].icon.buffer);

        /** button **/
        for (int j = 0; j < BUTTON_NUM; ++j) {
            // control bar button icon
            MemBroker_FreeMemory(settingsControlBar[i].settingsControlBarButtonInfo[j].icon.buffer);
        }
    }

    for (int i = 0; i < SETTINGS_TYPE_NUM; ++i) {
        // settings icon
        MemBroker_FreeMemory(settingsConfig[i].icon.buffer);
    }
}
