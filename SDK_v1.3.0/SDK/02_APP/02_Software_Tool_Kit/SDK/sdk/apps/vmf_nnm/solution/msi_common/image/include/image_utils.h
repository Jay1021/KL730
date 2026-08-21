//
// Created by meimei on 2026/5/5.
//

#ifndef SDK_IMAGE_UTILS_H
#define SDK_IMAGE_UTILS_H

// DMA
#include "../../../../../vtcs_root_leipzig/include/util/vector_dma.h"

/****************************************************/
/**               Image Format Type                **/
/****************************************************/
typedef enum {
    IMAGE_FORMAT_NONE,
    IMAGE_FORMAT_YUV,
    IMAGE_FORMAT_BGRA8888,
} IMAGE_FORMAT_TYPE;

/****************************************************/
/**            Image Config Information            **/
/****************************************************/
typedef struct {
    IMAGE_FORMAT_TYPE formatType;
    char* filePath;
    char* buffer;
    int width;
    int height;
    int x;
    int y;
} IMAGE_CONFIG_INFO_T;

/**
 * Image format type to string
 *
 * @param type
 *
 * @return [const char*]
 */
const char* image_format_type_to_string(IMAGE_FORMAT_TYPE type);

/**
 * Image config info to string
 *
 * @param imageConfigInfo
 *
 * @return [const char*]
 */
const char* image_config_info_to_string(IMAGE_CONFIG_INFO_T imageConfigInfo);

/**
 * Load image buffer into imageConfigInfo based on file extension.
 * Sets filePath, width, height, formatType, and buffer. Caller is responsible for freeing buffer.
 *
 * @param imageConfigInfo  Output image config.
 * @param filePath         Path to the image file.
 * @param width            Image width in pixels.
 * @param height           Image height in pixels.
 * @param x                Image X position.
 * @param y                Image Y position.
 *
 * @return [int] 0 on success, -1 on failure.
 */
int load_image(IMAGE_CONFIG_INFO_T *imageConfigInfo,
               const char *filePath,
               int width,
               int height,
               int x,
               int y);

/**
 * Paste image onto destination buffer using DMA.
 * Paste position is taken from image.x and image.y.
 *
 * @param ptDmaHandle  DMA handle.
 * @param ptDmaDesc    DMA descriptor.
 * @param image        Source image config (buffer, width, height, x, y, formatType).
 * @param dst          Destination buffer.
 * @param dstWidth     Destination width in pixels.
 * @param dstHeight    Destination height in pixels.
 * @param dstStride    Destination stride in pixels.
 *
 * @return [int] 0 on success, -1 on failure.
 */
int paste_image_dma(VMF_DMA_HANDLE_T *ptDmaHandle, VMF_DMA_DESCRIPTOR_T *ptDmaDesc,
                    IMAGE_CONFIG_INFO_T image,
                    void *dst, int dstWidth, int dstHeight, int dstStride);

#endif //SDK_IMAGE_UTILS_H