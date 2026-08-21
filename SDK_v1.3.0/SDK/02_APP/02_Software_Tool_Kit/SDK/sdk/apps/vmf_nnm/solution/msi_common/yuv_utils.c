//
// Created by meimei on 2025/12/8.
//

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <math.h>

#include "include/yuv_utils.h"
#include "include/location_utils.h"
#include "include/math_utils.h"
#include "log/include/log.h"

#include "../../../../vtcs_root_leipzig/include/util/vector_dma.h"
#include "../../../../vtcs_root_leipzig/include/util/mem_broker.h"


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
void *load_yuv420_image(char *path, int width, int height, int verbose) {
    if (verbose) {
        print_msi_logs(LL_DEBUG, __FILE__, __LINE__, "Load YUV420 image size: %d x %d.\n", width, height);
    }

    const int bufferSize = width * height * 3 / 2;
    void *imageBuffer = MemBroker_GetMemory(bufferSize, VMF_ALIGN_TYPE_DEFAULT);
    if (imageBuffer == NULL) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Load YUV420 image failed. Get memory failed.\n");
        goto RETURN;
    }

    FILE *file = fopen(path, "rb");
    if (file) {
        if (verbose) print_msi_logs(LL_SUCCESS, __FILE__, __LINE__, "Open YUV420 image (%s) succeeded.\n", path);
    } else {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Load YUV420 image failed. Open image (%s) failed.\n", path);
        imageBuffer = NULL;
        goto RETURN;
    }

    int fd = fileno(file);
    if (fd != -1) {
        posix_fadvise(fd, 0, bufferSize, POSIX_FADV_SEQUENTIAL | POSIX_FADV_WILLNEED);
    }

    rewind(file);
    const int ret = fread(imageBuffer, 1, bufferSize, file);
    fclose(file);
    if (ret != bufferSize) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Load YUV420 image failed (buffer size != image size).\n");
        imageBuffer = NULL;
    }

    RETURN:
    return imageBuffer;
}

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
                       int width, int height, unsigned char yuvColor[3], int verbose) {
    if (verbose) {
        print_logs(LL_DEBUG, true,
                   "Create yuv image. Size: %d x %d. YUV color: %u, %u, %u.\n",
                   width, height, yuvColor[0], yuvColor[1], yuvColor[2]);
    }

    void* dst = NULL;
    int ret = 0;

    int bufferLength = width * height * 1.5;
    dst = MemBroker_GetMemory(bufferLength, VMF_ALIGN_TYPE_DEFAULT);
    if (dst == NULL) {
        print_logs(LL_ERROR, true, "Create yuv image error. Get memory failed.\n");
        goto RETURN;
    }
    MemBroker_CacheFlush(dst, bufferLength);

    //step 1a: create a DMA Descriptor with specified DMA mode
    VMF_DMA_2DCF_INIT_T init;
    memset(&init, 0, sizeof(init));
    init.dwProcessCbCr = 1;
    init.abyColors[0] = yuvColor[0];
    init.abyColors[1] = yuvColor[1];
    init.abyColors[2] = yuvColor[2];
    VMF_DMA_DESCRIPTOR_T* pDesc = VMF_DMA_Descriptor_Create(CONSTANT_FILLING, &init);

    //step 2: update source and destination address
    VMF_DMA_ADDR_T dma_addr;
    memset(&dma_addr, 0, sizeof(VMF_DMA_ADDR_T));
    //configure the start address of the top-left corner of the block
    int stride = width;

    dma_addr.dwCopyWidth = width;
    dma_addr.dwCopyHeight = height;
    dma_addr.pbyDstYPhysAddr = (unsigned char*) MemBroker_GetPhysAddr(dst);
    dma_addr.pbyDstCbPhysAddr = dma_addr.pbyDstYPhysAddr + width * height;
    dma_addr.pbyDstCrPhysAddr = dma_addr.pbyDstCbPhysAddr + width * height / 4;
    dma_addr.dwDstStride = stride;
    ret |= VMF_DMA_Descriptor_Update_Addr(pDesc, &dma_addr);

    //step 3b: sets the descriptor for the DMA handle
    ret |= VMF_DMA_Setup(ptDmaHandle, &pDesc, 1);
    //step 4: start processing;
    ret |= VMF_DMA_Process(ptDmaHandle);
    //step 5: free dma descriptor
    VMF_DMA_Descriptor_Destroy(pDesc);

    if (verbose) {
        if (ret == 0) print_logs(LL_DEBUG, true, "Create yuv image succeeded.\n");
        else {
            print_logs(LL_ERROR, true, "Create yuv image failed.\n");
            dst = NULL;
        }
    }
    RETURN:
    return dst;
}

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
                         int dstStartX, int dstStartY, int verbose) {
    if (verbose) {
        if (srcOffset == NULL) {
            print_logs(LL_DEBUG, true,
                       "[%s] Crop paste yuv image. "
                       "\n  Source addr: %p, width: %d, height: %d, stride: %d, offset: NULL. "
                       "\n  Destination addr: %p, width: %d, height: %d, stride: %d. "
                       "\n  Crop start x: %d, start y: %d, width: %d, height: %d. "
                       "\n  Destination start x: %d, y: %d. \n",
                       __FUNCTION__,
                       src, srcWidth, srcHeight, srcStride,
                       dst, dstWidth, dstHeight, dstStride,
                       cropStartX, cropStartY, cropWidth, cropHeight,
                       dstStartX, dstStartY);
        } else {
            print_logs(LL_DEBUG, true,
                       "[%s] Crop paste yuv image. "
                       "\n  Source addr: %p, width: %d, height: %d, stride: %d, offset: [%d, %d, %d]. "
                       "\n  Destination addr: %p, width: %d, height: %d, stride: %d. "
                       "\n  Crop start x: %d, start y: %d, width: %d, height: %d. "
                       "\n  Destination start x: %d, y: %d. \n",
                       __FUNCTION__,
                       src, srcWidth, srcHeight, srcStride, srcOffset[0], srcOffset[1], srcOffset[2],
                       dst, dstWidth, dstHeight, dstStride,
                       cropStartX, cropStartY, cropWidth, cropHeight,
                       dstStartX, dstStartY);
        }
    }

    int ret = 0;
    if (cropStartX < 0 || cropStartY < 0 || cropStartX + cropWidth > srcWidth || cropStartY + cropHeight > srcHeight) {
        print_logs(LL_ERROR, true,
                   "[%s] Crop area over the source!!! "
                   "source size: %d x %d, crop area top: (%d, %d), bottom: (%d, %d)\n",
                   __FUNCTION__, srcWidth, srcHeight, cropStartX, cropStartY, cropStartX + cropWidth, cropStartY + cropHeight);
        ret = -1;
        goto RETURN;
    }
    if (dstStartX < 0 || dstStartY < 0 || dstStartX + cropWidth > dstWidth || dstStartY + cropHeight > dstHeight) {
        print_logs(LL_ERROR, true,
                   "[%s] Destination area over the destination!!! "
                   "destination size: %d x %d, destination area top: (%d, %d), bottom: (%d, %d)\n",
                   __FUNCTION__, dstWidth, dstHeight, dstStartX, dstStartY, dstStartX + cropWidth, dstStartY + cropHeight);
        ret = -1;
        goto RETURN;
    }

    VMF_DMA_ADDR_T dma_addr;
    memset(&dma_addr, 0, sizeof(VMF_DMA_ADDR_T));

    // source
    dma_addr.dwCopyWidth = cropWidth;
    dma_addr.dwCopyHeight = cropHeight;
    dma_addr.dwSrcStride = srcStride;
    if (srcOffset == NULL) {
        int srcYOffset = srcStride * cropStartY + cropStartX;
        int srcCbOffset = srcStride * srcHeight + (cropStartY / 2) * (srcStride / 2) + (cropStartX / 2);
        int srcCrOffset = srcStride * srcHeight + (srcStride / 2) * (srcHeight / 2) + (cropStartY / 2) * (srcStride / 2) + (cropStartX / 2);
        dma_addr.pbySrcYPhysAddr = (unsigned char*) MemBroker_GetPhysAddr(src) + srcYOffset;
        dma_addr.pbySrcCbPhysAddr = (unsigned char*) MemBroker_GetPhysAddr(src) + srcCbOffset;
        dma_addr.pbySrcCrPhysAddr = (unsigned char*) MemBroker_GetPhysAddr(src) + srcCrOffset;
    } else {
        int srcYOffset = srcOffset[0] + srcStride * cropStartY + cropStartX;
        int srcCbOffset = srcOffset[1] + (srcStride * cropStartY / 4) + cropStartX / 2;
        int srcCrOffset = srcOffset[2] + (srcStride * cropStartY / 4) + cropStartX / 2;
        dma_addr.pbySrcYPhysAddr = (unsigned char*) MemBroker_GetPhysAddr(src) + srcYOffset;
        dma_addr.pbySrcCbPhysAddr = (unsigned char*) MemBroker_GetPhysAddr(src) + srcCbOffset;
        dma_addr.pbySrcCrPhysAddr = (unsigned char*) MemBroker_GetPhysAddr(src) + srcCrOffset;
    }

    // destination
    int dstYOffset = dstStride * dstStartY + dstStartX;
    int dstCbOffset = dstStride * dstHeight + (dstStartY / 2) * (dstStride / 2) + (dstStartX / 2);
    int dstCrOffset = dstStride * dstHeight + (dstStride / 2) * (dstHeight / 2) + (dstStartY / 2) * (dstStride / 2) + (dstStartX / 2);
    dma_addr.pbyDstYPhysAddr = (unsigned char*) MemBroker_GetPhysAddr(dst) + dstYOffset;
    dma_addr.pbyDstCbPhysAddr = (unsigned char*) MemBroker_GetPhysAddr(dst) + dstCbOffset;
    dma_addr.pbyDstCrPhysAddr = (unsigned char*) MemBroker_GetPhysAddr(dst) + dstCrOffset;
    dma_addr.dwDstStride = dstStride;

    ret |= VMF_DMA_Descriptor_Update_Addr(ptDmaDesc, &dma_addr);
    ret |= VMF_DMA_Setup(ptDmaHandle, &ptDmaDesc, 1);
    ret |= VMF_DMA_Process(ptDmaHandle);

    RETURN:
    return ret;
}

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
                        int dstStartX, int dstStartY, int verbose) {
    if (verbose) {
        print_msi_logs(LL_DEBUG, __FILE__, __LINE__,
                       "Paste YUV image."
                       "\n  Source addr: %p, width: %d, height: %d, stride: %d."
                       "\n  Destination addr: %p, width: %d, height: %d, stride: %d."
                       "\n  Destination start x: %d, y: %d.\n",
                       src, srcWidth, srcHeight, srcStride,
                       dst, dstWidth, dstHeight, dstStride,
                       dstStartX, dstStartY);
    }

    int ret = 0;
    if (dstStartX < 0 || dstStartY < 0 ||
        dstStartX + srcWidth > dstWidth || dstStartY + srcHeight > dstHeight) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__,
                       "Destination area over the destination!!! "
                       "destination size: %d x %d, paste area top: (%d, %d), bottom: (%d, %d)\n",
                       dstWidth, dstHeight,
                       dstStartX, dstStartY, dstStartX + srcWidth, dstStartY + srcHeight);
        ret = -1;
        goto RETURN;
    }

    VMF_DMA_ADDR_T dma_addr;
    memset(&dma_addr, 0, sizeof(VMF_DMA_ADDR_T));

    // source (full image from origin)
    int srcCbOffset = srcStride * srcHeight;
    int srcCrOffset = srcStride * srcHeight + (srcStride / 2) * (srcHeight / 2);
    dma_addr.dwCopyWidth      = srcWidth;
    dma_addr.dwCopyHeight     = srcHeight;
    dma_addr.dwSrcStride      = srcStride;
    dma_addr.pbySrcYPhysAddr  = (unsigned char *) MemBroker_GetPhysAddr(src);
    dma_addr.pbySrcCbPhysAddr = (unsigned char *) MemBroker_GetPhysAddr(src) + srcCbOffset;
    dma_addr.pbySrcCrPhysAddr = (unsigned char *) MemBroker_GetPhysAddr(src) + srcCrOffset;

    // destination
    int dstYOffset  = dstStride * dstStartY + dstStartX;
    int dstCbOffset = dstStride * dstHeight + (dstStartY / 2) * (dstStride / 2) + (dstStartX / 2);
    int dstCrOffset = dstStride * dstHeight + (dstStride / 2) * (dstHeight / 2) + (dstStartY / 2) * (dstStride / 2) + (dstStartX / 2);
    dma_addr.pbyDstYPhysAddr  = (unsigned char *) MemBroker_GetPhysAddr(dst) + dstYOffset;
    dma_addr.pbyDstCbPhysAddr = (unsigned char *) MemBroker_GetPhysAddr(dst) + dstCbOffset;
    dma_addr.pbyDstCrPhysAddr = (unsigned char *) MemBroker_GetPhysAddr(dst) + dstCrOffset;
    dma_addr.dwDstStride      = dstStride;

    ret |= VMF_DMA_Descriptor_Update_Addr(ptDmaDesc, &dma_addr);
    ret |= VMF_DMA_Setup(ptDmaHandle, &ptDmaDesc, 1);
    ret |= VMF_DMA_Process(ptDmaHandle);

    RETURN:
    return ret;
}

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
                    int dstStartX, int dstStartY, int verbose) {
    if (verbose) {
        print_msi_logs(LL_DEBUG, __FILE__, __LINE__,
                       "Paste YUV image (CPU)."
                       "\n  Source addr: %p, width: %d, height: %d, stride: %d."
                       "\n  Destination addr: %p, width: %d, height: %d, stride: %d."
                       "\n  Destination start x: %d, y: %d.\n",
                       src, srcWidth, srcHeight, srcStride,
                       dst, dstWidth, dstHeight, dstStride,
                       dstStartX, dstStartY);
    }

    if (dstStartX < 0 || dstStartY < 0 ||
        dstStartX + srcWidth > dstWidth || dstStartY + srcHeight > dstHeight) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__,
                       "Destination area over the destination!!! "
                       "destination size: %d x %d, paste area top: (%d, %d), bottom: (%d, %d)\n",
                       dstWidth, dstHeight,
                       dstStartX, dstStartY, dstStartX + srcWidth, dstStartY + srcHeight);
        return -1;
    }

    unsigned char *pSrc = (unsigned char *) src;
    unsigned char *pDst = (unsigned char *) dst;

    // Y plane
    unsigned char *srcY = pSrc;
    unsigned char *dstY = pDst + dstStride * dstStartY + dstStartX;
    for (int row = 0; row < srcHeight; row++) {
        memcpy(dstY + row * dstStride, srcY + row * srcStride, srcWidth);
    }

    // Cb plane (packed: stride = srcStride/2)
    unsigned char *srcCb = pSrc + srcStride * srcHeight;
    unsigned char *dstCb = pDst + dstStride * dstHeight
                         + (dstStartY / 2) * (dstStride / 2) + (dstStartX / 2);
    for (int row = 0; row < srcHeight / 2; row++) {
        memcpy(dstCb + row * (dstStride / 2), srcCb + row * (srcStride / 2), srcWidth / 2);
    }

    // Cr plane (packed: stride = srcStride/2)
    unsigned char *srcCr = pSrc + srcStride * srcHeight + (srcStride / 2) * (srcHeight / 2);
    unsigned char *dstCr = pDst + dstStride * dstHeight
                         + (dstStride / 2) * (dstHeight / 2)
                         + (dstStartY / 2) * (dstStride / 2) + (dstStartX / 2);
    for (int row = 0; row < srcHeight / 2; row++) {
        memcpy(dstCr + row * (dstStride / 2), srcCr + row * (srcStride / 2), srcWidth / 2);
    }

    return 0;
}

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
                                    int verbose) {
    Point upperLeftPoint = {
            (box.upperLeftPoint.x < 0) ? 0 : CLAMP_MAX(box.upperLeftPoint.x, dstWidth - lineWidth),
            (box.upperLeftPoint.y < 0) ? 0 : CLAMP_MAX(box.upperLeftPoint.y, dstHeight - lineWidth)
    };
    Point lowerRightPoint = {
            (box.lowerRightPoint.x < 0) ? lineWidth : CLAMP_MAX(box.lowerRightPoint.x, dstWidth),
            (box.lowerRightPoint.y < 0) ? lineWidth : CLAMP_MAX(box.lowerRightPoint.y, dstHeight)
    };

    if (verbose)
        print_logs(LL_ERROR, true,
                   "Draw box: [%d, %d], [%d, %d] >> [%d, %d], [%d, %d]\n",
                   box.upperLeftPoint.x, box.upperLeftPoint.y, box.lowerRightPoint.x, box.lowerRightPoint.y,
                   upperLeftPoint.x, upperLeftPoint.y, lowerRightPoint.x, lowerRightPoint.y);

    // top line
    int x = upperLeftPoint.x;
    int y = upperLeftPoint.y;
    int width = lowerRightPoint.x - upperLeftPoint.x;
    width = (width <= 1) ? 2 : width;
    int height = lineWidth;
    void* line = create_yuv_image(ptDmaHandle, width, height, yuvColor, verbose);
    if (line) {
        crop_paste_yuv_image(ptDmaHandle, ptDmaDesc,
                             line, width, height, width, NULL,
                             dst, dstWidth, dstHeight, dstStride,
                             0, 0, width, height,
                             x, y, verbose);
    }

    // bottom line
    x = upperLeftPoint.x;
    y = lowerRightPoint.y - lineWidth;
    if (line) {
        crop_paste_yuv_image(ptDmaHandle, ptDmaDesc,
                             line, width, height, width, NULL,
                             dst, dstWidth, dstHeight, dstStride,
                             0, 0, width, height,
                             x, y, verbose);
    }
    MemBroker_FreeMemory(line);

    // left line
    x = upperLeftPoint.x;
    y = upperLeftPoint.y;
    width = lineWidth;
    height = lowerRightPoint.y - upperLeftPoint.y;
    height = (height <= 1) ? 2 : height;
    line = create_yuv_image(ptDmaHandle, width, height, yuvColor, verbose);
    if (line) {
        crop_paste_yuv_image(ptDmaHandle, ptDmaDesc,
                             line, width, height, width, NULL,
                             dst, dstWidth, dstHeight, dstStride,
                             0, 0, width, height,
                             x, y, verbose);
    }

    // right line
    x = lowerRightPoint.x - lineWidth;
    y = upperLeftPoint.y;
    if (line) {
        crop_paste_yuv_image(ptDmaHandle, ptDmaDesc,
                             line, width, height, width, NULL,
                             dst, dstWidth, dstHeight, dstStride,
                             0, 0, width, height,
                             x, y, verbose);
    }
    MemBroker_FreeMemory(line);
}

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
                                     int lineWidth, unsigned char yuvColor[3]) {
    char* yStartAddr = dst;
    char* uStartAddr = yStartAddr + dstWidth * dstHeight;
    char* vStartAddr = uStartAddr + (dstWidth / 2) * (dstHeight / 2);

    int dx = abs(point2.x - point1.x), sx = point1.x < point2.x ? 1 : -1;
    int dy = -abs(point2.y - point1.y), sy = point1.y < point2.y ? 1 : -1;
    int err = dx + dy, e2;

    while (1) {
        for (int yy = -lineWidth / 2; yy <= lineWidth / 2; yy++) {
            for (int xx = -lineWidth / 2; xx <= lineWidth / 2; xx++) {
                int px = point1.x + xx;
                int py = point1.y + yy;
                if (px < 0 || py < 0 || px >= dstWidth || py >= dstHeight)
                    continue;

                yStartAddr[py * dstWidth + px] = yuvColor[0];

                int uv_x = px / 2;
                int uv_y = py / 2;
                uStartAddr[uv_y * (dstWidth / 2) + uv_x] = yuvColor[1];
                vStartAddr[uv_y * (dstWidth / 2) + uv_x] = yuvColor[2];
            }
        }

        if (point1.x == point2.x && point1.y == point2.y) break;
        e2 = 2 * err;
        if (e2 >= dy) { err += dy; point1.x += sx; }
        if (e2 <= dx) { err += dx; point1.y += sy; }
    }
}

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
                              unsigned char fillColor[3]) {
    unsigned char* yPlane = (unsigned char*)dst;
    unsigned char* uPlane = yPlane + dstWidth * dstHeight;
    unsigned char* vPlane = uPlane + (dstWidth / 2) * (dstHeight / 2);

    float outerR = (float)radius;
    float innerR = (float)(radius - lineWidth);

    for (int py = center.y - radius - 1; py <= center.y + radius + 1; py++) {
        if (py < 0 || py >= dstHeight) continue;
        for (int px = center.x - radius - 1; px <= center.x + radius + 1; px++) {
            if (px < 0 || px >= dstWidth) continue;

            float dx   = (float)(px - center.x);
            float dy   = (float)(py - center.y);
            float dist = sqrtf(dx * dx + dy * dy);

            // Outer edge: alpha fades from 1 (dist = outerR-0.5) to 0 (dist = outerR+0.5)
            float alpha = outerR + 0.5f - dist;
            if (alpha <= 0.0f) continue;
            if (alpha > 1.0f) alpha = 1.0f;

            // Select color: border or fill, with smooth blend at the inner boundary
            unsigned char r[3];
            if (innerR <= 0.0f || dist >= innerR + 0.5f) {
                r[0] = borderColor[0]; r[1] = borderColor[1]; r[2] = borderColor[2];
            } else if (dist < innerR - 0.5f) {
                if (fillColor == NULL) continue;
                r[0] = fillColor[0]; r[1] = fillColor[1]; r[2] = fillColor[2];
            } else {
                // At the border/fill boundary: blend
                float t = dist - (innerR - 0.5f);  // 0=fill side, 1=border side
                if (fillColor == NULL) {
                    alpha *= t;
                    r[0] = borderColor[0]; r[1] = borderColor[1]; r[2] = borderColor[2];
                } else {
                    r[0] = (unsigned char)(borderColor[0] * t + fillColor[0] * (1.0f - t) + 0.5f);
                    r[1] = (unsigned char)(borderColor[1] * t + fillColor[1] * (1.0f - t) + 0.5f);
                    r[2] = (unsigned char)(borderColor[2] * t + fillColor[2] * (1.0f - t) + 0.5f);
                }
            }

            // Alpha blend with existing background
            int iy  = py * dstWidth + px;
            int iuv = (py / 2) * (dstWidth / 2) + (px / 2);
            yPlane[iy]  = (unsigned char)(r[0] * alpha + yPlane[iy]  * (1.0f - alpha) + 0.5f);
            uPlane[iuv] = (unsigned char)(r[1] * alpha + uPlane[iuv] * (1.0f - alpha) + 0.5f);
            vPlane[iuv] = (unsigned char)(r[2] * alpha + vPlane[iuv] * (1.0f - alpha) + 0.5f);
        }
    }
}