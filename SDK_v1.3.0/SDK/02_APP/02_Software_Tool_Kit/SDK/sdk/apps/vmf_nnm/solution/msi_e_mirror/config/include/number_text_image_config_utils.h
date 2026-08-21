//
// Created by meimei on 2026/1/9.
//

#ifndef SDK_TEXT_IMAGE_UTILS_H
#define SDK_TEXT_IMAGE_UTILS_H

#include "../../include/icon_utils.h"


#define NUMBER_TEXT_IMAGE_NUM                           11
#define SEARCH_STRING_LENGTH                            256


/***********************************************************************************************/
/**                                             Key                                           **/
/***********************************************************************************************/
#define NUMBER_TEXT_IMAGE_CONFIG_KEY_IMAGE_DIR              "icon:icon_dir"


/****************************************************/
/**            Number Text Image [Root]            **/
/****************************************************/
#define NUMBER_TEXT_IMAGE_CONFIG_0_ROOT_KEY                 "zero"
#define NUMBER_TEXT_IMAGE_CONFIG_1_ROOT_KEY                 "one"
#define NUMBER_TEXT_IMAGE_CONFIG_2_ROOT_KEY                 "two"
#define NUMBER_TEXT_IMAGE_CONFIG_3_ROOT_KEY                 "three"
#define NUMBER_TEXT_IMAGE_CONFIG_4_ROOT_KEY                 "four"
#define NUMBER_TEXT_IMAGE_CONFIG_5_ROOT_KEY                 "five"
#define NUMBER_TEXT_IMAGE_CONFIG_6_ROOT_KEY                 "six"
#define NUMBER_TEXT_IMAGE_CONFIG_7_ROOT_KEY                 "seven"
#define NUMBER_TEXT_IMAGE_CONFIG_8_ROOT_KEY                 "eight"
#define NUMBER_TEXT_IMAGE_CONFIG_9_ROOT_KEY                 "nine"
#define NUMBER_TEXT_IMAGE_CONFIG_DOT_ROOT_KEY               "dot"


/****************************************************/
/**                Number Text Image               **/
/****************************************************/
#define NUMBER_TEXT_IMAGE_CONFIG_KEY_NAME                   "name"
#define NUMBER_TEXT_IMAGE_CONFIG_KEY_WIDTH                  "width"
#define NUMBER_TEXT_IMAGE_CONFIG_KEY_HEIGHT                 "height"



/***********************************************************************************************/
/**                                           Default                                         **/
/***********************************************************************************************/
/****************************************************/
/**                Number Text Image               **/
/****************************************************/
#define NUMBER_TEXT_IMAGE_CONFIG_DEFAULT_WIDTH              0
#define NUMBER_TEXT_IMAGE_CONFIG_DEFAULT_HEIGHT             0



/****************************************************/
/**             Number Text Image Type             **/
/****************************************************/
typedef enum {
    NUMBER_TEXT_IMAGE_TYPE_0,
    NUMBER_TEXT_IMAGE_TYPE_1,
    NUMBER_TEXT_IMAGE_TYPE_2,
    NUMBER_TEXT_IMAGE_TYPE_3,
    NUMBER_TEXT_IMAGE_TYPE_4,
    NUMBER_TEXT_IMAGE_TYPE_5,
    NUMBER_TEXT_IMAGE_TYPE_6,
    NUMBER_TEXT_IMAGE_TYPE_7,
    NUMBER_TEXT_IMAGE_TYPE_8,
    NUMBER_TEXT_IMAGE_TYPE_9,
    NUMBER_TEXT_IMAGE_TYPE_DOT,
} NUMBER_TEXT_IMAGE_TYPE;

/**
 * Number text image type to string
 *
 * @param type
 *
 * @return [const char*]
 */
const char* number_text_image_type_to_string(NUMBER_TEXT_IMAGE_TYPE type);


/****************************************************/
/**          Number Text Image Information         **/
/****************************************************/
typedef struct {
    NUMBER_TEXT_IMAGE_TYPE type;
    ICON_CONFIG_INFO_T icon;
} NUMBER_TEXT_IMAGE_CONFIG_INFO_T;


/**
 * Set number text image config dictionary
 *
 * @param path
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_number_text_image_config_dictionary(char* path);

/**
 * Load number text image config
 *
 * @param numberTextImageConfig
 */
void load_number_text_image_config(NUMBER_TEXT_IMAGE_CONFIG_INFO_T numberTextImageConfig[]);

/**
 * Release number text image config
 *
 * @param numberTextImageConfig
 */
void release_number_text_image_config(NUMBER_TEXT_IMAGE_CONFIG_INFO_T numberTextImageConfig[]);



#endif //SDK_TEXT_IMAGE_UTILS_H
