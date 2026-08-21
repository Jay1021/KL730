//
// Created by meimei on 2026/2/3.
//

#ifndef SDK_SCREEN_AUTO_DIMMING_CONFIG_UTILS_H
#define SDK_SCREEN_AUTO_DIMMING_CONFIG_UTILS_H

#define SEARCH_STRING_LENGTH                            256
#define SCREEN_AUTO_DIMMING_LEVEL_NUM                   4

/***********************************************************************************************/
/**                                             Key                                           **/
/***********************************************************************************************/
/****************************************************/
/**     Screen Auto Dimming Config Key [Root]      **/
/****************************************************/
#define SCREEN_AUTO_DIMMING_CONFIG_ROOT_KEY                                     "level"


/****************************************************/
/**        Screen Auto Dimming Config Key          **/
/****************************************************/
#define SCREEN_AUTO_DIMMING_CONFIG_KEY_LIGHT_SENSOR_VALUE                       "light_sensor_value"
#define SCREEN_AUTO_DIMMING_CONFIG_KEY_SCREEN_BACKLIGHT_VALUE                   "screen_backlight_value"



/***********************************************************************************************/
/**                                           Default                                         **/
/***********************************************************************************************/
/****************************************************/
/**          Screen Auto Dimming Config            **/
/****************************************************/
#define SCREEN_AUTO_DIMMING_CONFIG_DEFAULT_LEVEL_1_LIGHT_SENSOR_VALUE           10
#define SCREEN_AUTO_DIMMING_CONFIG_DEFAULT_LEVEL_1_SCREEN_BACKLIGHT_VALUE       10
#define SCREEN_AUTO_DIMMING_CONFIG_DEFAULT_LEVEL_2_LIGHT_SENSOR_VALUE           80
#define SCREEN_AUTO_DIMMING_CONFIG_DEFAULT_LEVEL_2_SCREEN_BACKLIGHT_VALUE       20
#define SCREEN_AUTO_DIMMING_CONFIG_DEFAULT_LEVEL_3_LIGHT_SENSOR_VALUE           200
#define SCREEN_AUTO_DIMMING_CONFIG_DEFAULT_LEVEL_3_SCREEN_BACKLIGHT_VALUE       50
#define SCREEN_AUTO_DIMMING_CONFIG_DEFAULT_LEVEL_4_LIGHT_SENSOR_VALUE           1000
#define SCREEN_AUTO_DIMMING_CONFIG_DEFAULT_LEVEL_4_SCREEN_BACKLIGHT_VALUE       100


/****************************************************/
/**     Screen Auto Dimming Config Information     **/
/****************************************************/
typedef struct {
    unsigned int lightSensorValue;
    unsigned int screenBacklightValue;
} SCREEN_AUTO_DIMMING_LEVEL_CONFIG_T;

typedef struct {
    SCREEN_AUTO_DIMMING_LEVEL_CONFIG_T levelConfig[SCREEN_AUTO_DIMMING_LEVEL_NUM];
} SCREEN_AUTO_DIMMING_CONFIG_INFO_T;

/**
 * Set screen auto dimming config dictionary
 *
 * @param path
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_screen_auto_dimming_config_dictionary(char* path);

/**
 * Load screen auto dimming config
 *
 * @param screenAutoDimmingConfigInfo
 */
void load_screen_auto_dimming_config(SCREEN_AUTO_DIMMING_CONFIG_INFO_T* screenAutoDimmingConfigInfo);

#endif //SDK_SCREEN_AUTO_DIMMING_CONFIG_UTILS_H