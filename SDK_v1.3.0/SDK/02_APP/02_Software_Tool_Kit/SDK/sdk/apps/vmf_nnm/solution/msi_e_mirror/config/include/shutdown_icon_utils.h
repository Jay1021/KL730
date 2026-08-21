//
// Created by meimei on 2026/4/10.
//

#ifndef SDK_SHUTDOWN_ICON_UTILS_H
#define SDK_SHUTDOWN_ICON_UTILS_H

#include "../../include/icon_utils.h"

#define SHUTDOWN_ICON_TYPE_NUM   12

#define SEARCH_STRING_LENGTH_SDI 512


/****************************************************/
/**                   Icon Type                    **/
/****************************************************/
typedef enum {
    SHUTDOWN_ICON_TYPE_NONE = 0,
    SHUTDOWN_ICON_TYPE_SHUTDOWN_ANIMATION_01,
    SHUTDOWN_ICON_TYPE_SHUTDOWN_ANIMATION_02,
    SHUTDOWN_ICON_TYPE_SHUTDOWN_ANIMATION_03,
    SHUTDOWN_ICON_TYPE_SHUTDOWN_ANIMATION_04,
    SHUTDOWN_ICON_TYPE_SHUTDOWN_ANIMATION_05,
    SHUTDOWN_ICON_TYPE_SHUTDOWN_ANIMATION_06,
    SHUTDOWN_ICON_TYPE_SHUTDOWN_ANIMATION_07,
    SHUTDOWN_ICON_TYPE_SHUTDOWN_ANIMATION_08,
    SHUTDOWN_ICON_TYPE_SHUTDOWN_ANIMATION_09,
    SHUTDOWN_ICON_TYPE_SHUTDOWN_ANIMATION_10,
    SHUTDOWN_ICON_TYPE_SHUTDOWN_ANIMATION_11,
    SHUTDOWN_ICON_TYPE_SHUTDOWN_ANIMATION_12,
} SHUTDOWN_ICON_TYPE_E;


/****************************************************/
/**        Shutdown Icon Config Information        **/
/****************************************************/
typedef struct {
    SHUTDOWN_ICON_TYPE_E  type;
    const char           *configTag;
    ICON_CONFIG_INFO_T    icon;
} SHUTDOWN_ICON_CONFIG_INFO_T;


/***********************************************************************************************/
/**                                       Function Declaration                                 **/
/***********************************************************************************************/
/**
 * Shutdown icon type to string
 *
 * @param type
 *
 * @return [const char*]
 */
const char *shutdown_icon_type_to_string(SHUTDOWN_ICON_TYPE_E type);

/**
 * Load shutdown icon config
 *
 * @param configPath   INI 設定檔路徑
 * @param iconConfig   輸出：icon config 陣列（大小 SHUTDOWN_ICON_TYPE_NUM）
 * @param verbose      是否印詳細 log
 */
void load_shutdown_icon(char *configPath,
                        SHUTDOWN_ICON_CONFIG_INFO_T iconConfig[],
                        int verbose);

/**
 * Get shutdown icon by type
 *
 * @param iconConfig   icon config 陣列
 * @param type         要查詢的 icon type
 *
 * @return [SHUTDOWN_ICON_CONFIG_INFO_T*]  找到回傳指標；找不到回傳 NULL
 */
SHUTDOWN_ICON_CONFIG_INFO_T *get_shutdown_icon(SHUTDOWN_ICON_CONFIG_INFO_T iconConfig[],
                                               SHUTDOWN_ICON_TYPE_E type);

/**
 * Release shutdown icon utils（釋放 buffer 記憶體）
 *
 * @param iconConfig   icon config 陣列
 */
void release_shutdown_icon_utils(SHUTDOWN_ICON_CONFIG_INFO_T iconConfig[]);

#endif //SDK_SHUTDOWN_ICON_UTILS_H