//
// Created by meimei on 2025/12/30.
//

#ifndef SDK_VOC_CONFIG_UTILS_H
#define SDK_VOC_CONFIG_UTILS_H

#include "../../../msi_common/include/video_display_voc_utils.h"

#define SEARCH_STRING_LENGTH                            256

/***********************************************************************************************/
/**                                             Key                                           **/
/***********************************************************************************************/
/****************************************************/
/**             VOC Config Key [Root]              **/
/****************************************************/
#define VOC_CONFIG_ROOT_KEY                         "voc"


/****************************************************/
/**                 VOC Config Key                 **/
/****************************************************/
#define VOC_CONFIG_KEY_ID                           "id"
#define VOC_CONFIG_KEY_FORMAT                       "format"
#define VOC_CONFIG_KEY_WIDTH                        "width"
#define VOC_CONFIG_KEY_HEIGHT                       "height"
#define VOC_CONFIG_KEY_FRAME_MODE                   "frame_mode"
#define VOC_CONFIG_KEY_CANVAS_WIDTH                 "canvas_width"
#define VOC_CONFIG_KEY_CANVAS_HEIGHT                "canvas_height"
#define VOC_CONFIG_KEY_CANVAS_BACKGROUND_YUV        "canvas_background_yuv"


/****************************************************/
/**              PIP Config Key [Root]             **/
/****************************************************/
#define PIP_1_CONFIG_ROOT_KEY                       "pip_1"
#define PIP_2_CONFIG_ROOT_KEY                       "pip_2"


/****************************************************/
/**                 PIP Config Key                 **/
/****************************************************/
#define PIP_CONFIG_KEY_ENABLE                       "enable"
#define PIP_CONFIG_KEY_FORMAT                       "format"
#define PIP_CONFIG_KEY_WIDTH                        "width"
#define PIP_CONFIG_KEY_HEIGHT                       "height"
#define PIP_CONFIG_KEY_START_X                      "start_x"
#define PIP_CONFIG_KEY_START_Y                      "start_y"



/***********************************************************************************************/
/**                                           Default                                         **/
/***********************************************************************************************/
/****************************************************/
/**                   VOC Config                   **/
/****************************************************/
#define VOC_CONFIG_DEFAULT_ID                       0
#define VOC_CONFIG_DEFAULT_FORMAT                   "YM12"
#define VOC_CONFIG_DEFAULT_WIDTH                    1920
#define VOC_CONFIG_DEFAULT_HEIGHT                   720
#define VOC_CONFIG_DEFAULT_FRAME_MODE               0
#define VOC_CONFIG_DEFAULT_CANVAS_WIDTH             768
#define VOC_CONFIG_DEFAULT_CANVAS_HEIGHT            1920
#define VOC_CONFIG_DEFAULT_CANVAS_BACKGROUND_YUV    "29,255,107"


/****************************************************/
/**                   PIP Config                   **/
/****************************************************/
#define PIP_CONFIG_DEFAULT_ENABLE                   0
#define PIP_CONFIG_DEFAULT_FORMAT                   "AR24"
#define PIP_CONFIG_DEFAULT_WIDTH                    1920
#define PIP_CONFIG_DEFAULT_HEIGHT                   720
#define PIP_CONFIG_DEFAULT_START_X                  0
#define PIP_CONFIG_DEFAULT_START_Y                  0


/**
 * Set voc config dictionary
 *
 * @param path
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_voc_config_dictionary(char* path);

/**
 * Load VOC config
 *
 * @param vocInfo
 */
void load_voc_config(VOC_INFO_T* vocInfo);



#endif //SDK_VOC_CONFIG_UTILS_H
