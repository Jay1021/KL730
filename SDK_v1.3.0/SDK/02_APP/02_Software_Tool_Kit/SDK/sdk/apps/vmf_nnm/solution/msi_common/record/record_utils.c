/**
 * @file  record_utils.c
 * @brief 錄影容器工具函式
 *
 * 提供與具體容器格式（AVI / MP4v1 / MP4v2 / TS）相關的共用操作：
 *   - Codec FourCC → 字串轉換
 *   - 磁碟可用空間檢查
 *   - 錄影檔名路徑產生
 *   - 容器檔案建立 / 關閉
 *
 * 設計原則：此檔案不依賴任何特定 config struct，
 * 所有需要的參數皆以 primitive type 傳入，方便移植到其他模組。
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <errno.h>
#include <sys/vfs.h>
#include <dirent.h>
#include <unistd.h>

#include "include/record_utils.h"
#include "../include/directory_utils.h"             /* CONTAINER_TYPE_*, MAKEFOURCC, FOURCC_* (defined here) */
#include "../include/srb_reader_utils.h"      /* SRB_DATA_BUF_T */
#include "include/ts_muxer.h"
#include "../../../../../vtcs_root_leipzig/include/mp4/mp4container.h"
#include "../../../../../vtcs_root_leipzig/include/avi/avicontainer.h"
#include "../log/include/log.h"


/* ======================================================================
 *  msi_record_status_to_str
 * ====================================================================== */

const char *msi_record_status_to_str(MSI_RECORD_STATUS_E status) {
    switch (status) {
        case MSI_RECORD_STATUS_INITIALIZING:                return "INITIALIZING";
        case MSI_RECORD_STATUS_RECORDING:                   return "RECORDING";
        case MSI_RECORD_STATUS_CYCLIC_STORAGE_RECORDING:    return "CYCLIC_STORAGE_RECORDING";
        case MSI_RECORD_STATUS_PAUSING:                     return "PAUSING";
        case MSI_RECORD_STATUS_PAUSE:                       return "PAUSE";
        case MSI_RECORD_STATUS_RESUMING:                    return "RESUMING";
        case MSI_RECORD_STATUS_SHUTTING_DOWN:               return "SHUTTING_DOWN";
        case MSI_RECORD_STATUS_SHUTDOWN_FINISH:             return "SHUTDOWN_FINISH";
        case MSI_RECORD_STATUS_ERROR:                       return "ERROR";
        default:                                            return "UNKNOWN";
    }
}


/* ======================================================================
 *  msi_record_is_idr
 * ====================================================================== */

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
int msi_record_is_idr(const SRB_DATA_BUF_T *bufInfo) {
    unsigned int        fourcc  = *((unsigned int *) bufInfo->pbyHdr);
    const unsigned char *payload = bufInfo->pbyPayload;
    if (fourcc == FOURCC_JPEG)
        return 1;
    if (fourcc == FOURCC_H264)
        return ((payload[4] & 0x1f) == 7 || (payload[4] & 0x1f) == 0x0a);
    if (fourcc == FOURCC_H265)
        return (payload[4] == 0x2a || payload[4] == 0x40);
    return 0;
}


/* ======================================================================
 *  msi_record_get_codec_str
 * ====================================================================== */

/**
 * 將視訊 / 音訊的 FourCC 數值轉成人可讀的字串，供產生錄影檔名使用。
 *
 * 對應關係：
 *   FOURCC_JPEG → "MJPEG"
 *   FOURCC_H264 → "H264"
 *   FOURCC_H265 → "H265"
 *   FOURCC_G711 → "G711"
 *   FOURCC_G726 → "G726"
 *   FOURCC_AAC4 → "AAC4"
 *   FOURCC_GAMR → "GAMR"
 *   其他        → "NONE"
 *
 * @param fourcc  FourCC 數值
 * @param szOut   輸出字串緩衝區
 * @param len     緩衝區長度（含 '\0'）
 */
void msi_record_get_codec_str(unsigned int fourcc, char *szOut, int len) {
    memset(szOut, 0, len);
    switch (fourcc) {
        case FOURCC_JPEG: strncpy(szOut, "MJPEG", len - 1); break;
        case FOURCC_H264: strncpy(szOut, "H264",  len - 1); break;
        case FOURCC_H265: strncpy(szOut, "H265",  len - 1); break;
        case FOURCC_G711: strncpy(szOut, "G711",  len - 1); break;
        case FOURCC_G726: strncpy(szOut, "G726",  len - 1); break;
        case FOURCC_AAC4: strncpy(szOut, "AAC4",  len - 1); break;
        case FOURCC_GAMR: strncpy(szOut, "GAMR",  len - 1); break;
        default:          strncpy(szOut, "NONE",  len - 1); break;
    }
}


/* ======================================================================
 *  msi_record_storage_is_full
 * ====================================================================== */

/**
 * 透過 statfs() 檢查指定路徑所在分區的可用空間。
 * 若可用空間 <= reservedMb，視為「已滿」。
 *
 * statfs 注意事項：
 *   f_bavail = 非超級使用者可用 block 數
 *   f_bsize  = block 大小（bytes）
 *   avail(MB) = (f_bavail >> 10) * (f_bsize >> 10)
 *             = f_bavail * f_bsize / (1024 * 1024)
 *
 * @param path        要檢查的目錄路徑
 * @param reservedMb  最小保留空間（MB）
 * @return 0 = 空間足夠， -1 = 空間不足（已滿）
 */
int msi_record_storage_is_full(const char *path, unsigned int reservedMb, int verbose) {
    struct statfs s;
    if (statfs(path, &s) != 0) {
        /* statfs 失敗時保守地視為已滿，避免繼續寫入造成系統錯誤 */
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "statfs(%s) failed, errno=%d. Assume full.\n", path, errno);
        return -1;
    }

    if (s.f_blocks == 0) return -1;

    /* 計算可用空間（MB），避免直接相乘造成 overflow */
    unsigned long avail = (s.f_bavail >> 10) * (s.f_bsize >> 10);
    if (avail <= reservedMb) {
        if (verbose)
            print_msi_logs(LL_WARNING, __FILE__, __LINE__, "Storage full: avail=%luMB < reserved=%uMB\n", avail, reservedMb);
        return 1;
    }
    return 0;
}


/* ======================================================================
 *  msi_record_storage_is_full_by_percent
 * ====================================================================== */

/**
 * 透過 statfs() 檢查指定路徑所在分區的使用率。
 * 若使用率 >= thresholdPercent，視為「已滿」。
 *
 * 例如 thresholdPercent=90 表示使用超過 90% 即視為滿。
 *
 * @param path              要檢查的目錄路徑
 * @param thresholdPercent  使用率上限（1–100）
 * @param verbose           1 = 已滿時印出 WARNING log；0 = 靜默
 * @return 0 = 空間足夠， -1 = 空間不足（已滿）
 */
int msi_record_storage_is_full_by_percent(const char *path, unsigned int thresholdPercent, int verbose) {
    struct statfs s;
    if (statfs(path, &s) != 0) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "statfs(%s) failed, errno=%d. Assume full.\n", path, errno);
        return -1;
    }

    if (s.f_blocks == 0) return -1;

    /* 已使用 block 數 = 總量 - 非超級使用者可用量 */
    unsigned long used    = (unsigned long)(s.f_blocks - s.f_bavail);
    unsigned long percent = used * 100 / (unsigned long)s.f_blocks;

    unsigned long blockSize = (unsigned long)s.f_bsize;
    double totalMb     = (double)(s.f_blocks * blockSize) / 1024.0 / 1024.0;
    double usedMb      = (double)(used       * blockSize) / 1024.0 / 1024.0;
    double thresholdMb = totalMb * thresholdPercent / 100.0;
    double availMb     = thresholdMb - usedMb;   /* threshold 以內還可用的空間 */
    long   availPercent = (long)thresholdPercent - (long)percent;  /* threshold 以內還剩幾 % */

    if (verbose)
        print_msi_logs(percent >= thresholdPercent ? LL_WARNING : LL_INFO, __FILE__, __LINE__,
                       "Storage: total=%.1f %s, threshold=%u%% (%.1f %s), used=%lu%% (%.1f %s), avail=%ld%% (%.1f %s)\n",
                       FMT_SIZE(totalMb), thresholdPercent, FMT_SIZE(thresholdMb), percent, FMT_SIZE(usedMb), availPercent, FMT_SIZE(availMb));
        // print_msi_logs(percent >= thresholdPercent ? LL_WARNING : LL_INFO, __FILE__, __LINE__,
        //                "Storage: used=%lu%% (%.1f %s) / avail=%ld%% (%.1f %s) / total=%.1f %s / threshold=%u%% (%.1f %s)\n",
        //                percent, FMT_SIZE(usedMb), availPercent, FMT_SIZE(availMb), FMT_SIZE(totalMb), thresholdPercent, FMT_SIZE(thresholdMb));

    if (percent >= thresholdPercent) return 1;
    return 0;
}


/* ======================================================================
 *  is_valid_record_filename  (internal)
 * ====================================================================== */

/**
 * 驗證檔名是否為合法的錄影檔（防止誤刪其他檔案）。
 * 格式：Record_YYYYMMDDHHMMSS[_UID]_AudioCodec_VideoCodec.(mp4)
 *
 * @return 1 = 合法錄影檔，0 = 不合法
 */
int is_valid_record_filename(const char *name) {
    if (!name) return 0;

    if (strncmp(name, RECORD_FILE_PREFIX "_", strlen(RECORD_FILE_PREFIX) + 1) != 0)
        return 0;

    const char *ts = name + strlen(RECORD_FILE_PREFIX) + 1;
    for (int i = 0; i < 14; i++) {
        if (ts[i] < '0' || ts[i] > '9') return 0;
    }

    if (ts[14] != '_') return 0;

    const char *dot = strrchr(name, '.');
    if (!dot) return 0;
    if (strcmp(dot, ".mp4") != 0 &&
        strcmp(dot, ".avi") != 0 &&
        strcmp(dot, ".ts")  != 0) return 0;

    return 1;
}


/* ======================================================================
 *  msi_record_delete_oldest_files
 * ====================================================================== */

/**
 * 掃描錄影目錄，依照檔名（時間戳）從舊到新排序，
 * 逐一刪除最舊的錄影檔，直到儲存空間充足為止。
 *
 * @param recordPath  錄影目錄路徑
 * @param reservedMb  最小保留空間（MB）
 */
void msi_record_delete_oldest_files(const char *recordPath, unsigned int reservedMb) {
    struct dirent **namelist = NULL;                                          /* 存放 scandir 回傳的目錄條目陣列 */
    int n = scandir(recordPath, &namelist, NULL, alphasort);                  /* 讀取目錄，依檔名字母順序排序（舊檔時間戳較小，排在前面） */
    if (n < 0) {                                                              /* scandir 失敗（路徑不存在或權限不足） */
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "scandir(%s) failed, errno=%d\n", recordPath, errno);
        return;
    }

    print_msi_logs(LL_DEBUG, __FILE__, __LINE__, "scandir found %d entries in %s:\n", n, recordPath);
    for (int i = 0; i < n; i++) {
        print_msi_logs(LL_DEBUG, __FILE__, __LINE__, "  [%d] %s > %d\n", i, namelist[i]->d_name, is_valid_record_filename(namelist[i]->d_name));
    }

    for (int i = 0; i < n; i++) {                                            /* 從最舊的檔案開始逐一檢查 */
        if (!msi_record_storage_is_full(recordPath, reservedMb, 0)) break;    /* 空間已足夠，停止刪除 */

        const char *fname = namelist[i]->d_name;                             /* 取得當前條目的檔名 */
        if (!is_valid_record_filename(fname)) continue;                       /* 非錄影檔（如 . / .. 或其他檔案），跳過 */

        char fullpath[RECORD_FILEPATH_LEN];
        snprintf(fullpath, sizeof(fullpath), "%s/%s", recordPath, fname);    /* 組合完整路徑 */

        if (unlink(fullpath) == 0)                                           /* 刪除檔案成功 */
            print_msi_logs(LL_INFO, __FILE__, __LINE__, "deleted oldest file: %s\n", fullpath);
        else                                                                  /* 刪除失敗（權限不足或檔案已不存在） */
            print_msi_logs(LL_WARNING, __FILE__, __LINE__, "failed to delete %s, errno=%d\n", fullpath, errno);
    }

    if (msi_record_storage_is_full(recordPath, reservedMb, 0) == 1)
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Storage is still full after deleting all valid record files in %s!\n", recordPath);

    for (int i = 0; i < n; i++) free(namelist[i]);                           /* 釋放每個目錄條目 */
    free(namelist);                                                           /* 釋放條目指標陣列本身 */
}


/* ======================================================================
 *  msi_record_delete_oldest_files_by_percent
 * ====================================================================== */

/**
 * 掃描錄影目錄，依照檔名（時間戳）從舊到新排序，
 * 逐一刪除最舊的錄影檔，直到儲存使用率低於門檻值為止。
 *
 * @param recordPath        錄影目錄路徑
 * @param thresholdPercent  使用率上限（1–100），超過此值視為已滿
 */
void msi_record_delete_oldest_files_by_percent(const char *recordPath, unsigned int thresholdPercent) {
    struct dirent **namelist = NULL;
    int n = scandir(recordPath, &namelist, NULL, alphasort);
    if (n < 0) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "scandir(%s) failed, errno=%d\n", recordPath, errno);
        return;
    }

    // print_msi_logs(LL_DEBUG, __FILE__, __LINE__, "scandir found %d entries in %s:\n", n, recordPath);
    // for (int i = 0; i < n; i++) {
    //     if (is_valid_record_filename(namelist[i]->d_name))
    //         print_msi_logs(LL_DEBUG, __FILE__, __LINE__, "  [%d] %s\n", i, namelist[i]->d_name);
    // }

    for (int i = 0; i < n; i++) {
        if (!msi_record_storage_is_full_by_percent(recordPath, thresholdPercent, 0)) break; /* 使用率已低於門檻，停止刪除 */

        const char *fname = namelist[i]->d_name;
        if (!is_valid_record_filename(fname)) continue;

        char fullpath[RECORD_FILEPATH_LEN];
        snprintf(fullpath, sizeof(fullpath), "%s/%s", recordPath, fname);

        if (unlink(fullpath) == 0)
            print_msi_logs(LL_INFO, __FILE__, __LINE__, "deleted oldest file %s succeeded\n", fullpath);
        else
            print_msi_logs(LL_ERROR, __FILE__, __LINE__, "deleted oldest file %s failed, error code: %d\n", fullpath, errno);
    }

    if (msi_record_storage_is_full_by_percent(recordPath, thresholdPercent, 0) == 1)
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Storage is still full after deleting all valid record files in %s!\n", recordPath);

    for (int i = 0; i < n; i++) free(namelist[i]);
    free(namelist);
}


/* ======================================================================
 *  msi_record_clean_persistence
 * ====================================================================== */

/**
 * 清理 persistence 目錄中超過 persistenceReserveDays 天的舊檔。
 *
 * @param persistencePath        persistence 目錄路徑
 * @param persistenceReserveDays 保留天數；<= 0 則不清理
 */
void msi_record_clean_persistence(const char *persistencePath, int persistenceReserveDays)
{
    if (!persistencePath || persistenceReserveDays <= 0) return;

    char cmd[512];
    snprintf(cmd, sizeof(cmd),
             "find %.200s -maxdepth 1 -type f -mtime +%d -exec rm -f {} \\;",
             persistencePath, persistenceReserveDays);
    system(cmd);
}


/* ======================================================================
 *  msi_record_gen_filepath
 * ====================================================================== */

/**
 * 依目前系統時間與 Codec 資訊產生完整的錄影檔路徑。
 *
 * 輸出格式：
 *   有 uid：  {recordPath}/Record_{YYYYMMDDHHMMSS}_{uid}_{AudioCodec}_{VideoCodec}.{ext}
 *   無 uid：  {recordPath}/Record_{YYYYMMDDHHMMSS}_{AudioCodec}_{VideoCodec}.{ext}
 *
 * 範例：
 *   /mnt/sd/Record_20260414123000_G711_H264.avi
 *   /mnt/sd/Record_20260414123000_cam1_G711_H265.mp4
 *
 * @param recordPath  錄影儲存目錄（不含結尾 '/'）
 * @param uid         附加於檔名的識別字串，NULL 或空字串則省略
 * @param audioCc     音訊 FourCC（用於產生 AudioCodec 字串）
 * @param videoCc     視訊 FourCC（用於產生 VideoCodec 字串）
 * @param ext         副檔名字串（不含 '.'），例如 "avi" / "mp4" / "ts"
 * @param outPath     [out] 輸出路徑緩衝區，大小至少 RECORD_FILEPATH_LEN
 * @return 0 成功，-1 失敗（outPath 為 NULL）
 */
int msi_record_gen_filepath(const char *recordPath, const char *uid,
                            unsigned int audioCc, unsigned int videoCc,
                            const char *ext, char *outPath) {
    char   szTimestamp[RECORD_FILENAME_LEN];
    char   szAudio[16], szVideo[16];
    time_t now;

    if (outPath == NULL) return -1;

    memset(outPath,      0, RECORD_FILEPATH_LEN);
    memset(szTimestamp,  0, sizeof(szTimestamp));
    memset(szAudio,      0, sizeof(szAudio));
    memset(szVideo,      0, sizeof(szVideo));

    /* 取得本地時間並格式化為 YYYYMMDDHHMMSS */
    time(&now);
    strftime(szTimestamp, RECORD_FILENAME_LEN, "%Y%m%d%H%M%S", localtime(&now));

    /* FourCC → 可讀字串 */
    msi_record_get_codec_str(audioCc, szAudio, 16);
    msi_record_get_codec_str(videoCc, szVideo, 16);

    if (uid && uid[0]) {
        /* 有 UID：加入 uid 欄位 */
        snprintf(outPath, RECORD_FILEPATH_LEN,
                 "%s/%s_%s_%s_%s_%s.%s",
                 recordPath, RECORD_FILE_PREFIX, szTimestamp, uid, szAudio, szVideo, ext);
    } else {
        /* 無 UID：省略 uid 欄位 */
        snprintf(outPath, RECORD_FILEPATH_LEN,
                 "%s/%s_%s_%s_%s.%s",
                 recordPath, RECORD_FILE_PREFIX, szTimestamp, szAudio, szVideo, ext);
    }

    return 0;
}


/* ======================================================================
 *  msi_record_create_file
 * ====================================================================== */

/**
 * 依 containerType 建立對應格式的錄影容器檔案。
 *
 * 流程：
 *   1. 根據 containerType 決定副檔名（avi / mp4 / ts）
 *   2. 呼叫 msi_record_gen_filepath() 產生完整路徑 → outFilePath
 *   3. 呼叫對應容器 API 建立檔案：
 *      - AVI   → AVIC_CreateFile()
 *      - MP4v1 → MP4C_CreateFile()（VFR 模式，不設定 fps/duration）
 *      - MP4v2 → MP4C_CreateFile()（CFR 模式，帶入 fps/duration）
 *      - TS    → TSC_CreateFile()
 *
 * @param hContainer    由 AVIC_Init / MP4C_Init / TSC_Init 取得的容器 handle
 * @param containerType 容器類型（0=AVI, 1=MP4v1, 2=MP4v2, 3=TS）
 * @param recordPath    錄影目錄路徑
 * @param uid           附加於檔名的 UID，NULL 或空字串則省略
 * @param fps           視訊 FPS（僅 MP4v2 使用）
 * @param durationSec   片段長度秒數（僅 MP4v2 使用）
 * @param frameRateMode MP4 幀率模式（0=VFR, 1=CFR）
 * @param aviWithHeader AVI 是否在建檔時寫入 RIFF header（0=否, 1=是）
 * @param outFilePath   [out] 產生的完整檔案路徑，大小至少 RECORD_FILEPATH_LEN
 * @param videoConfData 視訊 codec config data（H264 SPS/PPS 等），無視訊則傳 NULL
 * @param audioConfData 音訊 codec config data，無音訊則傳 NULL
 * @return 0 成功，-1 失敗
 */
int msi_record_create_file(void             *hContainer,
                            int             containerType,
                            const char      *recordPath,
                            const char      *uid,
                            int             fps,
                            int             durationSec,
                            int             frameRateMode,
                            int             aviWithHeader,
                            char            *outFilePath,
                            unsigned char   *videoConfData,
                            unsigned char   *audioConfData) {
    /* 從 codec config 的前 4 bytes 取得 FourCC */
    unsigned int videoCc = videoConfData ? *((unsigned int *) videoConfData) : 0;
    unsigned int audioCc = audioConfData ? *((unsigned int *) audioConfData) : 0;
    const char  *ext;

    /* Step 1: 依容器類型決定副檔名 */
    if (containerType == CONTAINER_TYPE_AVI)
        ext = "avi";
    else if (containerType == CONTAINER_TYPE_MP4V1 || containerType == CONTAINER_TYPE_MP4V2)
        ext = "mp4";
    else if (containerType == CONTAINER_TYPE_TS)
        ext = "ts";
    else {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Unknown containerType=%d, abort.\n", containerType);
        return -1;
    }

    /* Step 2: 產生完整檔案路徑 */
    if (msi_record_gen_filepath(recordPath, uid, audioCc, videoCc, ext, outFilePath) != 0) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "msi_record_gen_filepath() failed.\n");
        return -1;
    }
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "Creating file: %s\n", outFilePath);

    /* Step 3: 建立容器檔案 */

    /* AVI container */
    if (containerType == CONTAINER_TYPE_AVI) {
        AVICCreateOptions opt;
        memset(&opt, 0, sizeof(AVICCreateOptions));
        opt.szAVIFile              = outFilePath;
        opt.dwVideoTrackNum        = videoConfData ? 1 : 0;
        opt.dwAudioTrackNum        = audioConfData ? 1 : 0;
        opt.ptVideoTrackBufInfo[0] = videoConfData;
        opt.ptAudioTrackBufInfo[0] = audioConfData;
        /* aviWithHeader=1 時，建檔時立刻寫入 RIFF header（斷電後仍可播放） */
        opt.dwAviCreateHeader      = (unsigned int) aviWithHeader;

        /* AVIC_CreateFile 回傳非 0 表示失敗 */
        if (AVIC_CreateFile((AVICHandle *) hContainer, &opt) != 0)
            return -1;

    /* MP4 container (v1 / v2) */
    } else if (containerType == CONTAINER_TYPE_MP4V1 || containerType == CONTAINER_TYPE_MP4V2) {
        MP4CreateOptions opt;
        memset(&opt, 0, sizeof(MP4CreateOptions));
        opt.szMP4File              = outFilePath;
        opt.dwVideoTrackNum        = videoConfData ? 1 : 0;
        opt.dwAudioTrackNum        = audioConfData ? 1 : 0;
        opt.ptVideoTrackBufInfo[0] = videoConfData;
        opt.ptAudioTrackBufInfo[0] = audioConfData;

        /* MP4v2 需要額外提供 FPS 與片段長度，供 container 預先配置空間 */
        if (containerType == CONTAINER_TYPE_MP4V2) {
            opt.dwFPS         = (unsigned int) fps;
            opt.dwDurationSec = (unsigned int) durationSec;
        }

        if (MP4C_CreateFile((MP4CHandle *) hContainer, &opt, (unsigned int) containerType, (unsigned int) frameRateMode) != 0) {
            return -1;  /* MP4C_CreateFile 回傳非 0（= -1）表示失敗；0 = 成功 */
        }

    /* MPEG-2 Transport Stream (TS) container */
    } else if (containerType == CONTAINER_TYPE_TS) {
        /* TSC_CreateFile 回傳非 0 表示失敗 */
        if (TSC_CreateFile((TSCHandle) hContainer, outFilePath, videoCc, audioCc) != 0)
            return -1;
    }

    return 0;
}


/* ======================================================================
 *  msi_record_close_file
 * ====================================================================== */

/**
 * 關閉並完成當前錄影容器檔案。
 *
 * 各容器關閉行為：
 *   - AVI   → AVIC_CloseFile(duration_ms)：寫入 AVI header 中的播放時長
 *   - MP4v1 → MP4C_CloseFile()：寫入 moov box（VFR 模式）
 *   - MP4v2 → MP4C_CloseFile()：寫入 moov box（CFR 模式）
 *   - TS    → TSC_CloseFile()：flush 剩餘 TS packet
 *
 * @param hContainer    容器 handle
 * @param containerType 容器類型（0=AVI, 1=MP4v1, 2=MP4v2, 3=TS）
 * @param frameRateMode MP4 幀率模式（0=VFR, 1=CFR）
 * @param duration_ms   影片時間長度（毫秒）；AVI 需要，MP4/TS 傳 0 即可
 * @return 0 成功，-1 失敗
 */
/* ======================================================================
 *  msi_record_close_file
 * ====================================================================== */

int msi_record_close_file(void *hContainer,
                           int   containerType,
                           int   frameRateMode,
                           int   duration_ms) {
    int ret = 0;

    /* MP4 container (v1 / v2) */
    if (containerType == CONTAINER_TYPE_MP4V1 || containerType == CONTAINER_TYPE_MP4V2) {
        if (MP4C_CloseFile((MP4CHandle *) hContainer,
                           (unsigned int) containerType,
                           (unsigned int) frameRateMode) != 0) {
            print_msi_logs(LL_ERROR, __FILE__, __LINE__, "MP4C_CloseFile() failed.\n");
            ret = -1;
        }

    /* MPEG-2 Transport Stream (TS) container */
    } else if (containerType == CONTAINER_TYPE_TS) {
        if (TSC_CloseFile((TSCHandle) hContainer) != 0) {
            print_msi_logs(LL_ERROR, __FILE__, __LINE__, "TSC_CloseFile() failed.\n");
            ret = -1;
        }

    /* AVI container */
    } else {
        /* AVI 不允許負值 duration；若傳入 -1（未知）則以 0 替代 */
        if (duration_ms < 0) duration_ms = 0;
        if (AVIC_CloseFile((AVICHandle *) hContainer, (unsigned int) duration_ms) != 0) {
            print_msi_logs(LL_ERROR, __FILE__, __LINE__, "AVIC_CloseFile() failed.\n");
            ret = -1;
        }
    }

    return ret;
}


/* ======================================================================
 *  msi_record_launch_by_script
 * ====================================================================== */

/**
 * Launch a msi_record instance by executing its start script in the background.
 *
 * Script path: {scriptDir}/start_msi_record_{uid}.sh
 * The script is run with `sh <path> &` so this function returns immediately.
 *
 * @param uid        Instance UID (e.g. "cam1"); must be non-empty.
 * @param scriptDir  Directory containing the start script; pass NULL to use ".".
 * @return 0 on success, -1 on failure.
 */
int msi_record_launch_by_script(const char *uid, const char *scriptDir) {
    if (!uid || !uid[0]) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "[msi_record_launch_by_script] uid is required\n");
        return -1;
    }

    const char *dir = (scriptDir && scriptDir[0]) ? scriptDir : ".";

    char scriptPath[512];
    snprintf(scriptPath, sizeof(scriptPath), "%s/start_msi_record_%s.sh", dir, uid);

    if (access(scriptPath, F_OK) != 0) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "[msi_record_launch_by_script] script not found: %s\n", scriptPath);
        return -1;
    }

    char shellCmd[600];
    snprintf(shellCmd, sizeof(shellCmd), "sh %s &", scriptPath);
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[msi_record_launch_by_script] starting msi_record [uid=%s] via: %s\n", uid, scriptPath);

    if (system(shellCmd) != 0) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "[msi_record_launch_by_script] failed to launch script [uid=%s]: %s\n", uid, scriptPath);
        return -1;
    }

    print_msi_logs(LL_SUCCESS, __FILE__, __LINE__, "[msi_record_launch_by_script] msi_record [uid=%s] launched successfully\n", uid);
    return 0;
}


/* ======================================================================
 *  msi_record_launch
 * ====================================================================== */

/**
 * Launch a msi_record instance directly by executing the binary via fork/exec.
 * The child process runs in the background; this function returns immediately.
 *
 * Equivalent command:
 *   <binaryPath> -c <configPath> -l <logConfigPath> [-u <uid>] [-t 1]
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
int msi_record_launch(const char *binaryPath,
                      const char *configPath,
                      const char *logConfigPath,
                      const char *uid,
                      int useScm,
                      const char *asanBaseDir) {
    int ret = -1;

    if (!binaryPath || !binaryPath[0]) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "[msi_record_launch] binaryPath is required\n");
        goto RETURN;
    }
    if (!configPath || !configPath[0]) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "[msi_record_launch] configPath (-c) is required\n");
        goto RETURN;
    }
    if (!logConfigPath || !logConfigPath[0]) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "[msi_record_launch] logConfigPath (-l) is required\n");
        goto RETURN;
    }

    pid_t pid = fork();
    if (pid < 0) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "[msi_record_launch] fork() failed, errno=%d\n", errno);
        goto RETURN;
    }

    if (pid == 0) {
        /* Child: detach from terminal process group so Ctrl+C does not reach this process */
        setsid();
        setenv("LD_LIBRARY_PATH", "./lib", 1);

        /* Override ASAN_OPTIONS so msi_record logs go to its own directory, not the parent's */
        // if (asanBaseDir && asanBaseDir[0]) {
        //     mkdir_p(asanBaseDir);
        //
        //     time_t now = time(NULL);
        //     struct tm *tm_info = localtime(&now);
        //     char timeStr[32];
        //     strftime(timeStr, sizeof(timeStr), "%Y%m%d_%H%M%S", tm_info);
        //
        //     char asanOpts[600];
        //     if (uid && uid[0])
        //         snprintf(asanOpts, sizeof(asanOpts),
        //                  "log_path=%s/asan_log_%s.msi_record_%s:log_exe_name=true:disable_coredump=0:unmap_shadow_on_exit=1:abort_on_error=1",
        //                  asanBaseDir, timeStr, uid);
        //     else
        //         snprintf(asanOpts, sizeof(asanOpts),
        //                  "log_path=%s/asan_log_%s:log_exe_name=true:disable_coredump=0:unmap_shadow_on_exit=1:abort_on_error=1",
        //                  asanBaseDir, timeStr);
        //     setenv("ASAN_OPTIONS", asanOpts, 1);
        // }


        const char *args[12];
        int i = 0;
        args[i++] = binaryPath;
        args[i++] = "-c"; args[i++] = configPath;
        args[i++] = "-l"; args[i++] = logConfigPath;
        if (uid && uid[0]) { args[i++] = "-u"; args[i++] = uid; }
        if (useScm)        { args[i++] = "-t"; args[i++] = "1"; }
        args[i] = NULL;

        execv(binaryPath, (char * const *)args);
        _exit(1);  /* execv only returns on error */
    }

    /* Parent: child is running in background */
    print_msi_logs(LL_SUCCESS, __FILE__, __LINE__, "[msi_record_launch] msi_record [uid=%s] launched (pid=%d)\n",
                   (uid && uid[0]) ? uid : "(none)", (int)pid);
    ret = 0;

    RETURN:
    return ret;
}