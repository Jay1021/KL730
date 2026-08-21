//
// Created by meimei on 2025/11/26.
//

#ifndef SDK_DMA_UTILS_H
#define SDK_DMA_UTILS_H

// DMA
#include "vector_dma.h"

/**
 * Initialize DMA
 *
 * @return [VMF_DMA_HANDLE_T*]
 */
VMF_DMA_HANDLE_T* init_dma();

/**
 * Release DMA
 *
 * @param ptDmaHandle
 *
 * @return  0: Success
 *         -1: Fail
 */
int release_dma(VMF_DMA_HANDLE_T* ptDmaHandle);

/**
 * Create DMA descriptor
 *
 * @param processCbCr
 *
 * @return [VMF_DMA_DESCRIPTOR_T*]
 */
VMF_DMA_DESCRIPTOR_T* create_dma_2d_descriptor(int processCbCr);

/**
 * Destroy DMA descriptor
 * @param ptDmaDesc
 *
 * @return  0: Success#include <ssm_info.h>
 *         -1: Fail
 */
int destroy_dma_descriptor(VMF_DMA_DESCRIPTOR_T* ptDmaDesc);

/**
 * DMA 2D copy
 *
 * @param ptDmaHandle
 * @param ptDmaDesc
 * @param source
 * @param sourceWidth
 * @param sourceHeight
 * @param sourceYStride
 * @param sourceOffset
 * @param dest
 *
 * @return  0: Success
 *         -1: Fail
 */
int dma_2d_copy(VMF_DMA_HANDLE_T* ptDmaHandle, VMF_DMA_DESCRIPTOR_T* ptDmaDesc,
                void* source, int sourceWidth, int sourceHeight, int sourceYStride, unsigned int sourceOffset[3],
                void* dest);

/**
 * Create DMA 1D descriptor（用於 bitstream / audio payload 線性搬移）
 *
 * @return [VMF_DMA_DESCRIPTOR_T*]  成功回傳 descriptor，失敗回傳 NULL
 */
VMF_DMA_DESCRIPTOR_T* create_dma_1d_descriptor(void);

/**
 * DMA 1D copy（線性記憶體搬移，src/dst 皆為 virtual address）
 *
 * @param ptDmaHandle        由 init_dma() 取得的 DMA handle
 * @param ptDmaDesc          由 create_dma_1d_descriptor() 取得的 descriptor（會被 reuse）
 * @param dst_virt           目的端 virtual address
 * @param src_virt           來源端 virtual address
 * @param size               搬移大小（bytes）
 * @param needCacheCopyBack  若來源為非 cache-coherent（如 audio buffer）須設為 1
 *
 * @return  0: Success
 *         -1: Fail
 */
int dma_1d_copy(VMF_DMA_HANDLE_T* ptDmaHandle, VMF_DMA_DESCRIPTOR_T* ptDmaDesc,
                void* dst_virt, void* src_virt, unsigned int size, int needCacheCopyBack);

#endif //SDK_DMA_UTILS_H
