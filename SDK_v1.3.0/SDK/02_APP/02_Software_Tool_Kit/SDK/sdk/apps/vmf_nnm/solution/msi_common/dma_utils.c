//
// Created by meimei on 2025/11/26.
//

#include <string.h>

#include "include/dma_utils.h"
#include "log/include/log.h"

// Kneron
#include "../../../../vtcs_root_leipzig/include/util/mem_broker.h"

// DMA
#include "../../../../vtcs_root_leipzig/include/util/vector_dma.h"

/**
 * Initialize DMA
 *
 * @return [VMF_DMA_HANDLE_T*]
 */
VMF_DMA_HANDLE_T* init_dma() {
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "=====>   Initialize DMA   <=====\n");

    // initialize dma
    VMF_DMA_HANDLE_T* ptDmaHandle = VMF_DMA_Init(1, 128);
    if (ptDmaHandle) {
        print_msi_logs(LL_SUCCESS, __FILE__, __LINE__, "Initialize DMA [VMF_DMA_Init] succeeded.\n");
    } else {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Initialize DMA [VMF_DMA_Init] failed!!!\n");
    }

    print_msi_logs(LL_INFO, __FILE__, __LINE__, "================================\n");
    return ptDmaHandle;
}

/**
 * Release DMA
 *
 * @param ptDmaHandle
 *
 * @return  0: Success
 *         -1: Fail
 */
int release_dma(VMF_DMA_HANDLE_T* ptDmaHandle) {
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "=====>   Release DMA   <=====\n");
    int ret = -1;

    if (ptDmaHandle) {
        ret = VMF_DMA_Release(ptDmaHandle);
        if (ret == 0) print_msi_logs(LL_SUCCESS, __FILE__, __LINE__, "Release dma [VMF_DMA_Release] succeeded.\n");
        else          print_msi_logs(LL_ERROR,   __FILE__, __LINE__, "Release dma [VMF_DMA_Release] failed!!!\n");
    }

    print_msi_logs(LL_INFO, __FILE__, __LINE__, "=============================\n");
    return ret;
}

/**
 * Create DMA descriptor
 *
 * @param processCbCr
 *
 * @return [VMF_DMA_DESCRIPTOR_T*]
 */
VMF_DMA_DESCRIPTOR_T* create_dma_2d_descriptor(int processCbCr) {
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "=====>   Create DMA 2D Descriptor   <=====\n");

    // create dma descriptor
    VMF_DMA_2DCF_INIT_T init;
    memset(&init, 0, sizeof(VMF_DMA_2DCF_INIT_T));
    init.dwProcessCbCr = processCbCr;
    VMF_DMA_DESCRIPTOR_T* ptDmaDesc = VMF_DMA_Descriptor_Create(DMA_2D, &init);
    if (ptDmaDesc) {
        print_msi_logs(LL_SUCCESS, __FILE__, __LINE__, "Create dma descriptor [VMF_DMA_Descriptor_Create] succeeded.\n");
    } else {
        print_msi_logs(LL_ERROR,   __FILE__, __LINE__, "Create dma descriptor [VMF_DMA_Descriptor_Create] failed!!!\n");
    }

    print_msi_logs(LL_INFO, __FILE__, __LINE__, "==========================================\n");
    return ptDmaDesc;
}

/**
 * Destroy DMA descriptor
 * @param ptDmaDesc
 *
 * @return  0: Success#include <ssm_info.h>
 *         -1: Fail
 */
int destroy_dma_descriptor(VMF_DMA_DESCRIPTOR_T* ptDmaDesc) {
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "=====>   DMA Descriptor Destroy   <=====\n");
    int ret = -1;

    if (ptDmaDesc) {
        ret = VMF_DMA_Descriptor_Destroy(ptDmaDesc);
        if (ret == 0) print_msi_logs(LL_SUCCESS, __FILE__, __LINE__, "Destroy dma descriptor [VMF_DMA_Descriptor_Destroy] succeeded.\n");
        else          print_msi_logs(LL_ERROR,   __FILE__, __LINE__, "Destroy dma descriptor [VMF_DMA_Descriptor_Destroy] failed!!!.\n");
    }

    print_msi_logs(LL_INFO, __FILE__, __LINE__, "========================================\n");
    return ret;
}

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
                void* dest) {
    int ret = -1;
    if (!ptDmaHandle) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "VMF_DMA_HANDLE is null.\n");
        return ret;
    }
    if (!ptDmaDesc) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "VMF_DMA_DESCRIPTOR is null.\n");
        return ret;
    }

    VMF_DMA_ADDR_T dma_addr;
    memset(&dma_addr, 0, sizeof(VMF_DMA_ADDR_T));

    // source
    dma_addr.dwCopyWidth = sourceWidth;
    dma_addr.dwCopyHeight = sourceHeight;
    dma_addr.pbySrcYPhysAddr = (unsigned char*)MemBroker_GetPhysAddr(source) + sourceOffset[0];
    dma_addr.pbySrcCbPhysAddr = (unsigned char*)MemBroker_GetPhysAddr(source) + sourceOffset[1];
    dma_addr.pbySrcCrPhysAddr = (unsigned char*)MemBroker_GetPhysAddr(source) + sourceOffset[2];
    dma_addr.dwSrcStride = sourceYStride;

    // destination
    dma_addr.pbyDstYPhysAddr = (unsigned char*)MemBroker_GetPhysAddr(dest);
    dma_addr.pbyDstCbPhysAddr = dma_addr.pbyDstYPhysAddr + sourceWidth * sourceHeight;
    dma_addr.pbyDstCrPhysAddr = dma_addr.pbyDstCbPhysAddr + sourceWidth * sourceHeight / 4;
    dma_addr.dwDstStride = sourceWidth;
    MemBroker_CacheFlush(dest, sourceWidth * sourceHeight * 1.5);

    // copy
    ret = VMF_DMA_Descriptor_Update_Addr(ptDmaDesc, &dma_addr);
    if (ret != 0) goto RETURN;
    
    ret = VMF_DMA_Setup(ptDmaHandle, &ptDmaDesc, 1);
    if (ret != 0) goto RETURN;
    
    ret = VMF_DMA_Process(ptDmaHandle);
    if (ret != 0) goto RETURN;
    
    RETURN:
    return ret;
}

/**
 * Create DMA 1D descriptor（用於 bitstream / audio payload 線性搬移）
 *
 * @return [VMF_DMA_DESCRIPTOR_T*]  成功回傳 descriptor，失敗回傳 NULL
 */
VMF_DMA_DESCRIPTOR_T* create_dma_1d_descriptor(void) {
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "=====>   Create DMA 1D Descriptor   <=====\n");

    // create dma 1d descriptor
    VMF_DMA_1D_INIT_T opt;
    memset(&opt, 0, sizeof(VMF_DMA_1D_INIT_T));
    opt.dwFormatFlag = 0;
    VMF_DMA_DESCRIPTOR_T* ptDmaDesc = VMF_DMA_Descriptor_Create(DMA_1D, &opt);
    if (ptDmaDesc) {
        print_msi_logs(LL_SUCCESS, __FILE__, __LINE__, "Create dma 1d descriptor [VMF_DMA_Descriptor_Create] succeeded.\n");
    } else {
        print_msi_logs(LL_ERROR,   __FILE__, __LINE__, "Create dma 1d descriptor [VMF_DMA_Descriptor_Create] failed!!!\n");
    }

    print_msi_logs(LL_INFO, __FILE__, __LINE__, "==========================================\n");
    return ptDmaDesc;
}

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
                void* dst_virt, void* src_virt, unsigned int size, int needCacheCopyBack) {
    if (!ptDmaHandle) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "dma_1d_copy: DMA handle is null.\n");
        return -1;
    }
    if (!ptDmaDesc) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "dma_1d_copy: DMA descriptor is null.\n");
        return -1;
    }

    if (needCacheCopyBack)
        MemBroker_CacheCopyBack(src_virt, size);
    MemBroker_CacheFlush(dst_virt, size);

    VMF_DMA_ADDR_T dmaAddr;
    memset(&dmaAddr, 0, sizeof(VMF_DMA_ADDR_T));
    dmaAddr.pbySrcYPhysAddr = (unsigned char*) MemBroker_GetPhysAddr(src_virt);
    dmaAddr.pbyDstYPhysAddr = (unsigned char*) MemBroker_GetPhysAddr(dst_virt);
    dmaAddr.dwTransSize     = size;

    int ret = VMF_DMA_Setup(ptDmaHandle, &ptDmaDesc, 1);
    if (ret != 0) return ret;

    ret = VMF_DMA_Descriptor_Update_Addr(ptDmaDesc, &dmaAddr);
    if (ret != 0) return ret;

    return VMF_DMA_Process(ptDmaHandle);
}