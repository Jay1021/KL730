//
// Created by meimei on 2026/4/9.
//

#ifndef SDK_SRB_READER_UTILS_H
#define SDK_SRB_READER_UTILS_H


/***********************************************************************************************/
/**                                          Constant                                          **/
/***********************************************************************************************/
#define SRB_UBUFFER_HEADER_SIZE     256
#define SRB_CMD_FIFO_PATH_LEN       256

#ifndef MAKEFOURCC
#define MAKEFOURCC(ch0, ch1, ch2, ch3) \
    ((unsigned int)(unsigned char)(ch0)         | \
    ((unsigned int)(unsigned char)(ch1) << 8)   | \
    ((unsigned int)(unsigned char)(ch2) << 16)  | \
    ((unsigned int)(unsigned char)(ch3) << 24))
#endif

#define SRB_FOURCC_CONF     (MAKEFOURCC('C', 'O', 'N', 'F'))


/***********************************************************************************************/
/**                                        Data Structure                                      **/
/***********************************************************************************************/
/****************************************************/
/**              Event Type Enum                   **/
/****************************************************/
typedef enum {
    SRB_EVENT_NEED_INTRA,       // 請求 IDR frame（forceIntra）
    SRB_EVENT_NEED_CONF,        // 請求 Codec Config 資料（forceCI）
    SRB_EVENT_BITSTREAM_START,  // 通知 encoder 開始輸出（start）
    SRB_EVENT_BITSTREAM_STOP,   // 通知 encoder 停止輸出（stop）
} SRB_EVENT_TYPE_E;


/****************************************************/
/**           SRB Buffer Get Result Enum           **/
/****************************************************/
typedef enum {
    SRB_GET_RESULT_FAIL = 0,    // 取得失敗（stream 結束或錯誤）
    SRB_GET_RESULT_DATA = 1,    // 一般資料（video/audio frame）
    SRB_GET_RESULT_CONF = 2,    // Codec Config 資料
} SRB_GET_RESULT_E;


/****************************************************/
/**             SRB Data Buffer                    **/
/****************************************************/
typedef struct {
    unsigned char *pbyHdr;      // 指向 buffer header（含 FOURCC、長度、時間戳等）
    unsigned char *pbyPayload;  // 指向 bitstream payload
} SRB_DATA_BUF_T;


/****************************************************/
/**         SRB Reader Handle (Opaque)             **/
/****************************************************/
typedef struct srb_reader_handle SRB_READER_HANDLE_T;


/***********************************************************************************************/
/**                                       Function Declaration                                 **/
/***********************************************************************************************/
/**
 * Initialize SRB reader
 *
 * @param srbName       SRB 名稱（對應 INI 的 video_path / audio_path）
 * @param cmdFifoPath   Encoder command FIFO 路徑（可為 NULL）
 *                      支援 "@N" 後綴指定 channel，例如："/tmp/venc/c0/command.fifo@0"
 *
 * @return [SRB_READER_HANDLE_T*]  成功回傳 handle；失敗回傳 NULL
 */
SRB_READER_HANDLE_T *init_srb_reader(char *srbName, char *cmdFifoPath);

/**
 * Release SRB reader
 *
 * @param handle
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int release_srb_reader(SRB_READER_HANDLE_T *handle);

/**
 * Get next buffer from SRB
 * 呼叫後需搭配 release_srb_buffer() 歸還 buffer
 *
 * @param handle
 * @param bufInfo   輸出：buffer header 與 payload 指標
 *
 * @return [SRB_GET_RESULT_E]
 *         SRB_GET_RESULT_FAIL (0): 取得失敗
 *         SRB_GET_RESULT_DATA (1): 一般資料（video/audio frame）
 *         SRB_GET_RESULT_CONF (2): Codec Config 資料
 */
int get_srb_buffer(SRB_READER_HANDLE_T *handle, SRB_DATA_BUF_T *bufInfo);

/**
 * Release current buffer back to SRB
 *
 * @param handle
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int release_srb_buffer(SRB_READER_HANDLE_T *handle);

/**
 * Send event to encoder via command FIFO
 *
 * @param handle
 * @param eventType
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int send_srb_event(SRB_READER_HANDLE_T *handle, SRB_EVENT_TYPE_E eventType);

/**
 * Wake up blocked reader（用於強制結束執行緒）
 *
 * @param handle
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int wakeup_srb_reader(SRB_READER_HANDLE_T *handle);

/**
 * Clear writer buffer（Suspend 時清空殘餘資料）
 *
 * @param handle
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int clear_srb_write_buffer(SRB_READER_HANDLE_T *handle);

#endif //SDK_SRB_READER_UTILS_H