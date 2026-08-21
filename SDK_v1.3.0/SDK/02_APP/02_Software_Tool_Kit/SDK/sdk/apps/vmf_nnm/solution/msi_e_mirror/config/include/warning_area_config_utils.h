//
// Created by meimei on 2025/12/31.
//

#ifndef SDK_WARNING_AREA_CONFIG_UTILS_H
#define SDK_WARNING_AREA_CONFIG_UTILS_H

#include "../../include/icon_utils.h"

#include "../../../msi_common/include/location_utils.h"

#define DEFAULT_WARNING_AREA_CONFIG_LEFT_PATH           "./kp_firmware/msi_e_mirror/config/default/warning_area_config_left.ini"
#define DEFAULT_WARNING_AREA_CONFIG_RIGHT_PATH          "./kp_firmware/msi_e_mirror/config/default/warning_area_config_right.ini"
#define WARNING_AREA_NUM                                2
#define WARNING_AREA_POINT_NUM                          4
#define WARNING_AREA_POINT_ICON_NUM                     2
#define SEARCH_STRING_LENGTH                            256

/***********************************************************************************************/
/**                                             Key                                           **/
/***********************************************************************************************/
#define WARNING_AREA_CONFIG_KEY_ICON_DIR                    "icon:icon_dir"


/****************************************************/
/**         Warning Area Config Key [Root]         **/
/****************************************************/
#define WARNING_AREA_CAUTION_CONFIG_ROOT_KEY                "warning_area_caution"
#define WARNING_AREA_CAUTION_POINT_CONFIG_ROOT_KEY          "warning_area_caution_point_"
#define WARNING_AREA_DANGER_CONFIG_ROOT_KEY                 "warning_area_danger"
#define WARNING_AREA_DANGER_POINT_CONFIG_ROOT_KEY           "warning_area_danger_point_"


/****************************************************/
/**             Warning Area Config Key            **/
/****************************************************/
#define WARNING_AREA_CONFIG_KEY_ENABLE                      "enable"
#define WARNING_AREA_CONFIG_KEY_LINE_WIDTH                  "line_width"
#define WARNING_AREA_CONFIG_KEY_LINE_BGRA_COLOR             "line_bgra_color"
#define WARNING_AREA_CONFIG_KEY_LINE_YUV_COLOR             "line_yuv_color"
#define WARNING_AREA_CONFIG_KEY_POINT_X                     "x"
#define WARNING_AREA_CONFIG_KEY_POINT_Y                     "y"


/****************************************************/
/**   Warning Area Point Icon Config Key [Root]    **/
/****************************************************/
#define WARNING_AREA_CAUTION_POINT_ICON_CONFIG_ROOT_KEY     "warning_area_caution_point_icon"
#define WARNING_AREA_CAUTION_POINT_SET_ICON_CONFIG_ROOT_KEY "warning_area_caution_point_icon_set"
#define WARNING_AREA_DANGER_POINT_ICON_CONFIG_ROOT_KEY      "warning_area_danger_point_icon"
#define WARNING_AREA_DANGER_POINT_SET_ICON_CONFIG_ROOT_KEY  "warning_area_danger_point_icon_set"


/****************************************************/
/**      Warning Area Point Icon Config Key        **/
/****************************************************/
#define WARNING_AREA_POINT_ICON_CONFIG_KEY_NAME             "name"
#define WARNING_AREA_POINT_ICON_CONFIG_KEY_WIDTH            "width"
#define WARNING_AREA_POINT_ICON_CONFIG_KEY_HEIGHT           "height"


/***********************************************************************************************/
/**                                           Default                                         **/
/***********************************************************************************************/
/****************************************************/
/**               Warning Area Config              **/
/****************************************************/
#define WARNING_AREA_CONFIG_DEFAULT_ENABLE                  0
#define WARNING_AREA_CONFIG_DEFAULT_LINE_WIDTH              6
#define WARNING_AREA_CONFIG_DEFAULT_LINE_BGRA_COLOR         "255,255,255,255"
#define WARNING_AREA_CONFIG_DEFAULT_LINE_YUV_COLOR          "255,128,128"
#define WARNING_AREA_POINT_CONFIG_DEFAULT_X                 0
#define WARNING_AREA_POINT_CONFIG_DEFAULT_Y                 0


/****************************************************/
/**            Warning Area Point Config           **/
/****************************************************/
#define WARNING_AREA_POINT_CONFIG_DEFAULT_WIDTH             0
#define WARNING_AREA_POINT_CONFIG_DEFAULT_HEIGHT            0



/****************************************************/
/**               Warning Area Level               **/
/****************************************************/
typedef enum {
    WARNING_AREA_LEVEL_NONE,
    WARNING_AREA_LEVEL_CAUTION,
    WARNING_AREA_LEVEL_DANGER,
} WARNING_AREA_LEVEL;


/****************************************************/
/**            Warning Area Icon Type              **/
/****************************************************/
typedef enum {
    WARNING_AREA_ICON_TYPE_CAUTION_POINT,
    WARNING_AREA_ICON_TYPE_CAUTION_POINT_SET,
    WARNING_AREA_ICON_TYPE_DANGER_POINT,
    WARNING_AREA_ICON_TYPE_DANGER_POINT_SET,
} WARNING_AREA_ICON_TYPE;


/****************************************************/
/**         Warning Area Icon Information          **/
/****************************************************/
typedef struct {
    WARNING_AREA_ICON_TYPE type;
    ICON_CONFIG_INFO_T icon;
} WARNING_AREA_ICON_INFO_T;


/****************************************************/
/**         Warning Area Config Information        **/
/****************************************************/
typedef struct {
    WARNING_AREA_LEVEL level;
    int enable;
    int lineWidth;
    int lineBRAGColor[4];
    unsigned char lineYUVColor[3];
    Point areaPoint[WARNING_AREA_POINT_NUM];

    // set point icon
    WARNING_AREA_ICON_INFO_T pointIcon[WARNING_AREA_POINT_ICON_NUM];
} WARNING_AREA_CONFIG_INFO_T;


/**
 * Warning area level to string
 *
 * @param level
 *
 * @return [const char*]
 */
const char* warning_area_level_to_string(WARNING_AREA_LEVEL level);

/**
 * Warning area point icon type to string
 *
 * @param type
 *
 * @return [const char*]
 */
const char* warning_area_point_icon_type_to_string(WARNING_AREA_ICON_TYPE type);

/**
 * Set warning area config dictionary
 *
 * @param path
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_warning_area_config_dictionary(char* path);

/**
 * Set warning area caution point x
 *
 * @param x
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_warning_area_point_x_to_config(WARNING_AREA_LEVEL level, int pointIndex, int x);

/**
 * Set warning area caution point y
 *
 * @param y
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_warning_area_point_y_to_config(WARNING_AREA_LEVEL level, int pointIndex, int y);

/**
 * Load warning area config
 *
 * @param warningAreaConfig
 */
void load_warning_area_config(WARNING_AREA_CONFIG_INFO_T warningAreaConfig[]);

/**
 * Release warning area config
 *
 * @param warningAreaConfig
 */
void release_warning_area_config(WARNING_AREA_CONFIG_INFO_T warningAreaConfig[]);

#endif //SDK_WARNING_AREA_CONFIG_UTILS_H
