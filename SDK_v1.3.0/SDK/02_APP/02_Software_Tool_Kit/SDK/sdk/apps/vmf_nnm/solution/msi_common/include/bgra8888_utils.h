//
// Created by meimei on 2025/12/8.
//

#ifndef SDK_BGRA8888_UTILS_H
#define SDK_BGRA8888_UTILS_H

#include "location_utils.h"

// DMA
// #include "vector_dma.h"
#include "../../../../vtcs_root_leipzig/include/util/vector_dma.h"

/**
 * Load BGRA-8888 image
 *
 * @param path
 * @param width
 * @param height
 * @param verbose
 *
 * @return [void*]
 */
void *load_bgra8888_image(char *path, int width, int height, int verbose);

/**
 * Create BGRA-8888 image buffer
 *
 * @param width
 * @param height
 * @param bgra8888Color
 * @param verbose
 *
 * @return [char*]
 */
char *create_bgra8888(int width, int height, int bgra8888Color[4], int verbose);

/**
 * Paste BGRA-8888 image on BGRA-8888 buffer (Using DMA)
 *
 * @param ptDmaHandle
 * @param ptDmaDesc
 * @param src
 * @param srcWidth
 * @param srcHeight
 * @param dst
 * @param dstWidth
 * @param dstHeight
 * @param startX
 * @param startY
 * @param verbose
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int paste_bgra8888_dma(VMF_DMA_HANDLE_T *ptDmaHandle,
                       VMF_DMA_DESCRIPTOR_T *ptDmaDesc, char *src, int srcWidth,
                       int srcHeight, char *dst, int dstWidth, int dstHeight,
                       int startX, int startY, int verbose);

/**
 * Paste BGRA-8888 image on BGRA-8888 buffer
 *
 * @param src
 * @param srcWidth
 * @param srcHeight
 * @param dst
 * @param dstWidth
 * @param dstHeight
 * @param startX
 * @param startY
 * @param verbose
 */
void paste_bgra8888(const char *src, int srcWidth, int srcHeight, char *dst,
                    int dstWidth, int dstHeight, int startX, int startY,
                    int verbose);

/**
 * Blend BGRA-8888 image on BGRA-8888 buffer
 *
 * @param src
 * @param srcWidth
 * @param srcHeight
 * @param dst
 * @param dstWidth
 * @param dstHeight
 * @param startX
 * @param startY
 * @param verbose
 */
void blend_bgra8888(const char *src, int srcWidth, int srcHeight, char *dst,
                    int dstWidth, int dstHeight, int startX, int startY,
                    int verbose);

/**
 * Draw diagonal line on BGRA-8888 image
 *
 * @param dst
 * @param dstWidth
 * @param dstHeight
 * @param point1
 * @param point2
 * @param lineWidth
 * @param bgra8888Color
 */
void draw_diagonal_line_on_bgra8888_image(void *dst, int dstWidth,
                                          int dstHeight, Point point1,
                                          Point point2, int lineWidth,
                                          int bgra8888Color[4]);

/**
 * BGRA888 image buffer rotate 90
 *
 * @param src
 * @param dst
 * @param width
 * @param height
 */
void bgra8888_image_rotate_90(const char *src, char *dst, int width,
                              int height);

#endif // SDK_BGRA8888_UTILS_H
