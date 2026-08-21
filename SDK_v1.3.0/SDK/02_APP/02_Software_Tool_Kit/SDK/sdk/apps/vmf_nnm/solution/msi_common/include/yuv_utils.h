//
// Created by meimei on 2025/12/8.
//

#ifndef SDK_YUV_UTILS_H
#define SDK_YUV_UTILS_H

#include "location_utils.h"

// DMA
// #include "vector_dma.h"
#include "../../../../vtcs_root_leipzig/include/util/vector_dma.h"

/**
 * Load YUV420 image from file into a memory buffer.
 *
 * @param path     Path to the raw YUV420 file.
 * @param width    Image width in pixels.
 * @param height   Image height in pixels.
 * @param verbose  Non-zero to enable debug logging.
 *
 * @return  Pointer to the allocated buffer on success, NULL on failure.
 */
void *load_yuv420_image(char *path, int width, int height, int verbose);

/**
 * Create YUV image
 *
 * @param ptDmaHandle
 * @param width
 * @param height
 * @param yuvColor
 * @param verbose
 *
 * @return [void*]
 */
void* create_yuv_image(VMF_DMA_HANDLE_T* ptDmaHandle,
                       int width, int height, unsigned char yuvColor[3], int verbose);

/**
 * Crop paste yuv image
 *
 * @param ptDmaHandle
 * @param ptDmaDesc
 * @param src
 * @param srcWidth
 * @param srcHeight
 * @param srcStride
 * @param srcOffset
 * @param dst
 * @param dstWidth
 * @param dstHeight
 * @param dstStride
 * @param cropStartX
 * @param cropStartY
 * @param cropWidth
 * @param cropHeight
 * @param dstStartX
 * @param dstStartY
 * @param verbose
 *
 * @return  0: Success
 *         -1: Fail
 */
int crop_paste_yuv_image(VMF_DMA_HANDLE_T* ptDmaHandle, VMF_DMA_DESCRIPTOR_T* ptDmaDesc,
                         void* src, int srcWidth, int srcHeight, int srcStride, unsigned int srcOffset[3],
                         void* dst, int dstWidth, int dstHeight, int dstStride,
                         int cropStartX, int cropStartY, int cropWidth, int cropHeight,
                         int dstStartX, int dstStartY, int verbose);

/**
 * Paste YUV image onto a destination buffer using DMA (no crop).
 *
 * @param ptDmaHandle  DMA handle.
 * @param ptDmaDesc    DMA descriptor.
 * @param src          Source image buffer.
 * @param srcWidth     Source image width in pixels.
 * @param srcHeight    Source image height in pixels.
 * @param srcStride    Source image stride in pixels.
 * @param dst          Destination image buffer.
 * @param dstWidth     Destination image width in pixels.
 * @param dstHeight    Destination image height in pixels.
 * @param dstStride    Destination image stride in pixels.
 * @param dstStartX    X offset in the destination to paste to.
 * @param dstStartY    Y offset in the destination to paste to.
 * @param verbose      Non-zero to enable debug logging.
 *
 * @return  0: Success
 *         -1: Fail
 */
int paste_yuv_image_dma(VMF_DMA_HANDLE_T *ptDmaHandle, VMF_DMA_DESCRIPTOR_T *ptDmaDesc,
                        void *src, int srcWidth, int srcHeight, int srcStride,
                        void *dst, int dstWidth, int dstHeight, int dstStride,
                        int dstStartX, int dstStartY, int verbose);

/**
 * Paste a packed YUV420 image onto a destination buffer using CPU memcpy (no DMA).
 *
 * @param src          Source image buffer (packed YUV420, UV stride = srcStride/2).
 * @param srcWidth     Source image width in pixels.
 * @param srcHeight    Source image height in pixels.
 * @param srcStride    Source Y-plane stride in pixels.
 * @param dst          Destination image buffer.
 * @param dstWidth     Destination image width in pixels.
 * @param dstHeight    Destination image height in pixels.
 * @param dstStride    Destination Y-plane stride in pixels.
 * @param dstStartX    X offset in the destination to paste to.
 * @param dstStartY    Y offset in the destination to paste to.
 * @param verbose      Non-zero to enable debug logging.
 *
 * @return  0: Success
 *         -1: Fail
 */
int paste_yuv_image(void *src, int srcWidth, int srcHeight, int srcStride,
                    void *dst, int dstWidth, int dstHeight, int dstStride,
                    int dstStartX, int dstStartY, int verbose);

/**
 * Draw bounding box on YUV image
 *
 * @param ptDmaHandle
 * @param ptDmaDesc
 * @param box
 * @param lineWidth
 * @param yuvColor
 * @param dst
 * @param dstWidth
 * @param dstHeight
 * @param dstStride
 * @param verbose
 */
void draw_bounding_box_on_yuv_image(VMF_DMA_HANDLE_T* ptDmaHandle, VMF_DMA_DESCRIPTOR_T* ptDmaDesc,
                                    Box box,
                                    int lineWidth, unsigned char yuvColor[3],
                                    void* dst, int dstWidth, int dstHeight, int dstStride,
                                    int verbose);

/**
 * Draw diagonal line on YUV image
 *
 * @param dst
 * @param dstWidth
 * @param dstHeight
 * @param point1
 * @param point2
 * @param lineWidth
 * @param yuvColor
 */
void draw_diagonal_line_on_yuv_image(void* dst, int dstWidth, int dstHeight,
                                     Point point1, Point point2,
                                     int lineWidth, unsigned char yuvColor[3]);

/**
 * Draw a filled circle on a YUV420 image (CPU, no DMA).
 *
 * @param dst          Destination image buffer (packed YUV420).
 * @param dstWidth     Destination image width in pixels.
 * @param dstHeight    Destination image height in pixels.
 * @param center       Center point of the circle.
 * @param radius       Radius in pixels.
 * @param lineWidth    Border thickness in pixels.
 * @param borderColor  YUV color [Y, U, V] for the border ring.
 * @param fillColor    YUV color [Y, U, V] for the interior, or NULL for no fill.
 */
void draw_circle_on_yuv_image(void* dst, int dstWidth, int dstHeight,
                              Point center, int radius,
                              int lineWidth, unsigned char borderColor[3],
                              unsigned char fillColor[3]);

#endif //SDK_YUV_UTILS_H
