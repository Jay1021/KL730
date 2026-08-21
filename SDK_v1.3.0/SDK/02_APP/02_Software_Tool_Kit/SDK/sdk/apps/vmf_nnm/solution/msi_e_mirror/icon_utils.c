//
// Created by meimei on 2025/12/9.
//

#include <stdio.h>

#include "include/icon_utils.h"

#include "../msi_common/include/bgra8888_utils.h"

// DMA
#include "../../../../vtcs_root_leipzig/include/util/vector_dma.h"


/****************************************************/
/**                Icon Format Type                **/
/****************************************************/
static const char* ICON_FORMAT_TYPE_STRING[] = {
        "NONE",
        "YUV",
        "BGRA8888"
};

/**
 * Icon format type to sting
 *
 * @param type
 *
 * @return [const char*]
 */
const char* icon_format_type_to_string(ICON_FORMAT_TYPE type) {
    if (type >= sizeof(ICON_FORMAT_TYPE_STRING) / sizeof(char*)) {
        return "UNKNOWN_ICON_FORMAT_TYPE";
    }
    return ICON_FORMAT_TYPE_STRING[type];
}

/**
 * Icon config info to string
 *
 * @param iconConfigInfo
 *
 * @return [const char*]
 */
const char* icon_config_info_to_string(ICON_CONFIG_INFO_T iconConfigInfo) {
    static char stringBuffer[512];
    snprintf(stringBuffer, sizeof(stringBuffer),
             "Format: %s, File path: %s, Buffer: %p, Width: %d, Height: %d, X: %d, Y:%d",
             icon_format_type_to_string(iconConfigInfo.formatType),
             iconConfigInfo.filePath,
             iconConfigInfo.buffer,
             iconConfigInfo.width,
             iconConfigInfo.height,
             iconConfigInfo.x,
             iconConfigInfo.y);
    return stringBuffer;
}


/**
 * Location X convert
 *
 * @param height
 * @param startY
 * @param backgroundWidth
 *
 * @return [int]
 */
int location_x_convert(int height, int startY, int backgroundWidth) {
    return backgroundWidth - startY - height;
}

/**
 * Location Y convert
 *
 * @param startX
 *
 * @return [int]
 */
int location_y_convert(int startX) {
    return startX;
}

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
                   int verbose) {
    int x = location_x_convert(icon.height, icon.y, backgroundWidth);
    int y = location_y_convert(icon.x);
    paste_bgra8888_dma(ptDmaHandle, ptDmaDesc,
                       icon.buffer, icon.height, icon.width,
                       backgroundBuffer, backgroundWidth, backgroundHeight,
                       x, y,
                       verbose);
}

/**
 * Draw icon
 *
 * @param icon
 * @param backgroundBuffer
 * @param backgroundWidth
 * @param backgroundHeight
 * @param verbose
 */
//void draw_icon(ICON_CONFIG_INFO_T icon,
//               void* backgroundBuffer, int backgroundWidth, int backgroundHeight,
//               int verbose) {
//    int x = location_x_convert(icon.height, icon.y, backgroundWidth);
//    int y = location_y_convert(icon.x);
//    blend_bgra8888(icon.buffer, icon.height, icon.width,
//                   backgroundBuffer, backgroundWidth, backgroundHeight,
//                   x, y,
//                   verbose);
//}

/**
 * Draw icon
 *
 * @param icon
 * @param backgroundBuffer
 * @param backgroundWidth
 * @param backgroundHeight
 * @param verbose
 */
void draw_icon(ICON_CONFIG_INFO_T icon,
               void* backgroundBuffer, int backgroundWidth, int backgroundHeight,
               int verbose) {
    int x = location_x_convert(icon.height, icon.y, backgroundWidth);
    int y = location_y_convert(icon.x);
    blend_bgra8888(icon.buffer, icon.height, icon.width,
                   backgroundBuffer, backgroundWidth, backgroundHeight,
                   x, y,
                   verbose);
}