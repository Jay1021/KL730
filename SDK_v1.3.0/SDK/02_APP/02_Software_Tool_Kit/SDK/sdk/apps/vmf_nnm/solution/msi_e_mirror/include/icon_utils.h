//
// Created by meimei on 2025/12/9.
//

#ifndef SDK_ICON_UTILS_H
#define SDK_ICON_UTILS_H

// DMA
#include "vector_dma.h"

/****************************************************/
/**                Icon Format Type                **/
/****************************************************/
typedef enum {
    ICON_FORMAT_NONE,
    ICON_FORMAT_YUV,
    ICON_FORMAT_BGRA8888,
} ICON_FORMAT_TYPE;

/****************************************************/
/**             Icon Config Information            **/
/****************************************************/
typedef struct {
    ICON_FORMAT_TYPE formatType;
    char* filePath;
    char* buffer;
    int width;
    int height;
    int x;
    int y;
} ICON_CONFIG_INFO_T;

/**
 * Icon format type to sting
 *
 * @param type
 *
 * @return [const char*]
 */
const char* icon_format_type_to_string(ICON_FORMAT_TYPE type);

/**
 * Icon config info to string
 *
 * @param iconConfigInfo
 *
 * @return [const char*]
 */
const char* icon_config_info_to_string(ICON_CONFIG_INFO_T iconConfigInfo);

/**
 * Location X convert
 *
 * @param height
 * @param startY
 * @param backgroundWidth
 *
 * @return [int]
 */
int location_x_convert(int height,
                       int startY,
                       int backgroundWidth);

/**
 * Location Y convert
 *
 * @param startX
 *
 * @return [int]
 */
int location_y_convert(int startX);

/**
 * Draw icon (using DMA)
 *
 * @param ptDmaHandle
 * @param ptDmaDesc
 * @param icon
 * @param backgroundBuffer
 * @param backgroundWidth
 * @param backgroundHeight
 * @param verbose
 */
void draw_icon_dma(VMF_DMA_HANDLE_T* ptDmaHandle, VMF_DMA_DESCRIPTOR_T* ptDmaDesc,
                   ICON_CONFIG_INFO_T icon,
                   void* backgroundBuffer, int backgroundWidth, int backgroundHeight,
                   int verbose);

/**
 * Draw icon
 *
 * @param ptDmaHandle
 * @param ptDmaDesc
 * @param icon
 * @param backgroundBuffer
 * @param backgroundWidth
 * @param backgroundHeight
 * @param verbose
 */
void draw_icon(ICON_CONFIG_INFO_T icon,
               void* backgroundBuffer, int backgroundWidth, int backgroundHeight,
               int verbose);

#endif //SDK_ICON_UTILS_H
