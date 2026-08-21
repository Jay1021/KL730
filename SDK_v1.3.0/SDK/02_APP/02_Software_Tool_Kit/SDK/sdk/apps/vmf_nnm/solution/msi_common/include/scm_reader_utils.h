//
// Created by meimei on 2026/4/9.
//

#ifndef SDK_SCM_READER_UTILS_H
#define SDK_SCM_READER_UTILS_H

// 共用 SRB_DATA_BUF_T / SRB_GET_RESULT_E / SRB_EVENT_TYPE_E / 常數定義
#include "srb_reader_utils.h"


/****************************************************/
/**         SCM Reader Handle (Opaque)             **/
/****************************************************/
typedef struct scm_reader_handle SCM_READER_HANDLE_T;


/***********************************************************************************************/
/**                                       Function Declaration                                 **/
/***********************************************************************************************/
/**
 * Initialize SCM reader
 *
 * @param scmName       SCM 名稱（對應 INI 的 video_path / audio_path）
 * @param cmdFifoPath   Encoder command FIFO 路徑（可為 NULL）
 *                      支援 "@N" 後綴指定 channel，例如："/tmp/venc/c0/command.fifo@0"
 *
 * @return [SCM_READER_HANDLE_T*]  成功回傳 handle；失敗回傳 NULL
 */
SCM_READER_HANDLE_T *init_scm_reader(char *scmName, char *cmdFifoPath);

/**
 * Release SCM reader
 *
 * @param handle
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int release_scm_reader(SCM_READER_HANDLE_T *handle);

/**
 * Get next buffer from SCM
 * 呼叫後需搭配 release_scm_buffer() 歸還 buffer
 *
 * @param handle
 * @param bufInfo   輸出：buffer header 與 payload 指標
 *
 * @return [SRB_GET_RESULT_E]
 *         SRB_GET_RESULT_FAIL (0): 取得失敗
 *         SRB_GET_RESULT_DATA (1): 一般資料（video/audio frame）
 *         SRB_GET_RESULT_CONF (2): Codec Config 資料
 */
int get_scm_buffer(SCM_READER_HANDLE_T *handle, SRB_DATA_BUF_T *bufInfo);

/**
 * Release current buffer back to SCM
 *
 * @param handle
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int release_scm_buffer(SCM_READER_HANDLE_T *handle);

/**
 * Send event to encoder via command FIFO
 *
 * @param handle
 * @param eventType
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int send_scm_event(SCM_READER_HANDLE_T *handle, SRB_EVENT_TYPE_E eventType);

/**
 * Wake up blocked reader（用於強制結束執行緒）
 *
 * @param handle
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int wakeup_scm_reader(SCM_READER_HANDLE_T *handle);

#endif //SDK_SCM_READER_UTILS_H