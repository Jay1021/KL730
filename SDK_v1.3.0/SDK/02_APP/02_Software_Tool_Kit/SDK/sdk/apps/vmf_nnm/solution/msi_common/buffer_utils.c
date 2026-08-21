//
// Created by meimei on 2026/2/2.
//

#include <stddef.h>

#include "include/buffer_utils.h"
#include "log/include/log.h"

#include "../../../../vtcs_root_leipzig/include/util/mem_broker.h"

/**
 * Create vmf buffer
 *
 * @param bufferSize
 *
 * @return [void*]
 */
void* create_vmf_buffer(const unsigned int bufferSize) {
    void* buffer = MemBroker_GetMemory(bufferSize, VMF_ALIGN_TYPE_DEFAULT);
    if (buffer == NULL) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Create buffer failed.\n");
    }
    return buffer;
}