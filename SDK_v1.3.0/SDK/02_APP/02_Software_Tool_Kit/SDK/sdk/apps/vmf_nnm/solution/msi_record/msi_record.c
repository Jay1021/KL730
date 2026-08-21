//
// Created by meimei on 2026/4/8.
//
#define _GNU_SOURCE     // pthread_setname_np

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <pthread.h>
#include <errno.h>      // errno
#include <sys/socket.h> // setsockopt, SOL_SOCKET, SO_RCVTIMEO
#include <sys/time.h>   // struct timeval
#include <sys/vfs.h>    // statfs
#include <time.h>       // time, strftime
#include <dirent.h>     // scandir, alphasort

#include "include/msi_record.h"
#include "include/version.h"

#include "../msi_common/log/include/log.h"
#include "../msi_common/log/include/log_config_utils.h"
#include "../msi_common/include/time_utils.h"
#include "../msi_common/record/include/record_utils.h"
#include "../msi_common/include/dma_utils.h"  // init_dma / release_dma / create_dma_1d_descriptor / dma_1d_copy
#include "../msi_common/include/scm_reader_utils.h"  // SCM_READER_HANDLE_T / init_scm_reader / ...
#include "../msi_common/socket/include/socket_utils.h"

#include "../../../../modules/msgbroker/msg_broker.h"

#include "../../../../vtcs_root_leipzig/include/vmf/enc_head.h"
#include "../../../../vtcs_root_leipzig/include/util/mem_broker.h"
#include "../../../../vtcs_root_leipzig/include/util/vector_dma.h"
#include "../../../../vtcs_root_leipzig/include/mp4/mp4container.h"
#include "../../../../vtcs_root_leipzig/include/avi/avicontainer.h"

/*****************************/
/**            App          **/
/*****************************/
static char *appUid = NULL;  // 本 instance 的唯一識別碼，由 -u 參數傳入

/*****************************/
/**            Log          **/
/*****************************/
#define LOG_APP_NAME            "MSI_Record"
#define LOG_FILE_DEFAULT_PATH   "/mnt/flash/leipzig/msi/.logs/msi_record"
static char                     *msiLogConfigPath   = NULL;
static MSI_LOG_CONFIG_INFO_T    msiLogConfig;


/*****************************/
/**          Defines        **/
/*****************************/
#define CHECK_MAX_FILESIZE         0xE0000000UL  // 3.75 GB 上限
#define STORAGE_CHECK_INTERVAL_SEC 60             // Checker 執行緒自主掃描間隔（秒）
#define CREATE_FILE_RETRY_COUNT    3             // 建立錄影檔失敗時的最大重試次數
#define ADD_SAMPLE_RETRY_COUNT     3             // 寫入 frame 失敗時的最大重試次數

/*****************************/
/**           Flag          **/
/*****************************/
int running = 1;
static int msgTerminate = 0;

/*****************************/
/**      Config & State     **/
/*****************************/
static char                    *msiRecordConfigPath = NULL;
static MSI_RECORD_CONFIG_INFO_T msiRecordConfig;
static int                      useScm = 0;   // 0 = SRB（預設）, 1 = SCM

/*****************************/
/**       Record Command    **/
/*****************************/
static volatile MSI_RECORD_CMD_E    msiRecordCmd    = MSI_RECORD_CMD_NONE;
static volatile MSI_RECORD_STATUS_E msiRecordStatus = MSI_RECORD_STATUS_INITIALIZING;

/*****************************/
/**        SRB Handles      **/
/*****************************/
static SRB_READER_HANDLE_T *videoSrbHandle = NULL;
static SRB_READER_HANDLE_T *audioSrbHandle = NULL;

/*****************************/
/**        SCM Handles      **/
/*****************************/
static SCM_READER_HANDLE_T *videoScmHandle = NULL;
static SCM_READER_HANDLE_T *audioScmHandle = NULL;

/*****************************/
/**       Codec Config      **/
/*****************************/
static unsigned char *videoConfData = NULL;
static unsigned char *audioConfData = NULL;

/*****************************/
/**     Suspend Sync        **/
/*****************************/
/* videoMutex / videoCond：
 *   用途：Video receiver thread 的暫停同步。
 *   lock 方：video receiver（收到 SUSPEND 時 lock；cond_wait 內部自動釋放，
 *            讓 msi_record_suspend() 能讀到 videoPause=1；醒來後重新持有，unlock）
 *   signal 方：msi_record_resume()（通知 video receiver 從 cond_wait 醒來繼續執行）
 */
static pthread_mutex_t videoMutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t  videoCond  = PTHREAD_COND_INITIALIZER;

/* audioMutex / audioCond：同上，對象為 Audio receiver thread */
static pthread_mutex_t audioMutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t  audioCond  = PTHREAD_COND_INITIALIZER;

static volatile int    videoPause  = 0;  /* 1 = video receiver 已進入暫停狀態 */
static volatile int    audioPause  = 0;  /* 1 = audio receiver 已進入暫停狀態 */
static volatile int    writerPause = 0;  /* 1 = writer thread 已進入暫停狀態（volatile，不需 mutex） */

/*****************************/
/**      Thread Handles     **/
/*****************************/
static pthread_t videoThread;
static pthread_t audioThread;
static pthread_t writerThread;
static pthread_t checkerThread;
static pthread_t controllerThread;
static pthread_t msiSocketThread;

/*****************************/
/**      Socket             **/
/*****************************/
#define MSI_RECORD_SOCKET_MAX_CLIENTS 2

static int  msiSocketServerId = -1;
static int  connectedClientSockets[MSI_RECORD_SOCKET_MAX_CLIENTS] = {-1};
static int  connectedClientCount = 0;
static pthread_mutex_t clientListMutex = PTHREAD_MUTEX_INITIALIZER;

/*****************************/
/**    DMA Handle           **/
/*****************************/
static VMF_DMA_HANDLE_T     *ptDmaHandle = NULL;
static VMF_DMA_DESCRIPTOR_T *ptDma1dDesc   = NULL;

/*****************************/
/**      Memory Pool        **/
/*****************************/
#define MEM_CHUNK_ARRAY_SIZE  100                   // chunk 池總格數（SEG1 + SEG2 各 50 格）
#define MEM_CHUNK_SEG1_IDX      0                   // 第一段 chunk 的起始 index（receiver 使用）
#define MEM_CHUNK_SEG2_IDX     50                   // 第二段 chunk 的起始 index（swap 後 receiver 切換至此段）
#define MEM_CHUNK_MAX_SIZE    (1024 * 1024 * 2)     // 每個 chunk 的最大容量（2 MB），決定 swap 觸發的記憶體上限

static unsigned char     *memChunksArray[MEM_CHUNK_ARRAY_SIZE]     = {NULL};
static unsigned char     *memFreeChunksArray[MEM_CHUNK_ARRAY_SIZE] = {NULL};
static int                curMemFreeChunkUsedSize = 0;
static int                curMemChunkIdx          = 0;
static int                curMemChunkUsedSize     = 0;
static int                curWritingSegIdx       = 0;
static pthread_mutex_t    allocateMutex = PTHREAD_MUTEX_INITIALIZER;

/*****************************/
/**      Double Buffer      **/
/*****************************/
// #define MAX_ARRAY_SIZE  1000
#define MAX_ARRAY_SIZE  400

/* Double-buffer（ping-pong buffer）設計：
 *
 *   ubufArray[MAX_ARRAY_SIZE * 2]
 *   │◄── MAX_ARRAY_SIZE ──►│◄── MAX_ARRAY_SIZE ──►│
 *   │                       │                       │
 *   receivedArray ───────►  writingArray ─────►
 *
 *   ubufArray    : 實際記憶體，一次宣告兩倍大小，不另行 malloc
 *   receivedArray: 指向其中一半，video/audio receiver thread 往這裡寫入
 *   writingArray: 指向另一半，writer thread 從這裡讀取並寫入容器
 *
 *   Swap 時只交換兩個指標（O(1)，不複製資料），短暫加鎖後即釋放：
 *     tmp             = receivedArray;
 *     receivedArray = writingArray;
 *     writingArray = tmp;
 *
 *   好處：producer（receiver）與 consumer（writer）各持一塊，
 *         讀寫期間互不干擾，只有 swap 瞬間需要鎖。
 */
static MSI_RECORD_DATA_BUF_T  ubufArray[MAX_ARRAY_SIZE * 2];
static MSI_RECORD_DATA_BUF_T *receivedArray         = NULL;
static MSI_RECORD_DATA_BUF_T *writingArray          = NULL;
static int                    receivedUsedSize      = 0;
static int                    writingUsedSize       = 0;
static int                    frameCount            = 0;
static unsigned int           totalDataSize         = 0;
static long long              frameTimeStart        = 0;
static volatile unsigned int  bInWritingStage       = 0;
static int                    forceSwapOnNextIDR    = 1;  /* resume 後在第一批有資料的 IDR 邊界立刻 swap，讓 writer 快速建檔 */

/*****************************/
/**      Writer Sync        **/
/*****************************/
/* recordThreadMutex / recordThreadCond：
 *   用途：Writer thread 的寫入觸發同步。
 *   lock 方：writer thread（在 cond_wait 前 lock，整個寫入迴圈持有）
 *            msi_record_add_sample()（swap buffer 後 signal，立即 unlock）
 *   signal 方：msi_record_add_sample()（buffer swap 完成，通知 writer 開始寫入）
 *              main()（shutdown 時喚醒 writer 讓它看到 bWriterRunning=0 後 break）
 */
static pthread_mutex_t recordThreadMutex  = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t  recordThreadCond   = PTHREAD_COND_INITIALIZER;

static pthread_mutex_t checkerMutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t  checkerCond  = PTHREAD_COND_INITIALIZER;

/*****************************/
/**        Writer State     **/
/*****************************/
static volatile unsigned int bWriterRunning      = 1;
static volatile unsigned int bForceSave          = 0;
static void                 *ptContainerHandle = NULL;
static FILE                 *timestampFile   = NULL;

static char         recordFilePath[RECORD_FILEPATH_LEN]     = {0};  // 當前錄影檔路徑
static char         lastRecordFilePath[RECORD_FILEPATH_LEN] = {0};  // 上一個錄影檔路徑，用於 on_file_created callback
static int          isRecordFileOpen    = 0;    // 目前是否已開啟錄影檔
static unsigned int recordFrameCnt      = 0;    // 當前檔案已寫入的 frame 數，用於觸發 frame count swap
static unsigned int recordSize          = 0;    // 當前檔案已寫入的 payload bytes，用於觸發 size swap
static unsigned int clipStartSec        = 0;    // 當前 clip 開始時間（秒）
static unsigned int clipEndSec          = 0;    // 當前 clip 結束時間（秒）
static int          clipStartUsec       = 0;    // 當前 clip 開始時間（微秒）
static int          clipEndUsec         = 0;    // 當前 clip 結束時間（微秒）
static unsigned int curTimeMsec         = 0;    // 本批最後一幀的絕對時間（毫秒），用於計算 elapsed
static unsigned int nextTimeMsec        = 0;    // 下一批第一幀的預估時間，用於 CommitData 計時判斷

/*****************************/
/**      Video Stream Info  **/
/*****************************/
static volatile unsigned int videoWidth  = 0;  // 由 codec config 更新
static volatile unsigned int videoHeight = 0;  // 由 codec config 更新
static volatile uint32_t lastReceivedFrameMs = 0;  // 最後一幀 video 的 PTS（ms）；由 receiver thread 的 add_sample 每幀寫入
                                                    // recordedMs = lastReceivedFrameMs − clipStartMs
                                                    // 涵蓋「已寫入 MP4」＋「仍在 receivedArray 待 swap」的幀，反映當前 clip 總累積時長


/**
 * Load config: MSI Record config
 */
void load_config() {
    // msi log config
    set_msi_log_config_dictionary(msiLogConfigPath);
    load_msi_log_config(&msiLogConfig);

    // msi record config
    set_msi_record_config_dictionary(msiRecordConfigPath);
    load_msi_record_config(&msiRecordConfig);
}

// MARK: - Storage Checker
/*************************************************************************************************************************/
/*                                                    Storage Checker                                                    */
/*************************************************************************************************************************/
/**
 * Checker Thread
 *
 * 獨立定時執行緒，每 STORAGE_CHECK_INTERVAL_SEC 秒自動喚醒一次，
 * 主動檢查儲存空間是否已滿；若滿則刪除最舊的錄影檔直到空間充足。
 * 每 20 次喚醒額外清理一次 persistence 目錄。
 */
void *msi_record_checker_thread_method() {
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "*********************************************************\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "**********     MSI Record Checker Thread       **********\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "*********************************************************\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[checker] Thread starting...\n");

    while (running) {
        // print_msi_logs(LL_DEBUG, __FILE__, __LINE__, "[checker] ===== loop =====\n");

        /* 主動檢查儲存空間 */
        // if (msi_record_storage_is_full(msiRecordConfig.recordPath, msiRecordConfig.reservedMb)) {
        if (msi_record_storage_is_full_by_percent(msiRecordConfig.recordPath, msiRecordConfig.reservedPercent, 1)) {
            print_msi_logs(LL_WARNING, __FILE__, __LINE__, "[checker] storage full, deleting oldest files...\n");
            // msi_record_delete_oldest_files(msiRecordConfig.recordPath, msiRecordConfig.reservedMb);
            msi_record_delete_oldest_files_by_percent(msiRecordConfig.recordPath, msiRecordConfig.reservedPercent);
        }

        struct timespec ts;
        clock_gettime(CLOCK_REALTIME, &ts);
        ts.tv_sec += STORAGE_CHECK_INTERVAL_SEC;
        pthread_mutex_lock(&checkerMutex);
        pthread_cond_timedwait(&checkerCond, &checkerMutex, &ts);
        pthread_mutex_unlock(&checkerMutex);
    }

    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[checker] Thread exited.\n");
    pthread_exit(NULL);
}


// MARK: - Memory Pool
/*************************************************************************************************************************/
/*                                                      Memory Pool                                                      */
/*************************************************************************************************************************/

/**
 * 從 chunk 池分配記憶體。
 * 若當前 chunk 已滿，自動切換到下一個 chunk。
 * 優先回收 FREE pool；否則向 MemBroker 申請新 chunk。
 */
void *allocate_memory(int size) {
    void *ptr;
    pthread_mutex_lock(&allocateMutex);

    if ((curMemChunkUsedSize + size) >= MEM_CHUNK_MAX_SIZE) {
        ++curMemChunkIdx;
    }

    if (memChunksArray[curMemChunkIdx] == NULL) {
        if (curMemFreeChunkUsedSize > 0) {
            memChunksArray[curMemChunkIdx] = memFreeChunksArray[--curMemFreeChunkUsedSize];
            memFreeChunksArray[curMemFreeChunkUsedSize] = NULL;
        } else {
            memChunksArray[curMemChunkIdx] = (unsigned char *) MemBroker_GetMemory(MEM_CHUNK_MAX_SIZE, 0);
            if (memChunksArray[curMemChunkIdx] == NULL) {
                print_msi_logs(LL_ERROR, __FILE__, __LINE__, "MemBroker_GetMemory failed at chunk[%d] !!!\n", curMemChunkIdx);
                curMemChunkIdx--;
                pthread_mutex_unlock(&allocateMutex);
                return NULL;
            }
        }
    }

    if ((curMemChunkUsedSize + size) >= MEM_CHUNK_MAX_SIZE)
        curMemChunkUsedSize = 0;

    ptr = memChunksArray[curMemChunkIdx] + curMemChunkUsedSize;
    curMemChunkUsedSize = (curMemChunkUsedSize + size + 7) & (~0x7);

    pthread_mutex_unlock(&allocateMutex);
    return ptr;
}

/**
 * 將 WritingArray 使用的 chunk segment 移到 FREE 池。
 */
void free_memory_chunks(void) {
    pthread_mutex_lock(&allocateMutex);
    int chunk_id = curWritingSegIdx;
    do {
        memFreeChunksArray[curMemFreeChunkUsedSize++] = memChunksArray[chunk_id];
        memChunksArray[chunk_id] = NULL;
    } while (memChunksArray[++chunk_id]);
    pthread_mutex_unlock(&allocateMutex);
}


// MARK: - Writer
/*************************************************************************************************************************/
/*                                                        Writer                                                         */
/*************************************************************************************************************************/

/**
 * Check whether a new recording file needs to be created for the given frame,
 * and open it if so. Handles IDR gating and create-file retries.
 *
 * @param data_buf          Frame to evaluate
 *
 * @return  0: file opened successfully
 *         -1: all create-file retries failed — caller should break out of the batch
 */
static int create_and_open_new_record_file(const MSI_RECORD_DATA_BUF_T *data_buf) {
    clipStartSec        = data_buf->dwSec;
    clipStartUsec       = (int) data_buf->dwUSec;
    curTimeMsec         = data_buf->dwSec * 1000 + (unsigned int) (data_buf->dwUSec / 1000);  // 起始時間轉毫秒，用於計算片段已錄時長
    lastReceivedFrameMs = curTimeMsec;

    /* 建立錄影檔，失敗時最多重試 CREATE_FILE_RETRY_COUNT 次，每次間隔 1 秒。
     * 成功：break 跳出 retry 迴圈，繼續將本批 frame 寫入容器。
     * 失敗：印 warning log，等待 1 秒後重試。
     * 失敗可能原因：磁碟空間不足、錄影目錄不存在、檔案系統忙碌。
     * 所有重試皆失敗：跳過本批資料，等待下一次 IDR swap 後重新嘗試，不關閉 app。 */
    int createFileRet = -1;
    int createTry     = 0;
    while (createTry < CREATE_FILE_RETRY_COUNT) {
        createFileRet = msi_record_create_file(ptContainerHandle,
                                               msiRecordConfig.containerType,
                                               msiRecordConfig.recordPath,
                                               appUid,
                                               msiRecordConfig.fps,
                                               msiRecordConfig.durationSec,
                                               msiRecordConfig.frameRateMode,
                                               msiRecordConfig.aviWithHeader,
                                               recordFilePath,
                                               videoConfData,
                                               audioConfData);
        if (createFileRet == 0) break;

        print_msi_logs(LL_WARNING, __FILE__, __LINE__, "Create file failed (attempt %d/%d): %s\n",
                       ++createTry, CREATE_FILE_RETRY_COUNT, recordFilePath);
        sleep(1);
    }

    if (createFileRet != 0) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Create file failed after %d attempts: %s. Skip this batch.\n",
                       CREATE_FILE_RETRY_COUNT, recordFilePath);
        return -1;
    }

    return 0;
}


/**
 * 關閉當前錄影檔並重置 writer 的檔案狀態。
 * 計算 clip 持續時間後呼叫 msi_record_close_file()，並將 recordFilePath 備份至
 * lastRecordFilePath，最後清空所有計數器與旗標。
 */
static void close_and_reset_record_file(void) {
    if (isRecordFileOpen) {
        const int durationMs = ((int) clipEndSec - (int) clipStartSec) * 1000 + (clipEndUsec - clipStartUsec) / 1000;
        if (msi_record_close_file(ptContainerHandle, msiRecordConfig.containerType, msiRecordConfig.frameRateMode, durationMs) != 0) {
            print_msi_logs(LL_ERROR, __FILE__, __LINE__, "[writer] Close recording file failed, continuing to next cycle [msi_record_close_file()]  path=%s.\n", recordFilePath);
        }
    }
    isRecordFileOpen    = 0;
    recordSize     = 0;
    recordFrameCnt = 0;
    bForceSave  = 0;

    strncpy(lastRecordFilePath, recordFilePath, RECORD_FILEPATH_LEN - 1);
    lastRecordFilePath[RECORD_FILEPATH_LEN - 1] = '\0';
    recordFilePath[0] = 0;
}

/**
 * 寫入執行緒
 *
 * 等待 recordThreadCond 信號（由 msi_record_add_sample() 觸發），
 * 將 WritingArray 中的資料依序寫入 AVI / MP4 容器。
 * 支援：
 *   - 儲存空間不足時通知 Checker 刪除舊檔
 *   - 達到時間 / 幀數 / 大小限制時輪替檔案
 *   - bForceSave：立即關檔並移到 persistencePath/videoclips
 */
void *msi_record_writer_thread_method() {
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "********************************************************\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "**********     MSI Record Writer Thread       **********\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "********************************************************\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[writer] Thread starting...\n");

    /** 初始化容器 handle **/
    if (msiRecordConfig.containerType == CONTAINER_TYPE_MP4V2) {
        print_msi_logs(LL_DEBUG, __FILE__, __LINE__, "[writer] Initializing MP4 container...\n");
        ptContainerHandle = (void *) MP4C_Init();
        if (!ptContainerHandle) {
            print_msi_logs(LL_ERROR, __FILE__, __LINE__, "[writer] MP4 container initialization failed [MP4C_Init()].\n");
            goto EXIT;
        }
        print_msi_logs(LL_SUCCESS, __FILE__, __LINE__, "[writer] MP4 container initialization [MP4C_Init()] succeeded.\n");

    } else {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "[writer] Unsupported container type=%d, only CONTAINER_TYPE_MP4V2 is supported.\n", msiRecordConfig.containerType);
        goto EXIT;
    }


    /** maxFileSizeMb → bytes（0 = 不限制）**/
    unsigned long maxFileBytes = (msiRecordConfig.maxFileSizeMb > 0) ? (unsigned long) msiRecordConfig.maxFileSizeMb * 1024 * 1024 : 0;
    if (maxFileBytes > CHECK_MAX_FILESIZE)
        maxFileBytes = CHECK_MAX_FILESIZE;
    print_msi_logs(LL_DEBUG, __FILE__, __LINE__, "[writer] config loaded  maxFileBytes=%lu bytes  durationSec=%d sec  fps=%d fps.\n",
                   maxFileBytes, msiRecordConfig.durationSec, msiRecordConfig.fps);

    pthread_mutex_lock(&recordThreadMutex);

    while (running) {
        print_msi_logs(LL_HIGHLIGHT, __FILE__, __LINE__, "[writer] ===== loop =====\n");

        if (!bWriterRunning) break;

        /** 等待 add_sample() 通知 **/
        writerPause = 1;
        print_msi_logs(LL_INFO, __FILE__, __LINE__, "[writer] Waiting for next batch.\n");
        pthread_cond_wait(&recordThreadCond, &recordThreadMutex);
        writerPause = 0;
        print_msi_logs(LL_INFO, __FILE__, __LINE__, "[writer] Woken up  writingUsedSize=%d.\n", writingUsedSize);

        if (!bWriterRunning) break;


        /** Flush 容器寫入快取 **/
        if (MP4C_FlushCache(ptContainerHandle) != 0)
            print_msi_logs(LL_ERROR, __FILE__, __LINE__, "[writer] Flush container cache to disk failed [MP4C_FlushCache()], continuing to next batch.\n");
        else
            print_msi_logs(LL_DEBUG, __FILE__, __LINE__, "[writer] Flush container cache to disk succeeded [MP4C_FlushCache()].\n");

        /** ====================     寫入容器 開始      ==================== **/
        /** 遍歷 WritingArray，依序寫入容器 **/
        const MSI_RECORD_DATA_BUF_T *data_buf = NULL;
        const long batchWriteStartMs = get_time_millisecond();
        for (int idx = 0; idx < writingUsedSize; ++idx) {
            data_buf = writingArray + idx;

            // 如果檔案還沒建立要先建立檔案
            if (!isRecordFileOpen) {
                /* 建檔前必須等到第一個 IDR frame 才能開始：
                 * MP4 容器要求第一幀為關鍵幀，播放器才能正確解碼。
                 * 若有視訊或音訊軌，遇到非 IDR frame 就跳過，繼續往後找第一個 IDR。（純音訊情況下 bIsIDR 恆為 0，所以條件加上 receiveVideo 保護，避免誤跳） */
                if (!data_buf->bIsIDR && (msiRecordConfig.receiveVideo || msiRecordConfig.receiveAudio)) {
                    continue;
                }

                const int openRet = create_and_open_new_record_file(data_buf);
                if (openRet == -1) break;  /* 所有重試失敗，放棄本批資料 */

                isRecordFileOpen = 1;
                msiRecordStatus = MSI_RECORD_STATUS_RECORDING;
                print_msi_logs(LL_INFO, __FILE__, __LINE__, "[writer] Recording file opened  path=%s.\n", recordFilePath);
            }

            /** 寫入一筆 sample **/
            if (msiRecordConfig.containerType == CONTAINER_TYPE_MP4V2) {

                /* 將每幀的時間戳記（nanoseconds）寫入獨立的 .txt 檔案，供外部工具對齊影片幀與其他感測器的時間軸 */
                if (msiRecordConfig.saveTimestamp && timestampFile) {
                    long long ts = (long long) data_buf->dwSec * 1000000000LL + (long long) data_buf->dwUSec * 1000LL;
                    fprintf(timestampFile, "%lld\n", ts);
                }

                /* 將一筆 frame 寫入 MP4 容器，失敗時最多重試 ADD_SAMPLE_RETRY_COUNT 次，每次間隔 1 秒
                 * 成功：break 跳出 retry 迴圈，繼續寫入下一筆 frame
                 * 失敗：印 warning log，等待 1 秒後重試
                 * 失敗可能原因：容器內部錯誤、磁碟寫入異常、檔案系統空間不足
                 * 所有重試皆失敗：關閉目前檔案，跳過本批剩餘 frame，等待下一次 IDR swap 後重新開始，不關閉 app */
                int addSampleRet = -1;
                int addSampleTry = 0;
                while (addSampleTry < ADD_SAMPLE_RETRY_COUNT) {
                    addSampleRet = MP4C_AddSample((MP4CHandle *) ptContainerHandle,
                                                  (unsigned int) msiRecordConfig.containerType,
                                                  data_buf->dwTrackID,
                                                  data_buf->chunk_data + 8,
                                                  data_buf->chunk_size - 8,
                                                  data_buf->dwSec, data_buf->dwUSec,
                                                  data_buf->chunk_flags & AVIC_KEYFRAME,
                                                  (unsigned int) msiRecordConfig.frameRateMode);
                    if (addSampleRet == 0) break;  /* 寫入成功，離開 retry 迴圈 */

                    print_msi_logs(LL_WARNING, __FILE__, __LINE__, "[writer] Write frame to container failed, retrying [MP4C_AddSample()]  attempt=%d/%d  idx=%d.\n",
                                   ++addSampleTry, ADD_SAMPLE_RETRY_COUNT, idx);
                    sleep(1);  /* 等待 1 秒後重試 */
                }

                /* 所有重試都失敗：關閉目前檔案，跳過本批剩餘 frame，等下一次 swap 重新開始，不關閉 app */
                if (addSampleRet != 0) {
                    print_msi_logs(LL_ERROR, __FILE__, __LINE__, "[writer] Write frame to container failed after all retries, closing file and skipping batch [MP4C_AddSample()]  attempts=%d  idx=%d.\n",
                                   ADD_SAMPLE_RETRY_COUNT, idx);
                    msi_record_close_file(ptContainerHandle, msiRecordConfig.containerType, msiRecordConfig.frameRateMode, 0);
                    isRecordFileOpen = 0;
                    break;  /* 跳出 frame for 迴圈，本批剩餘資料放棄寫入 */
                }

                /* 累加已寫入的 payload 大小（去掉 8-byte AVIC header），用於判斷是否達到 maxFileBytes 上限而觸發檔案 swap
                 * maxFileBytes == 0 表示不限制大小，無需累加 */
                // if (maxFileBytes > 0)
                //     recordSize += data_buf->chunk_size - 8;
                recordSize += data_buf->chunk_size - 8;
            }

            // 只計算 video track（trackID=0 為 video，1 為 audio），避免音訊 frame 干擾 frame count swap 判斷
            if (data_buf->dwTrackID == 0) recordFrameCnt++;

            /** 超過單檔大小上限：提前結束這輪迴圈 **/
            if (maxFileBytes > 0 && recordSize > maxFileBytes) break;
        }
        /** ====================     寫入容器 結束      ==================== **/

        /* 整批掃完後若檔案仍未開啟，代表本批沒有 IDR frame，無法建立新檔等下一批送來時再重新嘗試 */
        if (isRecordFileOpen && writingUsedSize > 0)
            print_msi_logs(LL_INFO, __FILE__, __LINE__, "[writer] Batch written successfully  recorded=%ums  frames=%u  size=%.2f MB  cost time=%ld ms.\n",
                           (clipEndSec - clipStartSec) * 1000 + (unsigned int)((clipEndUsec - clipStartUsec) / 1000),
                           recordFrameCnt, (double) recordSize / (1024.0 * 1024.0), get_time_millisecond() - batchWriteStartMs);
        else if (!isRecordFileOpen && writingUsedSize > 0)
            print_msi_logs(LL_WARNING, __FILE__, __LINE__, "[writer] No IDR frame found in this batch, waiting for next batch  writingUsedSize=%d.\n", writingUsedSize);

        /** 釋放 WritingArray 使用的 memory chunks **/
        free_memory_chunks();

        /** 所有 frame 已寫入且記憶體已釋放，清除「正在寫入」旗標，告知 add_sample 可以再次觸發 buffer swap **/
        bInWritingStage = 0;

        // 空陣列，繼續等待
        if (data_buf == NULL) continue;

        clipEndSec  = data_buf->dwSec;                                              // 本批最後一幀的時間（秒）
        clipEndUsec = (int) data_buf->dwUSec;                                       // 本批最後一幀的時間（微秒）
        nextTimeMsec = clipEndSec * 1000 + (unsigned int) (clipEndUsec / 1000);     // 換算為毫秒，用於計算下一批的 elapsed 時間

        print_msi_logs(LL_DEBUG, __FILE__, __LINE__, "[writer] Batch written  clipEndSec=%u  clipEndUsec=%d  elapsed=%ums.\n",
                       clipEndSec, clipEndUsec, nextTimeMsec - curTimeMsec);

        /** 判斷是否繼續 commit（尚未達到關檔條件）**/
        const int durationReached = (recordFrameCnt >= (unsigned int) (msiRecordConfig.fps * msiRecordConfig.durationSec))
                                    || ((nextTimeMsec - curTimeMsec) >= (unsigned int) (msiRecordConfig.durationSec * 1000));
        const int sizeReached     = (maxFileBytes > 0 && recordSize > maxFileBytes);

        /** 尚未到輪替時間：Commit 後繼續接收 **/
        if (isRecordFileOpen && !durationReached && !sizeReached && !bForceSave) {
            if (msiRecordConfig.containerType == CONTAINER_TYPE_MP4V2) {
                MP4C_CommitData((MP4CHandle *) ptContainerHandle, (unsigned int) msiRecordConfig.containerType);
            }
            print_msi_logs(LL_DEBUG, __FILE__, __LINE__, "[writer] Container index committed to file [MP4C_CommitData()]  elapsed=%ums  target=%ds.\n",
                           nextTimeMsec - curTimeMsec, msiRecordConfig.durationSec);
            continue;
        }

        /** 關閉當前錄影檔案 **/
        curTimeMsec = nextTimeMsec;
        close_and_reset_record_file();
        forceSwapOnNextIDR = 1;
    }

    EXIT:
    pthread_mutex_unlock(&recordThreadMutex);

    /** 執行緒結束時確保檔案已關閉 **/
    close_and_reset_record_file();

    /** 釋放容器 handle **/
    if (ptContainerHandle) {
        if (msiRecordConfig.containerType == CONTAINER_TYPE_MP4V2) {
            MP4C_Release((MP4CHandle *) ptContainerHandle);
        }
        ptContainerHandle = NULL;
    }

    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[writer] Thread exited.\n");
    pthread_exit(NULL);
}


// MARK: - Record Sample
/*************************************************************************************************************************/
/*                                                     Record Sample                                                     */
/*************************************************************************************************************************/

/**
 * 丟棄所有尚未寫入的緩衝資料（Suspend 或 I/O 過忙時）
 */
void msi_record_reset_sample(void) {
    print_msi_logs(LL_WARNING, __FILE__, __LINE__, "!!! reset samples !!!\n");
    receivedUsedSize = 0;
    frameCount       = 0;
    totalDataSize    = 0;
    frameTimeStart   = 0;
    curMemChunkIdx      = (curMemChunkIdx < MEM_CHUNK_SEG2_IDX) ? MEM_CHUNK_SEG1_IDX : MEM_CHUNK_SEG2_IDX;
    curMemChunkUsedSize = 0;
}

/**
 * 將 receivedArray 中的資料 swap 到 writingArray 並喚醒 writer thread 寫入。
 * 呼叫前須確認 bInWritingStage == 0（writer 已空閒）。
 * 呼叫後 receivedArray 指向空的緩衝區，可繼續接收新資料。
 *
 * @param outNewRecvBuf  [out] 傳回 swap 後新的 receivedArray 起始位址；不需要時傳 NULL
 */
static void swap_and_signal_writer(MSI_RECORD_DATA_BUF_T **outNewRecvBuf) {
    pthread_mutex_lock(&recordThreadMutex);          // 保護 swap 操作與 bInWritingStage 的可見性
    bInWritingStage = 1;                           // 標記 writer 正在寫入，防止 add_sample 再次 swap

    MSI_RECORD_DATA_BUF_T *tmp = receivedArray;   // 暫存 receivedArray 指標以便交換
    receivedArray    = writingArray;             // receivedArray 指向空的那半（原 writingArray）
    writingArray     = tmp;                        // writingArray 指向已收集好的資料（原 receivedArray）
    writingUsedSize  = receivedUsedSize;         // 告知 writer 本批有幾筆資料
    receivedUsedSize = 0;                          // 新的 receivedArray 從頭開始接收
    totalDataSize    = 0;                          // 累計大小歸零，對應新的 receivedArray

    pthread_mutex_lock(&allocateMutex);            // 保護 memory chunk index 的切換
    curWritingSegIdx    = curMemChunkIdx;        // writer 將從目前 chunk 讀取資料
    curMemChunkIdx      = (curMemChunkIdx < MEM_CHUNK_SEG2_IDX) ? MEM_CHUNK_SEG2_IDX : MEM_CHUNK_SEG1_IDX;  // 切換到另一半 chunk 供後續接收使用
    curMemChunkUsedSize = 0;                       // 新 chunk 使用量歸零
    pthread_mutex_unlock(&allocateMutex);

    if (outNewRecvBuf) *outNewRecvBuf = receivedArray;  // 回傳新的 receivedArray 起始位址給呼叫端
    pthread_cond_signal(&recordThreadCond);          // 喚醒 writer thread 開始寫入 writingArray
    pthread_mutex_unlock(&recordThreadMutex);
}


/**
 * [Step 4] 將一筆 bitstream 加入雙緩衝 ReceivedArray
 */
void msi_record_add_sample(const SRB_DATA_BUF_T *bufInfo, int isVideo) {
    // print_msi_logs(LL_DEBUG, __FILE__, __LINE__, "msi record add sample...\n");

    static pthread_mutex_t add_sample_mutex = PTHREAD_MUTEX_INITIALIZER;
    pthread_mutex_lock(&add_sample_mutex);

    /* 指向 received array 中下一個可用的 slot，本幀資料將寫入此處。*/
    MSI_RECORD_DATA_BUF_T *data_buf = receivedArray + receivedUsedSize;

    if (isVideo) {
        data_buf->dwTrackID = 0;

        /* IDR（Instantaneous Decoder Refresh）：
         * 一種特殊的關鍵幀（I frame），除了本身是完整畫面外，還會強制清除 decoder 的參考緩衝區（DPB），使 IDR 之後的幀完全不依賴 IDR 之前的任何資料。
         *
         * 用途：
         *   1. 建檔時必須等到第一個 IDR 才開始錄，確保播放器能正確解碼。
         *   2. 標記為 container stss keyframe，讓播放器 seek 時能跳到正確位置。
         *
         * 各 codec 偵測方式（pbyPayload[4] 為 NAL header byte）：
         *   JPEG  : 每幀皆為完整畫面，永遠視為 IDR
         *   H.264 : NAL type 5（IDR slice）或 7（SPS，通常與 IDR 一起出現）
         *   H.265 : NAL type 0x2a（IDR_W_RADL）或 0x40（IDR_N_LP）
         */
        const int isIDR = msi_record_is_idr(bufInfo);
        // print_msi_logs(LL_DEBUG, __FILE__, __LINE__, "is IDE: %d\n", isIDR);

        /*
         * IDR 到達時才評估是否需要 swap buffer（換檔或輪替）。
         * 只在 IDR 邊界 swap 有兩個好處：
         *   1. 確保 writing array 的第一幀是關鍵幀，writer 能直接建檔而無需跳過非 IDR 幀。
         *   2. 避免在 P/B frame 中途切割，保持 GOP 完整性。
         *
         * Swap 觸發條件（三選一，且 writer 不在寫入中）：
         *   size     : 累積資料量已達記憶體上限（避免 OOM）
         *   count    : frame 數量接近陣列上限（避免越界）
         *   duration : 錄影時間達到設定的片段長度（正常輪替）
         */
        if (isIDR) {
            VMF_VENC_STREAM_DATA_HDR *hdr = (VMF_VENC_STREAM_DATA_HDR *) bufInfo->pbyHdr;
            long long idrPtsMs = (long long) hdr->dwFrameSec * 1000LL + (long long) (hdr->dwFrameUSec / 1000);  // 本幀 IDR 的 PTS（ms）
            if (frameTimeStart == 0)
                frameTimeStart = idrPtsMs;

            const int condMemFull         = ((totalDataSize + hdr->dwDataBytes + 8) >= (unsigned int) MEM_CHUNK_MAX_SIZE);  // receivedArray 累積資料量（含本幀）快爆記憶體上限
            const int condArrayFull       = (receivedUsedSize >= (MAX_ARRAY_SIZE - 100));                                    // frame 數量快超過陣列邊界
            const int condDurationReached = ((idrPtsMs - frameTimeStart) >= (long long) msiRecordConfig.durationSec * 1000LL);  // 錄製時長達到設定的片段長度
            const int condWriterIdle      = !bInWritingStage;                                                                // writer 不在寫入中，才允許 swap；防止 writingArray 被覆蓋
            const int condForceSwap       = forceSwapOnNextIDR && (receivedUsedSize > 0);                                    // resume 後在第一個有資料的 IDR 立刻強制 swap
            const int shouldSwap          = (condMemFull || condArrayFull || condDurationReached || condForceSwap) && condWriterIdle;
            print_msi_logs(LL_DEBUG, __FILE__, __LINE__,
                           "[swap check]\n"
                           "  size      = %d  (totalDataSize+dwDataBytes+8=%u >= MEM_CHUNK_MAX_SIZE=%u)\n"
                           "  count     = %d  (receivedUsedSize=%d >= MAX_ARRAY_SIZE-100=%d)\n"
                           "  duration  = %d  (elapsed=%lldms >= durationSec=%ds)\n"
                           "  force     = %d  (forceSwapOnNextIDR=%d)\n"
                           "  writing   = %d  (bInWritingStage=%d)\n"
                           "  shouldSwap= %d\n",
                           condMemFull,         totalDataSize + hdr->dwDataBytes + 8,  MEM_CHUNK_MAX_SIZE,
                           condArrayFull,        receivedUsedSize,                      MAX_ARRAY_SIZE - 100,
                           condDurationReached,  idrPtsMs - frameTimeStart,             msiRecordConfig.durationSec,
                           condForceSwap,        forceSwapOnNextIDR,
                           condWriterIdle,       bInWritingStage,
                           shouldSwap);

            if (shouldSwap) {
                forceSwapOnNextIDR = 0;

                if (frameCount >= (int) (msiRecordConfig.fps * msiRecordConfig.durationSec))
                    frameCount = 0;

                if ((idrPtsMs - frameTimeStart) > (long long) msiRecordConfig.durationSec * 1000LL)
                    frameTimeStart = idrPtsMs;

                swap_and_signal_writer(&data_buf);
            }
            data_buf->bIsIDR = 1;

        } else {
            data_buf->bIsIDR = 0;
        }

    } else {
        data_buf->dwTrackID = 1;
        data_buf->bIsIDR    = 0;
    }

    memcpy(data_buf, bufInfo->pbyHdr, 16);

    if (isVideo)
        lastReceivedFrameMs = data_buf->dwSec * 1000 + data_buf->dwUSec / 1000;

    data_buf->chunk_size = data_buf->iPayloadLen + 8;
    data_buf->chunk_data = (unsigned char *) allocate_memory(data_buf->chunk_size);
    if (data_buf->chunk_data == NULL) {
        pthread_mutex_unlock(&add_sample_mutex);
        return;
    }

    totalDataSize += data_buf->iPayloadLen;

    dma_1d_copy(ptDmaHandle, ptDma1dDesc,
                data_buf->chunk_data + 8,
                bufInfo->pbyPayload,
                data_buf->iPayloadLen,
                !isVideo);

    unsigned int *value = (unsigned int *) data_buf->chunk_data;
    if (isVideo) {
        value[0]              = MAKEFOURCC('0', 48, 'd', 'c');  // "00dc"
        data_buf->chunk_flags = data_buf->bIsIDR ? AVIC_KEYFRAME : AVIC_NONE;
        ++frameCount;
    } else {
        value[0]              = MAKEFOURCC('0', 49, 'w', 'b');  // "01wb"
        data_buf->chunk_flags = AVIC_KEYFRAME;
    }
    value[1] = data_buf->iPayloadLen;

    if (++receivedUsedSize >= MAX_ARRAY_SIZE) {
        print_msi_logs(LL_WARNING, __FILE__, __LINE__, "!!! I/O busy, drop data !!!\n");
        msi_record_reset_sample();
    }

    pthread_mutex_unlock(&add_sample_mutex);
}


// MARK: -  Video Receiver
/*
 * SRB / SCM dispatch helpers（private，僅供 receiver threads 使用）
 * 依 useScm 決定呼叫 SRB 或 SCM API，讓 thread 本身保持乾淨。
 */
static inline int  video_get_buf(SRB_DATA_BUF_T *b)  { return useScm ? get_scm_buffer(videoScmHandle, b)      : get_srb_buffer(videoSrbHandle, b);      }
static inline void video_release_buf(void)             { if (useScm) release_scm_buffer(videoScmHandle);        else release_srb_buffer(videoSrbHandle);    }
static inline void video_send_event(SRB_EVENT_TYPE_E e){ if (useScm) send_scm_event(videoScmHandle, e);         else send_srb_event(videoSrbHandle, e);      }
static inline void video_clear_buf(void)               { if (!useScm) clear_srb_write_buffer(videoSrbHandle);  }

/**
 * 視訊接收執行緒
 */
void *msi_record_video_receiver() {
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "*************************************************\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "**********     Video Receiver Thread   **********\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "*************************************************\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[video] Thread starting...\n");

    SRB_DATA_BUF_T bufInfo;

    video_send_event(SRB_EVENT_NEED_CONF);        // Request codec config (SPS/PPS) from encoder
    video_send_event(SRB_EVENT_NEED_INTRA);       // Request an IDR frame so recording starts with a keyframe
    video_send_event(SRB_EVENT_BITSTREAM_START);  // Tell encoder to begin sending bitstream

    while (running) {
        // if (msiRecordCmd == MSI_RECORD_CMD_SHUTDOWN) break;
        if (msiRecordStatus == MSI_RECORD_STATUS_SHUTTING_DOWN || msiRecordStatus == MSI_RECORD_STATUS_SHUTDOWN_FINISH) break;

        // if (msiRecordCmd == MSI_RECORD_CMD_PAUSED) {
        if (msiRecordStatus == MSI_RECORD_STATUS_PAUSING || msiRecordStatus == MSI_RECORD_STATUS_PAUSE)  {
            pthread_mutex_lock(&videoMutex);
            video_release_buf();             /* 釋放目前持有的 SRB buffer */
            video_clear_buf();               /* 清空 SRB write buffer */
            videoPause = 1;                /* 告訴 msi_record_suspend() 我已暫停 */

            /* 阻塞等待 msi_record_resume() 的 signal：
             *   - cond_wait 內部自動釋放 mutex，讓 msi_record_pause() 能讀到 videoPause=1
             *   - 收到 signal 後重新持有 mutex 才返回（非 spurious wakeup 也可能返回， 但因 cmd 仍為 PAUSED，外層 if 不保護此情況；若需嚴格防護請改為 while loop）
             *   - msi_record_resume() 保證先將 msiRecordCmd 設回 NONE 再 signal， 所以返回後繼續執行不會再次進入暫停 block */
            pthread_cond_wait(&videoCond, &videoMutex);

            videoPause = 0;                /* 標記已恢復 */
            pthread_mutex_unlock(&videoMutex);
        }

        int ret = video_get_buf(&bufInfo);

        // Codec config (SPS/PPS) arrives first; cache it for container initialization
        if (ret == SRB_GET_RESULT_CONF) {
            unsigned int *values = (unsigned int *) bufInfo.pbyHdr;
            if (videoConfData) free(videoConfData);
            videoConfData = (unsigned char *) malloc(values[1]);
            if (videoConfData)
                memcpy(videoConfData, bufInfo.pbyPayload, values[1]);

            /* pbyPayload 格式：[0]=FourCC [1]=width [2]=height [3]=bIsSvc [4]=SpsSize [5]=PpsSize */
            unsigned int *p = (unsigned int *) bufInfo.pbyPayload;
            videoWidth  = p[1];
            videoHeight = p[2];
            char szCodec[16];
            msi_record_get_codec_str(p[0], szCodec, sizeof(szCodec));
            print_msi_logs(LL_INFO, __FILE__, __LINE__, "[video] Codec config received  size=%u  codec=%s  %ux%u  sps=%u B  pps=%u B.\n",
                           values[1], szCodec, p[1], p[2], p[4], p[5]);

        // Encoded video frame; only add sample after codec config is ready
        } else if (ret == SRB_GET_RESULT_DATA) {
            if (videoConfData != NULL) {
                msi_record_add_sample(&bufInfo, 1);
            } else {
                // Conf not yet received; request it again
                print_msi_logs(LL_WARNING, __FILE__, __LINE__, "[video] video data arrived but codec config not ready, requesting config again.\n");
                video_send_event(SRB_EVENT_NEED_CONF);
                video_send_event(SRB_EVENT_NEED_INTRA);
            }

        } else {
            print_msi_logs(LL_WARNING, __FILE__, __LINE__, "[video] video_get_buf() failed with ret=%d.\n", ret);
        }
    }

    video_send_event(SRB_EVENT_BITSTREAM_STOP);
    video_release_buf();
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[video] Thread exited.\n");
    return NULL;
}


// MARK: - Audio Receiver
/*************************************************************************************************************************/
/*                                                    Audio Receiver                                                     */
/*************************************************************************************************************************/

static inline int  audio_get_buf(SRB_DATA_BUF_T *b)  { return useScm ? get_scm_buffer(audioScmHandle, b)      : get_srb_buffer(audioSrbHandle, b);      }
static inline void audio_release_buf(void)             { if (useScm) release_scm_buffer(audioScmHandle);        else release_srb_buffer(audioSrbHandle);    }
static inline void audio_send_event(SRB_EVENT_TYPE_E e){ if (useScm) send_scm_event(audioScmHandle, e);         else send_srb_event(audioSrbHandle, e);      }
static inline void audio_clear_buf(void)               { if (!useScm) clear_srb_write_buffer(audioSrbHandle);  }

/**
 * 音訊接收執行緒
 */
void *msi_record_audio_receiver() {
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "*************************************************\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "**********     Audio Receiver Thread   **********\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "*************************************************\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[audio] Thread starting...\n");

    SRB_DATA_BUF_T bufInfo;
    int ret;

    audio_send_event(SRB_EVENT_NEED_CONF);
    audio_send_event(SRB_EVENT_BITSTREAM_START);

    while (1) {
        // if (msiRecordCmd == MSI_RECORD_CMD_SHUTDOWN) break;
        if (msiRecordStatus == MSI_RECORD_STATUS_SHUTTING_DOWN || msiRecordStatus == MSI_RECORD_STATUS_SHUTDOWN_FINISH) break;

        // if (msiRecordCmd == MSI_RECORD_CMD_PAUSED) {
        if (msiRecordStatus == MSI_RECORD_STATUS_PAUSING || msiRecordStatus == MSI_RECORD_STATUS_PAUSE) {
            pthread_mutex_lock(&audioMutex);
            audio_release_buf();
            audio_clear_buf();
            audioPause = 1;
            pthread_cond_wait(&audioCond, &audioMutex);
            audioPause = 0;
            pthread_mutex_unlock(&audioMutex);
        }

        pthread_mutex_lock(&audioMutex);
        ret = audio_get_buf(&bufInfo);
        pthread_mutex_unlock(&audioMutex);

        if (ret == SRB_GET_RESULT_DATA) {
            if (audioConfData != NULL) {
                msi_record_add_sample(&bufInfo, 0);
            } else {
                audio_send_event(SRB_EVENT_NEED_CONF);
            }
        } else if (ret == SRB_GET_RESULT_CONF) {
            unsigned int *values = (unsigned int *) bufInfo.pbyHdr;
            if (audioConfData) free(audioConfData);
            audioConfData = (unsigned char *) malloc(values[1]);
            if (audioConfData)
                memcpy(audioConfData, bufInfo.pbyPayload, values[1]);
            print_msi_logs(LL_INFO, __FILE__, __LINE__, "[audio] Codec config received  size=%u B.\n", values[1]);
        }
    }

    audio_send_event(SRB_EVENT_BITSTREAM_STOP);
    audio_release_buf();
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[audio] Thread exited.\n");
    return NULL;
}




// MARK: - Record Controller
/*************************************************************************************************************************/
/*                                                   Record Controller                                                   */
/*************************************************************************************************************************/

static void msi_record_broadcast_status(void);    /* forward declaration; defined in Socket section */

/**
 * msi_record_pause - 暫停所有錄影執行緒並關閉目前的錄影檔。
 *
 * Steps:
 *   1. 喚醒 SRB/SCM 讀取執行緒，讓它們有機會看到 PAUSING 狀態。
 *   2. 等待 Video Thread 進入暫停狀態（videoPause=1）。
 *   3. 等待 Audio Thread 進入暫停狀態（audioPause=1）。
 *   4. 等待上一批寫入完成（避免 writingArray 仍在使用中就 swap）。
 *   5. 將 receivedArray 中尚未寫入的資料 flush 到檔案。
 *   6. 等待 Writer Thread 進入暫停狀態（writerPause=1）。
 *   7. 關閉目前的錄影檔（讓 resume 後從新 IDR 開始一個乾淨的新檔）。
 *   8. 重置 sample counter 並將狀態更新為 PAUSE。
 *   9. 廣播 PAUSE 狀態給所有已連線的 controller client。
 */
static void msi_record_pause(void) {
    msiRecordStatus = MSI_RECORD_STATUS_PAUSING;
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[pause] >>>>>>>>>>     PAUSE PROCEDURE START     <<<<<<<<<<\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[pause] current status: %s (%d)\n", msi_record_status_to_str(msiRecordStatus), msiRecordStatus);
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");
    // msiRecordCmd = MSI_RECORD_CMD_PAUSED;

    /* Step 1: 喚醒 SRB/SCM 讀取執行緒，讓它們有機會看到 PAUSED 命令 */
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[pause] step 1: waking up SRB/SCM readers...\n");
    if (useScm) {
        if (videoScmHandle) wakeup_scm_reader(videoScmHandle);
        if (audioScmHandle) wakeup_scm_reader(audioScmHandle);
    } else {
        if (videoSrbHandle) wakeup_srb_reader(videoSrbHandle);
        if (audioSrbHandle) wakeup_srb_reader(audioSrbHandle);
    }
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[pause] step 1: SRB/SCM readers woken up. OK\n");

    /* Step 2: 等待 Video Thread 進入暫停狀態 */
    if (msiRecordConfig.receiveVideo) {
        print_msi_logs(LL_INFO, __FILE__, __LINE__, "[pause] step 2: waiting for video thread to pause...\n");
        while (!videoPause) usleep(10000);
        print_msi_logs(LL_INFO, __FILE__, __LINE__, "[pause] step 2: video thread paused. OK\n");
    } else {
        print_msi_logs(LL_INFO, __FILE__, __LINE__, "[pause] step 2: skipped (receiveVideo disabled)\n");
    }

    /* Step 3: 等待 Audio Thread 進入暫停狀態 */
    if (msiRecordConfig.receiveAudio) {
        print_msi_logs(LL_INFO, __FILE__, __LINE__, "[pause] step 3: waiting for audio thread to pause...\n");
        while (!audioPause) usleep(10000);
        print_msi_logs(LL_INFO, __FILE__, __LINE__, "[pause] step 3: audio thread paused. OK\n");
    } else {
        print_msi_logs(LL_INFO, __FILE__, __LINE__, "[pause] step 3: skipped (receiveAudio disabled)\n");
    }

    /* Step 4: 等待上一批寫入完成（避免 writingArray 仍在使用中就 swap） */
    if (bInWritingStage) {
        print_msi_logs(LL_INFO, __FILE__, __LINE__, "[pause] step 4: waiting for in-progress write to finish...\n");
        while (bInWritingStage) usleep(10000);
        print_msi_logs(LL_INFO, __FILE__, __LINE__, "[pause] step 4: in-progress write finished. OK\n");
    } else {
        print_msi_logs(LL_INFO, __FILE__, __LINE__, "[pause] step 4: skipped (no write in progress)\n");
    }

    /* Step 5: 把 receivedArray 中尚未寫入的資料 flush 到檔案後再真正 pause */
    if (receivedUsedSize > 0) {
        print_msi_logs(LL_INFO, __FILE__, __LINE__, "[pause] step 5: flushing %d buffered frames to file...\n", receivedUsedSize);
        swap_and_signal_writer(NULL);
        while (bInWritingStage) usleep(10000);
        print_msi_logs(LL_INFO, __FILE__, __LINE__, "[pause] step 5: flush complete. OK\n");
    } else {
        print_msi_logs(LL_INFO, __FILE__, __LINE__, "[pause] step 5: no buffered frames to flush. OK\n");
    }

    /* Step 6: 等待 Writer Thread 進入暫停狀態 */
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[pause] step 6: waiting for writer thread to pause...\n");
    while (!writerPause) usleep(10000);
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[pause] step 6: writer thread paused. OK\n");

    /* Step 7: 直接關閉錄影檔，讓 resume 後從新 IDR 開始一個乾淨的新檔
     * 此時 writer 已確認進入 cond_wait 且 bInWritingStage=0，直接操作安全 */
    if (isRecordFileOpen) {
        print_msi_logs(LL_INFO, __FILE__, __LINE__, "[pause] step 7: closing recording file  path=%s.\n", recordFilePath);
        close_and_reset_record_file();
        print_msi_logs(LL_INFO, __FILE__, __LINE__, "[pause] step 7: recording file closed. OK\n");
    } else {
        print_msi_logs(LL_INFO, __FILE__, __LINE__, "[pause] step 7: skipped (no recording file open)\n");
    }

    /* Step 8: 重置 sample counter 並更新錄影狀態為 PAUSE */
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[pause] step 8: resetting sample counter and updating status...\n");
    msi_record_reset_sample();
    msiRecordStatus = MSI_RECORD_STATUS_PAUSE;
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[pause] step 8: sample counter reset, status set to PAUSE. OK\n");

    /* Step 9: 主動推送目前狀態給所有已連線的 controller client */
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[pause] step 9: broadcasting PAUSE status to connected clients...\n");
    msi_record_broadcast_status();
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[pause] step 9: broadcast complete. OK\n");

    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[pause] current status: %s (%d)\n", msi_record_status_to_str(msiRecordStatus), msiRecordStatus);
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[pause] >>>>>>>>>>     PAUSE PROCEDURE DONE      <<<<<<<<<<\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");
}

/**
 * msi_record_resume - 恢復所有被暫停的錄影執行緒並開始新的錄影檔。
 *
 * Steps:
 *   1. 設定 forceSwapOnNextIDR flag，讓第一個 IDR 邊界立刻建立新檔，避免等滿 durationSec 才建檔。
 *   2. 喚醒 Video / Audio Thread（發送 cond_signal），讓它們繼續接收資料。
 *   3. 主動向 encoder 要求補一個 IDR frame，縮短等待第一個 IDR 的時間。
 */
static void msi_record_resume(void) {
    msiRecordStatus = MSI_RECORD_STATUS_RESUMING;
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[resume] >>>>>>>>>>     RESUME PROCEDURE START    <<<<<<<<<<\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[resume] current status: %s (%d)\n", msi_record_status_to_str(msiRecordStatus), msiRecordStatus);
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");

    /* Step 1: 設定 forceSwapOnNextIDR，讓第一個 IDR 邊界立刻建立新檔 */
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[resume] step 1: setting forceSwapOnNextIDR flag...\n");
    forceSwapOnNextIDR = 1;
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[resume] step 1: forceSwapOnNextIDR set. OK\n");

    /* Step 2: 喚醒 Video / Audio Thread，讓它們繼續接收資料 */
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[resume] step 2: signaling video/audio threads to wake up...\n");
    pthread_cond_signal(&videoCond);
    pthread_cond_signal(&audioCond);
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[resume] step 2: video/audio threads signaled. OK\n");

    /* Step 3: 主動要求 encoder 補一個 IDR frame，縮短等待第一個 IDR 的時間 */
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[resume] step 3: requesting IDR frame from encoder...\n");
    video_send_event(SRB_EVENT_NEED_INTRA);
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[resume] step 3: IDR request sent. OK\n");

    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[resume] current status: %s (%d)\n", msi_record_status_to_str(msiRecordStatus), msiRecordStatus);
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[resume] >>>>>>>>>>     RESUME PROCEDURE DONE     <<<<<<<<<<\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");
}

/**
 * msi_record_shutdown - 完整關閉所有錄影執行緒並終止程序。
 *
 * Steps:
 *   1. 呼叫 msi_record_pause() flush 剩餘 buffer 到檔案，並確認所有 thread 進入暫停狀態。
 *   2. 廣播 SHUTDOWN_FINISH 狀態給所有已連線的 controller client，並等待各 client 回應。
 *   3. 設 running=0 與 msgTerminate=1，讓所有 while(running) 退出。
 *   4. 關閉 socket server，解除 accept() 阻塞讓 socket thread 退出。
 *   5. 喚醒因 pause 而卡在 cond_wait 的 Video / Audio Thread。
 *   6. 停止 Writer Thread（設 bWriterRunning=0 並發送 cond_signal）。
 *   7. 喚醒 Checker Thread 讓它立即退出。
 */
static void msi_record_shutdown(void) {
    msiRecordStatus = MSI_RECORD_STATUS_SHUTTING_DOWN;
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[shutdown] >>>>>>>>>>    SHUTDOWN PROCEDURE START   <<<<<<<<<<\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[shutdown] current status: %s (%d)\n", msi_record_status_to_str(msiRecordStatus), msiRecordStatus);
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");

    /* Step 1: flush buffer 到檔案後讓所有 thread 進入暫停狀態 */
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[shutdown] step 1: flushing remaining buffer to file before stopping...\n");
    msi_record_pause();
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[shutdown] step 1: flush complete. OK\n");

    /* Step 2: 廣播 SHUTDOWN 給所有已連線的 client（須在 running=0 之前，確保 socket 尚未關閉） */
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[shutdown] step 2: broadcasting SHUTDOWN_FINISH status to connected clients...\n");
    msiRecordStatus = MSI_RECORD_STATUS_SHUTDOWN_FINISH;
    msi_record_broadcast_status();
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[shutdown] step 2: broadcast complete. OK\n");

    /* Step 3: 設 running=0，讓所有 thread 的 while(running) 退出 */
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[shutdown] step 3: setting running=0 and msgTerminate=1...\n");
    running = 0;
    msgTerminate = 1;
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[shutdown] step 3: done. OK\n");

    /* Step 4: 讓 socket thread 的 accept() 解除阻塞 */
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[shutdown] step 4: shutting down socket server...\n");
    msi_socket_server_shutdown(msiSocketServerId);
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[shutdown] step 4: socket server shutdown. OK\n");

    /* Step 5: 喚醒因 pause 而卡在 cond_wait 的 video / audio 執行緒 */
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[shutdown] step 5: waking up paused video/audio threads...\n");
    pthread_cond_signal(&videoCond);
    pthread_cond_signal(&audioCond);
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[shutdown] step 5: done. OK\n");

    /* Step 6: 停止 writer 執行緒 */
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[shutdown] step 6: stopping writer thread...\n");
    bWriterRunning = 0;
    pthread_cond_signal(&recordThreadCond);
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[shutdown] step 6: writer thread signaled to stop. OK\n");

    /* Step 7: 喚醒 checker 執行緒以便立即退出 */
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[shutdown] step 7: waking up checker thread...\n");
    pthread_cond_signal(&checkerCond);
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[shutdown] step 7: done. OK\n");

    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[shutdown] current status: %s (%d)\n", msi_record_status_to_str(msiRecordStatus), msiRecordStatus);
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[shutdown] >>>>>>>>>>    SHUTDOWN PROCEDURE DONE    <<<<<<<<<<\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");
}

// MARK: - Socket Thread
/*************************************************************************************************************************/
/*                                                        Socket                                                         */
/*************************************************************************************************************************/
/**
 * 將 client socket 加入全域連線列表，供 broadcast 使用。
 * 應於 socket client thread 啟動時呼叫。
 *
 * @param socketId  已建立的 client socket fd
 */
static void msi_record_client_register(int socketId) {
    pthread_mutex_lock(&clientListMutex);
    for (int i = 0; i < MSI_RECORD_SOCKET_MAX_CLIENTS; i++) {
        if (connectedClientSockets[i] < 0) {
            connectedClientSockets[i] = socketId;
            connectedClientCount++;
            break;
        }
    }
    pthread_mutex_unlock(&clientListMutex);
}

/**
 * 將 client socket 從全域連線列表移除。
 * 應於 socket client thread 結束前呼叫。
 *
 * @param socketId  即將關閉的 client socket fd
 */
static void msi_record_client_unregister(int socketId) {
    pthread_mutex_lock(&clientListMutex);
    for (int i = 0; i < MSI_RECORD_SOCKET_MAX_CLIENTS; i++) {
        if (connectedClientSockets[i] == socketId) {
            connectedClientSockets[i] = -1;
            connectedClientCount--;
            break;
        }
    }
    pthread_mutex_unlock(&clientListMutex);
}

/**
 * 主動推送目前 msiRecordStatus 給所有已連線的 client（fire-and-forget，不等待 ACK）。
 * requestId = 0 表示 unsolicited push（非 client 請求的回應）。
 * 供 pause / resume 等狀態轉換完成後通知 controller 使用。
 */
static void msi_record_broadcast_status(void) {
    MSI_RECORD_SOCKET_RES_T res = {0};
    res.requestId  = 0;
    res.cmd        = MSI_RECORD_SOCKET_CMD_NONE;
    res.result     = 0;
    res.status     = msiRecordStatus;
    res.info.width  = videoWidth;
    res.info.height = videoHeight;
    res.info.fps    = (uint32_t) msiRecordConfig.fps;

    pthread_mutex_lock(&clientListMutex);
    for (int i = 0; i < MSI_RECORD_SOCKET_MAX_CLIENTS; i++) {
        if (connectedClientSockets[i] < 0) continue;
        const int fd = connectedClientSockets[i];
        if (msi_socket_send(fd, &res, sizeof(res)) < 0) {
            print_msi_logs(LL_ERROR, __FILE__, __LINE__, "[broadcast_status] send to client %d failed\n", fd);
        } else {
            print_msi_logs(LL_INFO, __FILE__, __LINE__, "[broadcast_status] pushed status=%s (%d) to client %d\n",
                           msi_record_status_to_str(res.status), res.status, fd);
        }
    }
    pthread_mutex_unlock(&clientListMutex);
}

/**
 * Socket client 處理執行緒。
 *
 * 每當 msi_record_socket_thread_method 接受一個新的 client 連線，
 * 即建立此執行緒持續與該 client 溝通，直到 client 主動斷線或 running=0。
 * 結束後自行關閉連線並退出，由 pthread_detach 負責回收資源。
 *
 * @param arg  heap-allocated int*，內含 client socketId；函式內部負責 free
 */
static void *msi_record_socket_client_thread_method(void *arg) {
    const int clientSocketId = *(int *)arg;
    free(arg);

    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "*************************************************************\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "**********     MSI Record Socket Client Thread     **********\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "*************************************************************\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "Socket client thread starting (socketId=%d)... \n", clientSocketId);
    msi_record_client_register(clientSocketId);

    while (running) {
        /* 接收 client 指令 */
        MSI_RECORD_SOCKET_REQ_T req = {0};
        if (msi_socket_recv(clientSocketId, &req, sizeof(req)) < 0) {
            print_msi_logs(LL_INFO, __FILE__, __LINE__, "Socket client (socketId=%d) disconnected or recv failed, closing thread.\n", clientSocketId);
            break;
        }

        MSI_RECORD_SOCKET_RES_T res = {0};
        res.requestId   = req.requestId;
        res.cmd          = req.cmd;
        res.result       = 0;
        res.status       = msiRecordStatus;
        res.info.width   = videoWidth;
        res.info.height  = videoHeight;
        res.info.fps     = (uint32_t) msiRecordConfig.fps;
        uint32_t clipStartMs = clipStartSec * 1000 + (uint32_t)(clipStartUsec / 1000);
        res.info.recordedMs = (isRecordFileOpen && lastReceivedFrameMs >= clipStartMs) ? (lastReceivedFrameMs - clipStartMs) : 0;

        /* 先送回 response，再執行指令，避免執行期間（尤其 SHUTDOWN broadcast ack 等待）造成死鎖 */
        if (msi_socket_send(clientSocketId, &res, sizeof(res)) < 0) {
            print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Socket send response failed (socketId=%d)\n", clientSocketId);
        }

        switch (req.cmd) {
            case MSI_RECORD_SOCKET_CMD_GET_STATUS:
                print_msi_logs(LL_INFO, __FILE__, __LINE__,
                               "Socket cmd: GET_STATUS (socketId=%d) -> response: requestId=%u, result=%d, status=%s (%d), info=[%ux%u %ufps recorded=%ums (%um%us)]\n",
                               clientSocketId,
                               res.requestId, res.result,
                               msi_record_status_to_str(res.status), res.status,
                               res.info.width, res.info.height, res.info.fps,
                               res.info.recordedMs, res.info.recordedMs / 60000, (res.info.recordedMs % 60000) / 1000);
                break;

            case MSI_RECORD_SOCKET_CMD_PAUSED:
                print_msi_logs(LL_INFO, __FILE__, __LINE__, "Socket cmd: SUSPEND (socketId=%d)\n", clientSocketId);
                msi_record_pause();
                break;

            case MSI_RECORD_SOCKET_CMD_RESUME:
                print_msi_logs(LL_INFO, __FILE__, __LINE__, "Socket cmd: RESUME (socketId=%d)\n", clientSocketId);
                msi_record_resume();
                break;

            case MSI_RECORD_SOCKET_CMD_SHUTDOWN:
                print_msi_logs(LL_INFO, __FILE__, __LINE__, "Socket cmd: SHUTDOWN (socketId=%d)\n", clientSocketId);
                msi_record_shutdown();
                break;

            default:
                break;
        }
    }

    msi_record_client_unregister(clientSocketId);
    msi_socket_connection_close(clientSocketId);
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "Socket client thread exited (socketId=%d).\n", clientSocketId);
    return NULL;
}

/**
 * Socket thread：建立 Unix Domain Socket server，持續等待 client 連線。
 * 每個 client 連線後開一個獨立 thread 處理，自己繼續等待下一個 client。
 *
 * socket 路徑：
 *   有 uid：/tmp/msi_record/{uid}/msi_record.sock
 *   無 uid：/tmp/msi_record/msi_record.sock
 */
static void *msi_record_socket_thread_method() {
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "******************************************************\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "**********     MSI Record Socket Thread     **********\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "******************************************************\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "Socket thread starting...\n");

    char msiSocketDir[256];
    if (appUid && appUid[0])
        snprintf(msiSocketDir, sizeof(msiSocketDir), MSI_RECORD_SOCKET_DIR "/%s", appUid);
    else
        snprintf(msiSocketDir, sizeof(msiSocketDir), MSI_RECORD_SOCKET_DIR);

    msiSocketServerId = msi_socket_server_create(msiSocketDir, MSI_RECORD_SOCKET_NAME, MSI_RECORD_SOCKET_MAX_CLIENTS);
    if (msiSocketServerId < 0) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Failed to create socket server.\n");
        pthread_exit(NULL);
    }

    while (running) {
        /* 阻塞等待 client 連線；shutdown() 或 close() 會讓此呼叫返回 -1 以便退出迴圈 */
        const int clientSocketId = msi_socket_server_accept(msiSocketServerId);
        if (clientSocketId < 0) break;

        int *arg = malloc(sizeof(int));
        if (!arg) {
            print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Failed to allocate memory for client thread arg (socketId=%d), dropping client connection.\n", clientSocketId);
            msi_socket_connection_close(clientSocketId);
            continue;
        }
        *arg = clientSocketId;

        pthread_t clientThread;
        pthread_create(&clientThread, NULL, msi_record_socket_client_thread_method, arg);
        pthread_detach(clientThread);
    }

    msi_socket_server_close(msiSocketServerId);
    msiSocketServerId = -1;

    print_msi_logs(LL_INFO, __FILE__, __LINE__, "Socket thread exited.\n");
    pthread_exit(NULL);
}


// MARK: - Signal Kill
/**
 * Signal 處理函式
 */
void signal_kill(int signo) {
    if (signo == SIGSEGV) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Segmentation fault (signal %d)，強制結束。\n", signo);
        exit(1);
    }
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "收到 Signal %d，準備結束程式。\n", signo);
    msi_record_shutdown();
}


/**
 * Print usage
 */
void print_usage(const char *programName) {
    fprintf(stderr,
            "Usage:\n"
            "    %s [-c msi_record_config_file] [-l log_config_file] [-t 0/1] [-h]\n"
            "Options:\n"
            "    -l log_config_file         Log configuration file (msi_log_config.ini)\n"
            "    -c msi_record_config_file  Configuration file of MSI Record\n"
            "    -t 0/1                     Bitstream memory type: 0=SRB (default), 1=SCM\n"
            "    -h                         This help\n",
            programName);
}


// MARK: - Main
/*****************************************************************************/
/*                               Main Function                               */
/*****************************************************************************/
int main(int argc, char *argv[]) {
    /** Parse command line arguments **/
    int opt;
    while ((opt = getopt(argc, argv, "u:l:c:t:h")) != -1) {
        switch (opt) {
            case 'u':
                appUid = strdup(optarg);
                break;
            case 'l':
                msiLogConfigPath = strdup(optarg);
                break;
            case 'c':
                msiRecordConfigPath = strdup(optarg);
                break;
            case 't':
                useScm = (atoi(optarg) == 1) ? 1 : 0;
                break;
            case 'h':
            default:
                print_usage(argv[0]);
                return 1;
        }
    }

    /* crash test: NULL dereference → SIGSEGV — remove after verification */
    // *(int *)0 = 42;

    // set log default settings
    set_logs_app_name(LOG_APP_NAME);
    if (appUid) set_logs_app_uid(appUid);
    init_logs_file(LOG_FILE_DEFAULT_PATH);

    force_print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "\n");
    force_print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "==========          MSI Record          ==========\n");
    force_print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "Version    : %s\n", VERSION);
    force_print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "UID        : %s\n", appUid              ? appUid              : "(null)");
    force_print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "Log config : %s\n", msiLogConfigPath    ? msiLogConfigPath    : "(null)");
    force_print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "Config     : %s\n", msiRecordConfigPath ? msiRecordConfigPath : "(null)");
    force_print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "Type       : %s\n", useScm ? "SCM" : "SRB");
    force_print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "==================================================\n");

    if (msiLogConfigPath == NULL) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Log config file is required. Use -l <log_config_file>\n");
        print_usage(argv[0]);
        return 1;
    }
    if (msiRecordConfigPath == NULL) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "MSI record config file is required. Use -c <msi_record_config_file>\n");
        print_usage(argv[0]);
        return 1;
    }


    /***********************************************************/
    /**                   Configuration                       **/
    /***********************************************************/
    memset(&msiRecordConfig, 0, sizeof(MSI_RECORD_CONFIG_INFO_T));
    const long t_start = get_time_millisecond();
    load_config();
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "load_config() took %ld ms\n", get_time_millisecond() - t_start);
    // exit(0);

    if (validate_msi_record_config(&msiRecordConfig) != 0) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Config validation failed. Exiting.\n");
        free(msiRecordConfigPath);
        return 1;
    }


    /***********************************************************/
    /**                         Log                           **/
    /***********************************************************/
    set_log_level_from_string(msiLogConfig.logLevel);
    set_log_file_level_from_string(msiLogConfig.logFileLevel);
    if (msiLogConfig.logMaxSizeMb > 0)
        set_logs_max_total_size_mb(msiLogConfig.logMaxSizeMb);
    set_logs_cleanup_interval_sec(msiLogConfig.logCleanupIntervalSec);
    start_log_cleanup_thread();


    /***********************************************************/
    /**                      Set Signal                       **/
    /***********************************************************/
    signal(SIGINT,  signal_kill);
    signal(SIGTERM, signal_kill);
    signal(SIGHUP,  signal_kill);
    signal(SIGSEGV, signal_kill);
    signal(SIGPIPE, SIG_IGN);

    /***********************************************************/
    /**              Open Timestamp File (optional)           **/
    /***********************************************************/
    if (msiRecordConfig.saveTimestamp && msiRecordConfig.timestampPath) {
        timestampFile = fopen(msiRecordConfig.timestampPath, "w");
        if (timestampFile == NULL) {
            print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Failed to open timestamp file: %s\n", msiRecordConfig.timestampPath);
            free(msiRecordConfigPath);
            goto EXIT;
        }
    }

    /***********************************************************/
    /**                   Initialize DMA                      **/
    /***********************************************************/
    ptDmaHandle  = init_dma();
    ptDma1dDesc  = create_dma_1d_descriptor();
    if (!ptDmaHandle || !ptDma1dDesc)
        goto EXIT;


    /***********************************************************/
    /**              Initialize Double Buffer                 **/
    /***********************************************************/
    memset(ubufArray, 0, sizeof(ubufArray));
    receivedArray     = ubufArray;
    writingArray      = ubufArray + MAX_ARRAY_SIZE;
    receivedUsedSize  = 0;
    writingUsedSize   = 0;
    frameCount        = 0;
    totalDataSize     = 0;
    frameTimeStart    = 0;
    bInWritingStage   = 0;


    /***********************************************************/
    /**              Initialize SRB / SCM Reader             **/
    /***********************************************************/
    if (msiRecordConfig.receiveVideo) {
        if (useScm)
            videoScmHandle = init_scm_reader(msiRecordConfig.videoPath, msiRecordConfig.videoCmdFifo);
        else
            videoSrbHandle = init_srb_reader(msiRecordConfig.videoPath, msiRecordConfig.videoCmdFifo);
        if (!videoSrbHandle && !videoScmHandle) {
            print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Failed to init video reader. Exiting.\n");
            goto EXIT;
        }
    }

    if (msiRecordConfig.receiveAudio) {
        if (useScm)
            audioScmHandle = init_scm_reader(msiRecordConfig.audioPath, msiRecordConfig.audioCmdFifo);
        else
            audioSrbHandle = init_srb_reader(msiRecordConfig.audioPath, msiRecordConfig.audioCmdFifo);
        if (!audioSrbHandle && !audioScmHandle) {
            print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Failed to init audio reader. Exiting.\n");
            goto EXIT;
        }
    }


    /***********************************************************/
    /**                   Start Threads                       **/
    /***********************************************************/
    if (msiRecordConfig.enableCyclicStorage) {
        pthread_create(&checkerThread, NULL, msi_record_checker_thread_method, NULL);
        pthread_setname_np(checkerThread, "msi_rec_checker");
    }

    pthread_create(&writerThread, NULL, msi_record_writer_thread_method, NULL);
    pthread_setname_np(writerThread, "msi_record_writer");

    if (msiRecordConfig.receiveVideo) {
        pthread_create(&videoThread, NULL, msi_record_video_receiver, NULL);
        pthread_setname_np(videoThread, "msi_rec_video");
    }

    if (msiRecordConfig.receiveAudio) {
        pthread_create(&audioThread, NULL, msi_record_audio_receiver, NULL);
        pthread_setname_np(audioThread, "msi_rec_audio");
    }

    pthread_create(&msiSocketThread, NULL, msi_record_socket_thread_method, NULL);
    pthread_setname_np(msiSocketThread, "msi_rec_socket");


    /***********************************************************/
    /**                   Join Threads                        **/
    /***********************************************************/
    // JOIN:
    if (msiRecordConfig.enableCyclicStorage) pthread_join(checkerThread, NULL);
    pthread_join(writerThread, NULL);
    if (msiRecordConfig.receiveVideo) pthread_join(videoThread, NULL);
    if (msiRecordConfig.receiveAudio) pthread_join(audioThread, NULL);
    pthread_join(controllerThread, NULL);
    pthread_join(msiSocketThread, NULL);


    /***********************************************************/
    /**                        EXIT                           **/
    /***********************************************************/
    EXIT:
    if (videoSrbHandle) { release_srb_reader(videoSrbHandle); videoSrbHandle = NULL; }
    if (audioSrbHandle) { release_srb_reader(audioSrbHandle); audioSrbHandle = NULL; }
    if (videoScmHandle) { release_scm_reader(videoScmHandle); videoScmHandle = NULL; }
    if (audioScmHandle) { release_scm_reader(audioScmHandle); audioScmHandle = NULL; }
    if (videoConfData)  { free(videoConfData);  videoConfData = NULL; }
    if (audioConfData)  { free(audioConfData);  audioConfData = NULL; }

    /** 釋放 Memory Pool **/
    for (int i = 0; i < MEM_CHUNK_ARRAY_SIZE; ++i) {
        if (memChunksArray[i]) {
            MemBroker_FreeMemory(memChunksArray[i]);
            memChunksArray[i] = NULL;
        }
    }
    for (int i = 0; i < curMemFreeChunkUsedSize; ++i) {
        if (memFreeChunksArray[i]) {
            MemBroker_FreeMemory(memFreeChunksArray[i]);
            memFreeChunksArray[i] = NULL;
        }
    }

    /** 釋放 DMA **/
    if (ptDma1dDesc) { destroy_dma_descriptor(ptDma1dDesc);  ptDma1dDesc   = NULL; }
    if (ptDmaHandle) { release_dma(ptDmaHandle);  ptDmaHandle = NULL; }

    /** 關閉 Timestamp 檔案 **/
    if (timestampFile) { fclose(timestampFile); timestampFile = NULL; }

    free(msiRecordConfigPath);
    msiRecordConfigPath = NULL;

    stop_log_cleanup_thread();
    close_logs_file();

    print_msi_logs(LL_INFO, __FILE__, __LINE__, "MSI Record stopped.\n");
    return 0;
}