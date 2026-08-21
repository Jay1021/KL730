//
// Created by meimei on 2025/12/8.
//

#ifndef SDK_WARNING_ICON_UTILS_H
#define SDK_WARNING_ICON_UTILS_H

#include "icon_utils.h"

// DMA
#include "../../../../vtcs_root_leipzig/include/util/vector_dma.h"

#define WARNING_ICON_TYPE_NUM        28

/****************************************************/
/**                   Icon Type                    **/
/****************************************************/
typedef enum {
    WARNING_ICON_TYPE_NONE,

    /**************************************/
    /**              BIKE                **/
    /**************************************/
    WARNING_ICON_TYPE_BIKE_RED_LEFT,
    WARNING_ICON_TYPE_BIKE_RED_RIGHT,
    WARNING_ICON_TYPE_BIKE_YELLOW_LEFT,
    WARNING_ICON_TYPE_BIKE_YELLOW_RIGHT,
    WARNING_ICON_TYPE_TURN_BIKE_LEFT,
    WARNING_ICON_TYPE_TURN_BIKE_RIGHT,

    /**************************************/
    /**              BIKE                **/
    /**************************************/
    WARNING_ICON_TYPE_CAR_RED_LEFT,
    WARNING_ICON_TYPE_CAR_RED_RIGHT,
    WARNING_ICON_TYPE_CAR_YELLOW_LEFT,
    WARNING_ICON_TYPE_CAR_YELLOW_RIGHT,
    WARNING_ICON_TYPE_TURN_CAR_LEFT,
    WARNING_ICON_TYPE_TURN_CAR_RIGHT,

    /**************************************/
    /**              PEOPLE              **/
    /**************************************/
    WARNING_ICON_TYPE_PEOPLE_RED_LEFT,
    WARNING_ICON_TYPE_PEOPLE_RED_RIGHT,
    WARNING_ICON_TYPE_PEOPLE_YELLOW_LEFT,
    WARNING_ICON_TYPE_PEOPLE_YELLOW_RIGHT,
    WARNING_ICON_TYPE_TURN_PEOPLE_LEFT,
    WARNING_ICON_TYPE_TURN_PEOPLE_RIGHT,

    /**************************************/
    /**              SCOOTER             **/
    /**************************************/
    WARNING_ICON_TYPE_SCOOTER_RED_LEFT,
    WARNING_ICON_TYPE_SCOOTER_RED_RIGHT,
    WARNING_ICON_TYPE_SCOOTER_YELLOW_LEFT,
    WARNING_ICON_TYPE_SCOOTER_YELLOW_RIGHT,
    WARNING_ICON_TYPE_TURN_SCOOTER_LEFT,
    WARNING_ICON_TYPE_TURN_SCOOTER_RIGHT,

    /**************************************/
    /**              WARNING             **/
    /**************************************/
    WARNING_ICON_TYPE_WARNING_RED_LEFT,
    WARNING_ICON_TYPE_WARNING_RED_RIGHT,
    WARNING_ICON_TYPE_WARNING_YELLOW_LEFT,
    WARNING_ICON_TYPE_WARNING_YELLOW_RIGHT,
} WARNING_ICON_TYPE;


/**
 * Icon type to string
 *
 * @param iconType
 *
 * @return [const char*]
 */
const char* warning_icon_type_to_string(WARNING_ICON_TYPE iconType);


/****************************************************/
/**         Warning Icon Config Information        **/
/****************************************************/
typedef struct {
    WARNING_ICON_TYPE type;
    const char* configTag;
    ICON_CONFIG_INFO_T icon;
//    char* iconPath;
//    char* buffer;
//    int width;
//    int height;
//    int x;
//    int y;
} WARNING_ICON_CONFIG_INFO_T;


/**
 * Load warning icon
 *
 * @param configPath
 * @param warningIconConfig
 */
void load_warning_icon(char* configPath,
                       WARNING_ICON_CONFIG_INFO_T warningIconConfig[],
                       int verbose);

/**
 * Get warning icon
 *
 * @param warningIconConfig
 * @param type
 *
 * @return [ICON_CONFIG_INFO_T*]
 */
WARNING_ICON_CONFIG_INFO_T* get_warning_icon(WARNING_ICON_CONFIG_INFO_T warningIconConfig[],
                                             WARNING_ICON_TYPE type);

/**
 * Release warning icon utils
 *
 * @param warningIconConfig
 */
void release_warning_icon_utils(WARNING_ICON_CONFIG_INFO_T warningIconConfig[]);

#endif //SDK_WARNING_ICON_UTILS_H
