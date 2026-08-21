//
// Created by meimei on 2026/5/5.
//

#include <stdio.h>
#include <string.h>

#include "include/image_utils.h"

#include "../../../../../vtcs_root_leipzig/include/vmf/video_buf.h"
#include "../log/include/log.h"
#include "../include/yuv_utils.h"
#include "../include/bgra8888_utils.h"


/****************************************************/
/**               Image Format Type                **/
/****************************************************/
static const char* IMAGE_FORMAT_TYPE_STRING[] = {
        "NONE",
        "YUV",
        "BGRA8888"
};

/**
 * Image format type to string
 *
 * @param type
 *
 * @return [const char*]
 */
const char* image_format_type_to_string(IMAGE_FORMAT_TYPE type) {
    if (type >= sizeof(IMAGE_FORMAT_TYPE_STRING) / sizeof(char*)) {
        return "UNKNOWN_IMAGE_FORMAT_TYPE";
    }
    return IMAGE_FORMAT_TYPE_STRING[type];
}

/**
 * Image config info to string
 *
 * @param imageConfigInfo
 *
 * @return [const char*]
 */
const char* image_config_info_to_string(IMAGE_CONFIG_INFO_T imageConfigInfo) {
    static char stringBuffer[512];
    snprintf(stringBuffer, sizeof(stringBuffer),
             "Format: %s, File path: %s, Buffer: %p, Width: %d, Height: %d, X: %d, Y:%d",
             image_format_type_to_string(imageConfigInfo.formatType),
             imageConfigInfo.filePath,
             imageConfigInfo.buffer,
             imageConfigInfo.width,
             imageConfigInfo.height,
             imageConfigInfo.x,
             imageConfigInfo.y);
    return stringBuffer;
}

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
               int y) {
    int ret = 0;
    imageConfigInfo->filePath = (char *)filePath;
    imageConfigInfo->width    = width;
    imageConfigInfo->height   = height;
    imageConfigInfo->x        = x;
    imageConfigInfo->y        = y;

    const char *ext = strrchr(filePath, '.');
    if (ext && strcmp(ext, ".yuv") == 0) {
        imageConfigInfo->formatType = IMAGE_FORMAT_YUV;
        imageConfigInfo->buffer     = load_yuv420_image(imageConfigInfo->filePath,
                                                        imageConfigInfo->width,
                                                        imageConfigInfo->height,
                                                        0);
    } else if (ext && strcmp(ext, ".bgra") == 0) {
        imageConfigInfo->formatType = IMAGE_FORMAT_BGRA8888;
        imageConfigInfo->buffer     = load_bgra8888_image(imageConfigInfo->filePath,
                                                          imageConfigInfo->width,
                                                          imageConfigInfo->height,
                                                          0);
    } else {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Unsupported image format: %s\n", ext ? ext : "(no extension)");
        imageConfigInfo->formatType = IMAGE_FORMAT_NONE;
        imageConfigInfo->buffer     = NULL;
        ret = -1;
    }

    return ret;
}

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
                    void *dst, int dstWidth, int dstHeight, int dstStride) {

    if (image.formatType == IMAGE_FORMAT_YUV) {
        return paste_yuv_image_dma(ptDmaHandle, ptDmaDesc,
                                   image.buffer, image.width, image.height, image.width,
                                   dst, dstWidth, dstHeight, dstStride,
                                   image.x, image.y, 0);

    } else if (image.formatType == IMAGE_FORMAT_BGRA8888) {
        // TODO
        return 0;

    } else {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Unsupported image format: %s\n",
                       image_format_type_to_string(image.formatType));
        return -1;
    }
}