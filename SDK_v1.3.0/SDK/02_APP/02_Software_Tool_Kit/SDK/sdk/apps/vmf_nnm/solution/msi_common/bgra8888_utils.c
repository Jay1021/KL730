//
// Created by meimei on 2025/12/8.
//

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>

#include "include/bgra8888_utils.h"
#include "include/file_utils.h"
#include "log/include/log.h"
#include "include/location_utils.h"

// #include "mem_broker.h"
#include "../../../../vtcs_root_leipzig/include/util/mem_broker.h"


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
void* load_bgra8888_image(char* path, int width, int height, int verbose) {
    if (verbose) {
        print_msi_logs(LL_DEBUG, __FILE__, __LINE__, "Load BGRA-8888 image size: %d x %d. \n", width, height);
    }

    // get memory
    const int bufferSize = width * height * 4;
    void* imageBuffer = MemBroker_GetMemory(bufferSize, VMF_ALIGN_TYPE_DEFAULT);
    if (imageBuffer == NULL) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Load BRGA-8888 image failed. Get memory failed.\n");
        goto RETURN;
    }

    // check file exist
    // if (file_exists(path) != 1) {
    //     print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Load pip image (%s) failed. File is not exist. \n", path);
    //     imageBuffer = NULL;
    //     goto RETURN;
    // }

    // load file
    FILE* file = fopen(path, "rb");
    if (file) {
        if (verbose) print_msi_logs(LL_SUCCESS, __FILE__, __LINE__, "Load pip image (%s) succeeded.\n", path);
    } else {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Load BGRA-8888 image failed. Open image (%s) failed.\n", path);
        imageBuffer = NULL;
        goto RETURN;
    }

    int fd = fileno(file);
    if (fd != -1) {
        posix_fadvise(fd, 0, bufferSize, POSIX_FADV_SEQUENTIAL | POSIX_FADV_WILLNEED);
    }

    // read file
    rewind(file);
    const int ret = fread(imageBuffer, 1, bufferSize, file);
    fclose(file);
    if (ret != bufferSize) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Load BGRA-8888 image failed (buffer size != image size).\n", path);
        imageBuffer = NULL;
    }

    RETURN:
    return imageBuffer;
}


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
char* create_bgra8888(int width, int height, int bgra8888Color[4], int verbose) {
    if (verbose) {
        print_msi_logs(LL_DEBUG, __FILE__, __LINE__, "Create BGRA-8888 image size: %d x %d, bgra color: %d, %d, %d, %d. \n",
                        width, height, bgra8888Color[0], bgra8888Color[1], bgra8888Color[2], bgra8888Color[3]);
    }

    // get memory
    const int size = width * height * 4;
    char* bgra8888Buffer = MemBroker_GetMemory(size, VMF_ALIGN_TYPE_DEFAULT);
    if (bgra8888Buffer == NULL) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Create BGRA-8888 failed. Get memory failed.\n");
        goto RETURN;
    }

    memset(bgra8888Buffer, 0, size);
    for (int i = 0; i < width * height; ++i) {
        bgra8888Buffer[i * 4 + 0] = bgra8888Color[0];   // B
        bgra8888Buffer[i * 4 + 1] = bgra8888Color[1];   // G
        bgra8888Buffer[i * 4 + 2] = bgra8888Color[2];   // R
        bgra8888Buffer[i * 4 + 3] = bgra8888Color[3];   // A
    }
    MemBroker_CacheCopyBack(bgra8888Buffer, size);

    RETURN:
    return bgra8888Buffer;
}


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
int paste_bgra8888_dma(VMF_DMA_HANDLE_T* ptDmaHandle, VMF_DMA_DESCRIPTOR_T* ptDmaDesc,
                       char* src, int srcWidth, int srcHeight,
                       char* dst, int dstWidth, int dstHeight,
                       int startX, int startY, int verbose) {
    if (verbose) {
        print_msi_logs(LL_DEBUG, __FILE__, __LINE__,
            "Paste BGRA-8888 image. "
                       "Source addr: %p, width: %d, height: %d. "
                       "Destination addr: %p, width: %d, height: %d, start x: %d, start y: %d. \n",
                       src, srcWidth, srcHeight, dst, dstWidth, dstHeight, startX, startY);
    }
    int ret = -1;
    if (!ptDmaHandle || !ptDmaDesc) goto RETURN;
    if (!src || !dst) goto RETURN;

    // get dma address
    VMF_DMA_ADDR_T dmaAddr;
    memset(&dmaAddr, 0, sizeof(dmaAddr));

    // source
    dmaAddr.dwCopyWidth = srcWidth * 4;
    dmaAddr.dwCopyHeight = srcHeight;
    dmaAddr.pbySrcYPhysAddr = (unsigned char*) MemBroker_GetPhysAddr(src);
    dmaAddr.dwSrcStride = srcWidth * 4;

    // destination
    dmaAddr.pbyDstYPhysAddr = (unsigned char*) MemBroker_GetPhysAddr(dst) + (dstWidth * startY * 4) + (startX * 4);
    dmaAddr.dwDstStride = dstWidth * 4;

    ret = VMF_DMA_Descriptor_Update_Addr(ptDmaDesc, &dmaAddr);
    if (ret != 0) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "DMA descriptor update address [VMF_DMA_Descriptor_Update_Addr] failed (%d) !!!\n", ret);
        goto RETURN;
    }

    ret = VMF_DMA_Setup(ptDmaHandle, &ptDmaDesc, 1);
    if (ret != 0) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "DMA setup [VMF_DMA_Setup] failed (%d) !!!\n", ret);
        goto RETURN;
    }

    ret = VMF_DMA_Process(ptDmaHandle);
    if (ret != 0) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "DMA process [VMF_DMA_Process] failed (%d) !!!\n", ret);
    }

    RETURN:
    return ret;
}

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
void paste_bgra8888(const char* src, int srcWidth, int srcHeight,
                    char* dst, int dstWidth, int dstHeight,
                    int startX, int startY, int verbose) {
    if (verbose) {
        print_msi_logs(LL_DEBUG, __FILE__, __LINE__,
            "Paste BGRA-8888 image. "
                       "Source addr: %p, width: %d, height: %d. "
                       "Destination addr: %p, width: %d, height: %d, start x: %d, start y: %d. \n",
                       src, srcWidth, srcHeight, dst, dstWidth, dstHeight, startX, startY);
    }
    if (!src || !dst) return;

    for (int y = 0; y < srcHeight; y++) {
        int dstRow = startY + y;
        if (dstRow < 0 || dstRow >= dstHeight)
            continue;

        for (int x = 0; x < srcWidth; x++) {
            int dstCol = startX + x;
            if (dstCol < 0 || dstCol >= dstWidth)
                continue;

            int dstIdx = (dstRow * dstWidth + dstCol) * 4;
            int srcIdx = (y * srcWidth + x) * 4;

            dst[dstIdx + 0] = src[srcIdx + 0]; // B
            dst[dstIdx + 1] = src[srcIdx + 1]; // G
            dst[dstIdx + 2] = src[srcIdx + 2]; // R
            dst[dstIdx + 3] = src[srcIdx + 3]; // A
        }
    }
}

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
void blend_bgra8888(const char* src, int srcWidth, int srcHeight,
                    char* dst, int dstWidth, int dstHeight,
                    int startX, int startY, int verbose) {
    if (verbose) {
        print_msi_logs(LL_DEBUG, __FILE__, __LINE__,
            "Paste BGRA-8888 image. "
                       "Source addr: %p, width: %d, height: %d. "
                       "Destination addr: %p, width: %d, height: %d, start x: %d, start y: %d. \n",
                       src, srcWidth, srcHeight, dst, dstWidth, dstHeight, startX, startY);
    }
    if (!src || !dst) return;

    for (int y = 0; y < srcHeight; y++) {
        int dstRow = startY + y;
        if (dstRow < 0 || dstRow >= dstHeight)
            continue;

        for (int x = 0; x < srcWidth; x++) {
            int dstCol = startX + x;
            if (dstCol < 0 || dstCol >= dstWidth)
                continue;

            int dstIdx = (dstRow * dstWidth + dstCol) * 4;
            int srcIdx = (y * srcWidth + x) * 4;

            unsigned char srcB = src[srcIdx + 0];
            unsigned char srcG = src[srcIdx + 1];
            unsigned char srcR = src[srcIdx + 2];
            unsigned char srcA = src[srcIdx + 3];

            /* 完全透明：直接跳過（效能好） */
            if (srcA == 0)
                continue;

            /* 完全不透明：直接覆蓋（效能好） */
            if (srcA == 255) {
                dst[dstIdx + 0] = srcB;
                dst[dstIdx + 1] = srcG;
                dst[dstIdx + 2] = srcR;
                dst[dstIdx + 3] = 255;
                continue;
            }

            unsigned char dstB = dst[dstIdx + 0];
            unsigned char dstG = dst[dstIdx + 1];
            unsigned char dstR = dst[dstIdx + 2];
            unsigned char dstA = dst[dstIdx + 3];

            /* Alpha blending（整數版本，避免 float） */
            int invA = 255 - srcA;

            dst[dstIdx + 0] = (srcB * srcA + dstB * invA) / 255;
            dst[dstIdx + 1] = (srcG * srcA + dstG * invA) / 255;
            dst[dstIdx + 2] = (srcR * srcA + dstR * invA) / 255;
            dst[dstIdx + 3] = srcA + (dstA * invA) / 255;
        }
    }
}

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
void draw_diagonal_line_on_bgra8888_image(void* dst, int dstWidth, int dstHeight,
                                          Point point1, Point point2,
                                          int lineWidth, int bgra8888Color[4]) {
    if (!dst || lineWidth <= 0) {
        return;
    }

    unsigned char* buffer = (unsigned char*)dst;

    int x0 = point1.x;
    int y0 = point1.y;
    int x1 = point2.x;
    int y1 = point2.y;

    int dx = abs(x1 - x0);
    int dy = abs(y1 - y0);

    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;

    int err = dx - dy;
    int half = lineWidth / 2;

    while (1) {
        /* draw thickness */
        for (int ty = -half; ty <= half; ++ty) {
            for (int tx = -half; tx <= half; ++tx) {
                int px = x0 + tx;
                int py = y0 + ty;

                if (px >= 0 && px < dstWidth &&
                    py >= 0 && py < dstHeight) {

                    unsigned char* p =
                            buffer + (py * dstWidth + px) * 4;

                    p[0] = (unsigned char)bgra8888Color[0]; // B
                    p[1] = (unsigned char)bgra8888Color[1]; // G
                    p[2] = (unsigned char)bgra8888Color[2]; // R
                    p[3] = (unsigned char)bgra8888Color[3]; // A
                }
            }
        }

        if (x0 == x1 && y0 == y1) {
            break;
        }

        int e2 = err << 1;

        if (e2 > -dy) {
            err -= dy;
            x0 += sx;
        }
        if (e2 < dx) {
            err += dx;
            y0 += sy;
        }
    }
}

/**
 * BGRA888 image buffer rotate 90
 *
 * @param src
 * @param dst
 * @param width
 * @param height
 */
void bgra8888_image_rotate_90(const char* src, char* dst, int width, int height) {
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int srcIndex = (y * width + x) * 4;
            int dstX = height - 1 - y;
            int dstY = x;
            int dstIndex = (dstY * height + dstX) * 4;

            dst[dstIndex + 0] = src[srcIndex + 0]; // B
            dst[dstIndex + 1] = src[srcIndex + 1]; // G
            dst[dstIndex + 2] = src[srcIndex + 2]; // R
            dst[dstIndex + 3] = src[srcIndex + 3]; // A
        }
    }
}
