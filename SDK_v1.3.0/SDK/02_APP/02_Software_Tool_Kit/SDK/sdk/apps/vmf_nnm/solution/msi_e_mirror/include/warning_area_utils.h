//
// Created by meimei on 2025/12/19.
//

#ifndef SDK_WARNING_AREA_UTILS_H
#define SDK_WARNING_AREA_UTILS_H

#include "icon_utils.h"
#include "../config/include/warning_area_config_utils.h"
#include "../../msi_common/include/location_utils.h"

// DMA
#include "vector_dma.h"

//
///**
// * Warning area level to string
// *
// * @param level
// *
// * @return [const char*]
// */
//const char* warning_area_level_to_string(WARNING_AREA_LEVEL level);
//
//
///**
// * Load warning area config
// *
// * @param configPath
// * @param warningAreaConfig
// * @param verbose
// */
//void load_warning_area_config(char* configPath,
//                              WARNING_AREA_INFO_T warningAreaConfig[],
//                              int verbose);
//
///**
// * Get warning level
// *
// * @param warningAreaConfig
// * @param box
// *
// * @return [WARNING_AREA_LEVEL]
// */
//WARNING_AREA_LEVEL get_warning_level(WARNING_AREA_INFO_T warningAreaConfig[],
//                                     Box box);
//
/**
 * Draw warning area
 *
 * @param dst
 * @param dstWidth
 * @param dstHeight
 * @param warningAreaConfig
 * @param pointScreenWidth
 * @param pointScreenHeight
 */
void draw_warning_area(void* dst, int dstWidth, int dstHeight,
                       WARNING_AREA_CONFIG_INFO_T warningAreaConfig,
                       int setPointIndex);
//
///**
// * Release warning area utils
// *
// * @param warningAreaConfig
// */
//void release_warning_area_utils(WARNING_AREA_INFO_T warningAreaConfig[]);

#endif //SDK_WARNING_AREA_UTILS_H
