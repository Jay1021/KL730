//
// Created by meimei on 2026/4/9.
//

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "include/srb_reader_utils.h"
#include "log/include/log.h"

#include "../../../../vtcs_root_leipzig/include/util/sync_ring_buffer.h"
#include "../../../../modules/msgbroker/msg_broker.h"


/****************************************************/
/**         SRB Reader Handle (Internal)           **/
/****************************************************/
struct srb_reader_handle {
    int          iChNo;
    char         szCmdFifoPath[SRB_CMD_FIFO_PATH_LEN];
    SRB_HANDLE_T *srbHandle;
    SRB_BUFFER_T  srbBuf;
};


/**
 * Initialize SRB reader
 *
 * @param srbName       SRB 名稱
 * @param cmdFifoPath   Encoder command FIFO 路徑（可為 NULL，支援 "@N" channel 後綴）
 *
 * @return [SRB_READER_HANDLE_T*]  成功回傳 handle；失敗回傳 NULL
 */
SRB_READER_HANDLE_T *init_srb_reader(char *srbName, char *cmdFifoPath) {
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "=====>   Initialize SRB Reader   <=====\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "SRB name  : %s\n", srbName ? srbName : "(null)");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "FIFO path : %s\n", cmdFifoPath ? cmdFifoPath : "(null)");

    SRB_READER_HANDLE_T *handle = NULL;

    if (srbName == NULL) {
        print_logs_and_name(LL_ERROR, __FILE__, __FUNCTION__, "srbName is NULL !!!\n");
        goto RETURN;
    }

    handle = (SRB_READER_HANDLE_T *) calloc(1, sizeof(SRB_READER_HANDLE_T));
    if (handle == NULL) {
        print_logs_and_name(LL_ERROR, __FILE__, __FUNCTION__, "Failed to allocate SRB_READER_HANDLE_T !!!\n");
        goto RETURN;
    }

    handle->srbHandle = SRB_InitReader(srbName);
    if (handle->srbHandle == NULL) {
        print_logs_and_name(LL_ERROR, __FILE__, __FUNCTION__, "SRB_InitReader failed !!!\n");
        free(handle);
        handle = NULL;
        goto RETURN;
    }
    memset(&handle->srbBuf, 0, sizeof(SRB_BUFFER_T));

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

    print_logs_and_name(LL_SUCCESS, __FILE__, __FUNCTION__, "Initialize SRB reader succeeded.\n");

    RETURN:
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "======================================\n");
    return handle;
}

/**
 * Release SRB reader
 *
 * @param handle
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int release_srb_reader(SRB_READER_HANDLE_T *handle) {
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "=====>   Release SRB Reader   <=====\n");
    int ret = -1;

    if (handle == NULL) {
        print_logs_and_name(LL_ERROR, __FILE__, __FUNCTION__, "handle is NULL !!!\n");
        goto RETURN;
    }

    if (handle->srbHandle) {
        SRB_Release(handle->srbHandle);
        handle->srbHandle = NULL;
    }

    free(handle);
    ret = 0;
    print_logs_and_name(LL_SUCCESS, __FILE__, __FUNCTION__, "Release SRB reader succeeded.\n");

    RETURN:
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "====================================\n");
    return ret;
}

/**
 * Get next buffer from SRB
 *
 * @param handle
 * @param bufInfo
 *
 * @return [SRB_GET_RESULT_E]
 */
int get_srb_buffer(SRB_READER_HANDLE_T *handle, SRB_DATA_BUF_T *bufInfo) {
    if (handle == NULL || bufInfo == NULL)
        return SRB_GET_RESULT_FAIL;

    if (SRB_ReturnReceiveReaderBuff(handle->srbHandle, &handle->srbBuf))
        return SRB_GET_RESULT_FAIL;

    unsigned char *pbyBuffer = handle->srbBuf.buffer;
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
 * Release current buffer back to SRB
 *
 * @param handle
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int release_srb_buffer(SRB_READER_HANDLE_T *handle) {
    if (handle == NULL)
        return -1;

    SRB_ReturnReaderBuff(handle->srbHandle, &handle->srbBuf);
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
int send_srb_event(SRB_READER_HANDLE_T *handle, SRB_EVENT_TYPE_E eventType) {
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
int wakeup_srb_reader(SRB_READER_HANDLE_T *handle) {
    if (handle == NULL)
        return -1;

    if (handle->srbHandle)
        SRB_WakeupReader(handle->srbHandle);

    return 0;
}

/**
 * Clear writer buffer（Suspend 時清空殘餘資料）
 *
 * @param handle
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int clear_srb_write_buffer(SRB_READER_HANDLE_T *handle) {
    if (handle == NULL)
        return -1;

    if (handle->srbHandle)
        SRB_ClearWriterBuffer(handle->srbHandle);

    return 0;
}