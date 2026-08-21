//
// Created by meimei on 2026/4/9.
//

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "include/scm_reader_utils.h"
#include "log/include/log.h"

#include "../../../../vtcs_root_leipzig/include/util/shared_compact_memory.h"
#include "../../../../modules/msgbroker/msg_broker.h"


/****************************************************/
/**         SCM Reader Handle (Internal)           **/
/****************************************************/
struct scm_reader_handle {
    int          iChNo;
    char         szCmdFifoPath[SRB_CMD_FIFO_PATH_LEN];
    SCM_HANDLE_T *scmHandle;
    SCM_BUFFER_T  scmBuf;
};


/**
 * Initialize SCM reader
 *
 * @param scmName       SCM 名稱
 * @param cmdFifoPath   Encoder command FIFO 路徑（可為 NULL，支援 "@N" channel 後綴）
 *
 * @return [SCM_READER_HANDLE_T*]  成功回傳 handle；失敗回傳 NULL
 */
SCM_READER_HANDLE_T *init_scm_reader(char *scmName, char *cmdFifoPath) {
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "=====>   Initialize SCM Reader   <=====\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "SCM name  : %s\n", scmName ? scmName : "(null)");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "FIFO path : %s\n", cmdFifoPath ? cmdFifoPath : "(null)");

    SCM_READER_HANDLE_T *handle = NULL;

    if (scmName == NULL) {
        print_logs_and_name(LL_ERROR, __FILE__, __FUNCTION__, "scmName is NULL !!!\n");
        goto RETURN;
    }

    handle = (SCM_READER_HANDLE_T *) calloc(1, sizeof(SCM_READER_HANDLE_T));
    if (handle == NULL) {
        print_logs_and_name(LL_ERROR, __FILE__, __FUNCTION__, "Failed to allocate SCM_READER_HANDLE_T !!!\n");
        goto RETURN;
    }

    handle->scmHandle = SCM_InitReader(scmName);
    if (handle->scmHandle == NULL) {
        print_logs_and_name(LL_ERROR, __FILE__, __FUNCTION__, "SCM_InitReader failed !!!\n");
        free(handle);
        handle = NULL;
        goto RETURN;
    }
    handle->scmBuf = SCM_BUFFER_T_DEFAULT;

    /** 解析 command FIFO 路徑（支援 "@N" channel 後綴） **/
    memset(handle->szCmdFifoPath, 0, SRB_CMD_FIFO_PATH_LEN);
    if (cmdFifoPath != NULL) {
        char *pAtSign = strstr(cmdFifoPath, "@");
        if (pAtSign != NULL) {
            handle->iChNo = atoi(pAtSign + 1);
            int pathLen = (int)(pAtSign - cmdFifoPath);
            memcpy(handle->szCmdFifoPath, cmdFifoPath, pathLen);
            handle->szCmdFifoPath[pathLen] = '\0';
        } else {
            handle->iChNo = 0;
            snprintf(handle->szCmdFifoPath, SRB_CMD_FIFO_PATH_LEN, "%s", cmdFifoPath);
        }
        print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "FIFO path (parsed): %s, channel: %d\n",
                            handle->szCmdFifoPath, handle->iChNo);
    }

    print_logs_and_name(LL_SUCCESS, __FILE__, __FUNCTION__, "Initialize SCM reader succeeded.\n");

    RETURN:
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "======================================\n");
    return handle;
}

/**
 * Release SCM reader
 *
 * @param handle
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int release_scm_reader(SCM_READER_HANDLE_T *handle) {
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "=====>   Release SCM Reader   <=====\n");
    int ret = -1;

    if (handle == NULL) {
        print_logs_and_name(LL_ERROR, __FILE__, __FUNCTION__, "handle is NULL !!!\n");
        goto RETURN;
    }

    if (handle->scmHandle) {
        SCM_Release(handle->scmHandle);
        handle->scmHandle = NULL;
    }

    free(handle);
    ret = 0;
    print_logs_and_name(LL_SUCCESS, __FILE__, __FUNCTION__, "Release SCM reader succeeded.\n");

    RETURN:
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "====================================\n");
    return ret;
}

/**
 * Get next buffer from SCM
 *
 * @param handle
 * @param bufInfo
 *
 * @return [SRB_GET_RESULT_E]
 */
int get_scm_buffer(SCM_READER_HANDLE_T *handle, SRB_DATA_BUF_T *bufInfo) {
    if (handle == NULL || bufInfo == NULL)
        return SRB_GET_RESULT_FAIL;

    if (SCM_ReturnReceiveReaderBuff(handle->scmHandle, &handle->scmBuf))
        return SRB_GET_RESULT_FAIL;

    unsigned char *pbyBuffer = handle->scmBuf.pbyVirtAddr;
    if (pbyBuffer == NULL)
        return SRB_GET_RESULT_FAIL;

    bufInfo->pbyHdr = pbyBuffer;

    if (*((unsigned int *) pbyBuffer) != SRB_FOURCC_CONF) {
        bufInfo->pbyPayload = pbyBuffer + SRB_UBUFFER_HEADER_SIZE;
        return SRB_GET_RESULT_DATA;
    }

    bufInfo->pbyPayload = pbyBuffer + 2 * sizeof(unsigned int);
    return SRB_GET_RESULT_CONF;
}

/**
 * Release current buffer back to SCM
 *
 * @param handle
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int release_scm_buffer(SCM_READER_HANDLE_T *handle) {
    if (handle == NULL)
        return -1;

    SCM_ReturnReaderBuff(handle->scmHandle, &handle->scmBuf);
    return 0;
}

/**
 * Send event to encoder via command FIFO
 *
 * @param handle
 * @param eventType
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int send_scm_event(SCM_READER_HANDLE_T *handle, SRB_EVENT_TYPE_E eventType) {
    if (handle == NULL)
        return -1;
    if (handle->szCmdFifoPath[0] == '\0')
        return -1;

    char host[64] = {0};
    pid_t pid = getpid();
    MsgContext msgCtx;

    snprintf(host, sizeof(host), "encoder%d", handle->iChNo);
    msgCtx.pszHost    = host;
    msgCtx.dwHostLen  = (unsigned int) strlen(host) + 1;
    msgCtx.dwDataSize = sizeof(pid_t);
    msgCtx.pbyData    = (unsigned char *) &pid;
    msgCtx.bHasResponse = 0;

    switch (eventType) {
        case SRB_EVENT_NEED_INTRA:
            msgCtx.pszCmd   = "forceIntra";
            msgCtx.dwCmdLen = 11;
            break;
        case SRB_EVENT_NEED_CONF:
            msgCtx.pszCmd   = "forceCI";
            msgCtx.dwCmdLen = 8;
            break;
        case SRB_EVENT_BITSTREAM_START:
            msgCtx.pszCmd   = "start";
            msgCtx.dwCmdLen = 6;
            break;
        case SRB_EVENT_BITSTREAM_STOP:
            msgCtx.pszCmd   = "stop";
            msgCtx.dwCmdLen = 5;
            break;
        default:
            return -1;
    }

    return MsgBroker_SendMsg(handle->szCmdFifoPath, &msgCtx) ? 0 : -1;
}

/**
 * Wake up blocked reader（用於強制結束執行緒）
 *
 * @param handle
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int wakeup_scm_reader(SCM_READER_HANDLE_T *handle) {
    if (handle == NULL)
        return -1;

    if (handle->scmHandle)
        SCM_WakeupReader(handle->scmHandle);

    return 0;
}