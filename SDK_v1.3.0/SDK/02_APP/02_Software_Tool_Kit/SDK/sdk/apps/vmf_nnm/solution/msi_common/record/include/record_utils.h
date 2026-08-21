/**
 * @file  record_utils.h
 * @brief 錄影容器工具函式宣告
 *
 * 提供與容器格式（AVI / MP4v1 / MP4v2 / TS）相關的共用操作：
 *   - Codec FourCC → 字串轉換
 *   - 磁碟可用空間檢查
 *   - 錄影檔名路徑產生
 *   - 容器檔案建立 / 關閉
 *
 * 設計原則：
 *   此 header 不依賴任何特定的 config struct，
 *   所有參數皆以 primitive type 傳入，方便移植到其他模組。
 *
 * 容器類型常數（containerType 參數）：
 *   0 = AVI
 *   1 = MP4v1
 *   2 = MP4v2
 *   3 = TS（MPEG-2 Transport Stream）
 */

#ifndef MSI_RECORD_RECORD_UTILS_H
#define MSI_RECORD_RECORD_UTILS_H

#include "../../include/srb_reader_utils.h"  /* SRB_DATA_BUF_T */

/* ------------------------------------------------------------------ */
/*  FourCC Definitions                                                  */
/* ------------------------------------------------------------------ */

/**
 * 將 4 個 ASCII 字元組合成一個 32-bit FourCC 整數（little-endian）。
 * 例：MAKEFOURCC('H','2','6','4') → 0x34363248
 */
#ifndef MAKEFOURCC
#define MAKEFOURCC(ch0, ch1, ch2, ch3)              \
    ((unsigned int)(unsigned char)(ch0)         |    \
    ((unsigned int)(unsigned char)(ch1) << 8)   |    \
    ((unsigned int)(unsigned char)(ch2) << 16)  |    \
    ((unsigned int)(unsigned char)(ch3) << 24))
#endif

#define FOURCC_JPEG  (MAKEFOURCC('J', 'P', 'E', 'G'))  /**< Motion JPEG 視訊 */
#define FOURCC_H264  (MAKEFOURCC('H', '2', '6', '4'))  /**< H.264 / AVC 視訊 */
#define FOURCC_H265  (MAKEFOURCC('H', '2', '6', '5'))  /**< H.265 / HEVC 視訊 */
#define FOURCC_G711  (MAKEFOURCC('G', '7', '1', '1'))  /**< G.711 音訊（PCM-law） */
#define FOURCC_G726  (MAKEFOURCC('G', '7', '2', '6'))  /**< G.726 音訊（ADPCM） */
#define FOURCC_GAMR  (MAKEFOURCC('G', 'A', 'M', 'R'))  /**< AMR 音訊 */
#define FOURCC_AAC4  (MAKEFOURCC('A', 'A', 'C', '4'))  /**< AAC 音訊 */


/* ------------------------------------------------------------------ */
/*  Recorder Status Enum                                                */
/* ------------------------------------------------------------------ */

typedef enum {
    MSI_RECORD_STATUS_INITIALIZING             = 0,  // 初始化中
    MSI_RECORD_STATUS_RECORDING                = 1,  // 錄影中
    MSI_RECORD_STATUS_CYCLIC_STORAGE_RECORDING = 2,  // 儲存空間已滿，刪除舊檔並繼續錄影
    MSI_RECORD_STATUS_PAUSING                  = 3,  // 正在執行暫停中
    MSI_RECORD_STATUS_PAUSE                    = 4,  // 暫停
    MSI_RECORD_STATUS_RESUMING                 = 5,  // 正在執行恢復中
    MSI_RECORD_STATUS_SHUTTING_DOWN            = 6,  // 正在結束
    MSI_RECORD_STATUS_SHUTDOWN_FINISH          = 7,  // 已結束（錄影已停止，等待重新啟動）
    MSI_RECORD_STATUS_ERROR                    = 8,  // 發生錯誤
} MSI_RECORD_STATUS_E;


/* ------------------------------------------------------------------ */
/*  Container Type Enum                                                 */
/* ------------------------------------------------------------------ */

/**
 * 錄影容器格式列舉。
 * 傳入 containerType 參數時請使用此列舉值。
 */
typedef enum {
    CONTAINER_TYPE_AVI   = 0,  /**< AVI（Audio Video Interleave） */
    CONTAINER_TYPE_MP4V1 = 1,  /**< MP4 v1（VFR，Variable Frame Rate） */
    CONTAINER_TYPE_MP4V2 = 2,  /**< MP4 v2（CFR，Constant Frame Rate，需帶入 fps/duration） */
    CONTAINER_TYPE_TS    = 3,  /**< MPEG-2 Transport Stream（抗斷電，~5-8% 比 MP4 大） */
} MSI_RECORD_CONTAINER_TYPE_E;


/* ------------------------------------------------------------------ */
/*  錄影檔名格式常數                                                    */
/* ------------------------------------------------------------------ */

/** 錄影檔名前綴，固定為 "Record" */
#define RECORD_FILE_PREFIX  "Record"

/** 時間戳字串緩衝區長度（YYYYMMDDHHMMSS = 14 chars + margin） */
#define RECORD_FILENAME_LEN  256

/** 完整路徑緩衝區長度，傳入 outFilePath / outPath 的陣列至少需此大小 */
#define RECORD_FILEPATH_LEN 1024

/** 將 MB 數值格式化為適當單位：>= 1024 MB 顯示為 GB，否則顯示為 MB。
 *  展開為兩個 printf 引數（value, unit），搭配 "%.1f %s" 格式字串使用。
 *  例：printf("%.1f %s", FMT_SIZE(2048.0)) → "2.0 GB" */
#define FMT_SIZE(mb) (mb) >= 1024.0 ? (mb) / 1024.0 : (mb), (mb) >= 1024.0 ? "GB" : "MB"

/* ------------------------------------------------------------------ */
/*  API                                                                 */
/* ------------------------------------------------------------------ */

/**
 * 將 MSI_RECORD_STATUS_E 轉換為可讀字串。
 *
 * @param status  錄影狀態列舉值
 * @return        對應的狀態字串；未知值回傳 "UNKNOWN"
 */
const char *msi_record_status_to_str(MSI_RECORD_STATUS_E status);

/**
 * 判斷 video frame 是否為 IDR（Instantaneous Decoder Refresh）關鍵幀。
 *
 * 各 codec 偵測方式：
 *   JPEG  : 每幀皆為完整畫面，永遠回傳 1
 *   H.264 : NAL type 5（IDR slice）或 7（SPS，通常與 IDR 一起出現）
 *   H.265 : NAL type 0x2a（IDR_W_RADL）或 0x40（IDR_N_LP）
 *   其他  : 回傳 0
 *
 * @param bufInfo  SRB buffer（pbyHdr 前 4 bytes 為 FourCC；pbyPayload[4] 為 NAL header byte，至少 5 bytes）
 * @return 1 = IDR，0 = 非 IDR
 */
int msi_record_is_idr(const SRB_DATA_BUF_T *bufInfo);

/**
 * 將視訊 / 音訊的 FourCC 數值轉成人可讀字串，供產生錄影檔名使用。
 *
 * @param fourcc  FourCC 數值（例如 FOURCC_H264）
 * @param szOut   輸出字串緩衝區
 * @param len     緩衝區長度（含 '\0'）
 */
void msi_record_get_codec_str(unsigned int fourcc, char *szOut, int len);

/**
 * 透過 statfs() 檢查指定路徑所在分區的可用空間。
 * 若可用空間 <= reservedMb，視為「已滿」。
 *
 * @param path        要檢查的目錄路徑
 * @param reservedMb  最小保留空間（MB）
 * @param verbose     1 = 已滿時印出 WARNING log；0 = 靜默
 * @return 1 = 已滿，0 = 空間足夠，-1 = statfs 失敗
 */
int msi_record_storage_is_full(const char *path, unsigned int reservedMb, int verbose);

/**
 * 透過 statfs() 檢查指定路徑所在分區的使用率。
 * 若使用率 >= thresholdPercent，視為「已滿」。
 *
 * 例如 thresholdPercent=90 表示使用超過 90% 即視為滿。
 *
 * @param path              要檢查的目錄路徑
 * @param thresholdPercent  使用率上限（1–100）
 * @param verbose           1 = 已滿時印出 WARNING log；0 = 靜默
 * @return 1 = 已滿，0 = 空間足夠，-1 = statfs 失敗
 */
int msi_record_storage_is_full_by_percent(const char *path, unsigned int thresholdPercent, int verbose);

/**
 * 掃描錄影目錄，依照檔名（時間戳）從舊到新排序，
 * 逐一刪除最舊的錄影檔，直到儲存空間充足為止。
 *
 * @param recordPath  錄影目錄路徑
 * @param reservedMb  最小保留空間（MB）
 */
void msi_record_delete_oldest_files(const char *recordPath, unsigned int reservedMb);

/**
 * 掃描錄影目錄，依照檔名（時間戳）從舊到新排序，
 * 逐一刪除最舊的錄影檔，直到儲存使用率低於門檻值為止。
 *
 * @param recordPath        錄影目錄路徑
 * @param thresholdPercent  使用率上限（1–100），超過此值視為已滿
 */
void msi_record_delete_oldest_files_by_percent(const char *recordPath, unsigned int thresholdPercent);

/**
 * 清理 persistence 目錄中超過 persistenceReserveDays 天的舊檔。
 *
 * @param persistencePath        persistence 目錄路徑
 * @param persistenceReserveDays 保留天數；<= 0 則不清理
 */
void msi_record_clean_persistence(const char *persistencePath, int persistenceReserveDays);

/**
 * 依目前系統時間與 Codec 資訊產生完整的錄影檔路徑。
 *
 * 輸出格式：
 *   有 uid：{recordPath}/Record_{YYYYMMDDHHMMSS}_{uid}_{AudioCodec}_{VideoCodec}.{ext}
 *   無 uid：{recordPath}/Record_{YYYYMMDDHHMMSS}_{AudioCodec}_{VideoCodec}.{ext}
 *
 * @param recordPath  錄影目錄（不含結尾 '/'）
 * @param uid         附加於檔名的識別字串；NULL 或空字串則省略此欄位
 * @param audioCc     音訊 FourCC
 * @param videoCc     視訊 FourCC
 * @param ext         副檔名（不含 '.'），例如 "avi" / "mp4" / "ts"
 * @param outPath     [out] 輸出路徑緩衝區，大小至少 RECORD_FILEPATH_LEN
 * @return 0 成功，-1 失敗（outPath 為 NULL）
 */
int msi_record_gen_filepath(const char *recordPath, const char *uid,
                             unsigned int audioCc, unsigned int videoCc,
                             const char *ext, char *outPath);

/**
 * 依 containerType 建立對應格式的錄影容器檔案。
 *
 * 內部流程：
 *   1. 依 containerType 決定副檔名 → 呼叫 msi_record_gen_filepath()
 *   2. 呼叫對應容器 API 建立檔案：
 *      - AVI   → AVIC_CreateFile()
 *      - MP4v1 → MP4C_CreateFile()（不帶 fps/duration）
 *      - MP4v2 → MP4C_CreateFile()（帶入 fps/duration）
 *      - TS    → TSC_CreateFile()
 *
 * @param hContainer    由 AVIC_Init / MP4C_Init / TSC_Init 取得的容器 handle
 * @param containerType 容器類型（0=AVI, 1=MP4v1, 2=MP4v2, 3=TS）
 * @param recordPath    錄影目錄路徑
 * @param uid           附加於檔名的 UID；NULL 或空字串則省略
 * @param fps           視訊 FPS（僅 MP4v2 使用）
 * @param durationSec   片段長度秒數（僅 MP4v2 使用）
 * @param frameRateMode MP4 幀率模式（0=VFR, 1=CFR）
 * @param aviWithHeader AVI 是否在建檔時立刻寫入 RIFF header（0=否, 1=是）
 * @param outFilePath   [out] 產生的完整檔案路徑，大小至少 RECORD_FILEPATH_LEN
 * @param videoConfData 視訊 codec config data（H264 SPS/PPS 等）；無視訊則傳 NULL
 * @param audioConfData 音訊 codec config data；無音訊則傳 NULL
 * @return 0 成功，-1 失敗
 */
int msi_record_create_file(void          *hContainer,
                            int            containerType,
                            const char    *recordPath,
                            const char    *uid,
                            int            fps,
                            int            durationSec,
                            int            frameRateMode,
                            int            aviWithHeader,
                            char          *outFilePath,
                            unsigned char *videoConfData,
                            unsigned char *audioConfData);

/**
 * 關閉並完成當前錄影容器檔案。
 *
 * 各容器關閉行為：
 *   - AVI   → 寫入 AVI header 中的播放時長（需要 duration_ms）
 *   - MP4   → 寫入 moov box
 *   - TS    → flush 剩餘 TS packet
 *
 * @param hContainer    容器 handle
 * @param containerType 容器類型（0=AVI, 1=MP4v1, 2=MP4v2, 3=TS）
 * @param frameRateMode MP4 幀率模式（0=VFR, 1=CFR）；AVI / TS 傳 0 即可
 * @param duration_ms   影片時間長度（毫秒）；AVI 需要，MP4 / TS 傳 0 即可
 * @return 0 成功，-1 失敗
 */
int msi_record_close_file(void *hContainer,
                           int   containerType,
                           int   frameRateMode,
                           int   duration_ms);

/**
 * Launch a msi_record instance by executing its start script in the background.
 *
 * Script path: {scriptDir}/start_msi_record_{uid}.sh
 *
 * @param uid        Instance UID (e.g. "cam1"); must be non-empty.
 * @param scriptDir  Directory containing the start script; pass NULL to use ".".
 * @return 0 on success, -1 on failure.
 */
int msi_record_launch_by_script(const char *uid, const char *scriptDir);

/**
 * Launch a msi_record instance directly by executing the binary via fork/exec.
 * The child process runs in the background; this function returns immediately.
 *
 * @param binaryPath    Full path to the msi_record binary.
 * @param configPath    Path to msi_record_config.ini (-c); required.
 * @param logConfigPath Path to msi_log_config.ini (-l); required.
 * @param uid           Instance UID (-u); pass NULL or "" to omit.
 * @param useScm        1 = use SCM bitstream backend (-t 1); 0 = default SRB.
 * @param asanBaseDir   Base directory for ASan logs; uid is appended as a subdirectory
 *                      when uid is non-empty.  Pass NULL to keep the parent's ASAN_OPTIONS.
 * @return 0 on success, -1 on failure.
 */
int msi_record_launch(const char *binaryPath, const char *configPath, const char *logConfigPath,
                      const char *uid, int useScm,
                      const char *asanBaseDir);

#endif /* MSI_RECORD_RECORD_UTILS_H */