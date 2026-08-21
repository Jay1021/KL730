//
// Created by meimei on 2026/4/8.
//

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <sys/stat.h>

#include "include/msi_record_config_utils.h"

#include "../../msi_common/log/include/log.h"

#include "../../../../../vtcs_root_leipzig/include/iniparser/iniparser.h"
#include "../../../../../vtcs_root_leipzig/include/iniparser/dictionary.h"

static char       *configPath       = NULL;
static dictionary *configDictionary = NULL;
static char        searchStr[SEARCH_STRING_LENGTH] = {0};
static const char *tmp = NULL;


/**
 * 載入 INI 設定檔並建立 configDictionary
 *
 * 驗證 path 是否存在且為一般檔案（非目錄），
 * 成功後以 iniparser_load() 載入為 dictionary 供後續 getter 使用。
 *
 * @param path  INI 設定檔的絕對或相對路徑
 *
 * @return [int]  0: 成功
 *               -1: 失敗（path 為 NULL、檔案不存在或非一般檔案）
 */
int set_msi_record_config_dictionary(char *path) {
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "=====>   Set MSI Record Config Dictionary   <=====\n");
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "Config path: %s\n", path);
    int ret = -1;

    if (path == NULL) {
        print_msi_logs_force_write_file(LL_ERROR, __FILE__, __LINE__, "Config path is NULL !!!\n");
        goto RETURN;
    }

    struct stat info;
    if (stat(path, &info) != 0) {
        print_msi_logs_force_write_file(LL_ERROR, __FILE__, __LINE__, "Config file does not exist !!!\n");
        goto RETURN;
    }
    if (!(info.st_mode & S_IFREG)) {
        print_msi_logs_force_write_file(LL_ERROR, __FILE__, __LINE__, "Config path is not a file !!!\n");
        goto RETURN;
    }

    configPath       = strdup(path);
    configDictionary = iniparser_load(configPath);
    ret = 0;
    print_msi_logs_force_write_file(LL_SUCCESS, __FILE__, __LINE__, "Set MSI Record config dictionary succeeded.\n");

    RETURN:
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "==================================================\n");
    return ret;
}


/***********************************************************************************************/
/**                                      Recording Output                                      **/
/***********************************************************************************************/

/**
 * 讀取錄影檔案儲存目錄（General:path）
 *
 * @return 成功回傳複製的字串指標（呼叫端需自行 free）；找不到時回傳 NULL
 */
char *get_record_path_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", MSI_RECORD_CONFIG_ROOT_KEY, MSI_RECORD_CONFIG_KEY_RECORD_PATH);
    tmp = iniparser_getstring(configDictionary, searchStr, MSI_RECORD_CONFIG_DEFAULT_RECORD_PATH);
    return tmp ? strdup(tmp) : NULL;
}

/**
 * 讀取容器格式（General:container_type）
 *
 * @return 0=AVI, 1=MP4v1, 2=MP4v2, 3=TS；預設值為 MSI_RECORD_CONFIG_DEFAULT_CONTAINER_TYPE
 */
int get_container_type_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", MSI_RECORD_CONFIG_ROOT_KEY, MSI_RECORD_CONFIG_KEY_CONTAINER_TYPE);
    return iniparser_getint(configDictionary, searchStr, MSI_RECORD_CONFIG_DEFAULT_CONTAINER_TYPE);
}

/**
 * 讀取視訊輸入幀率（General:fps）
 *
 * @return 幀率（frames per second）；預設值為 MSI_RECORD_CONFIG_DEFAULT_FPS
 */
int get_fps_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", MSI_RECORD_CONFIG_ROOT_KEY, MSI_RECORD_CONFIG_KEY_FPS);
    return iniparser_getint(configDictionary, searchStr, MSI_RECORD_CONFIG_DEFAULT_FPS);
}

/**
 * 讀取每個錄影片段的時間長度（General:duration）
 *
 * @return 片段長度（秒）；預設值為 MSI_RECORD_CONFIG_DEFAULT_DURATION_SEC
 */
int get_duration_sec_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", MSI_RECORD_CONFIG_ROOT_KEY, MSI_RECORD_CONFIG_KEY_DURATION_SEC);
    return iniparser_getint(configDictionary, searchStr, MSI_RECORD_CONFIG_DEFAULT_DURATION_SEC);
}

/**
 * 讀取單一錄影檔案大小上限（General:maximum_file_size）
 *
 * @return 大小上限（MB）；0 表示不限制；預設值為 MSI_RECORD_CONFIG_DEFAULT_MAX_FILE_SIZE
 */
int get_max_file_size_mb_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", MSI_RECORD_CONFIG_ROOT_KEY, MSI_RECORD_CONFIG_KEY_MAX_FILE_SIZE);
    return iniparser_getint(configDictionary, searchStr, MSI_RECORD_CONFIG_DEFAULT_MAX_FILE_SIZE);
}


/***********************************************************************************************/
/**                                        Video Source                                        **/
/***********************************************************************************************/

/**
 * 讀取是否啟用視訊接收（General:receive_video）
 *
 * @return 1=啟用, 0=停用；預設值為 MSI_RECORD_CONFIG_DEFAULT_RECEIVE_VIDEO
 */
int get_receive_video_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", MSI_RECORD_CONFIG_ROOT_KEY, MSI_RECORD_CONFIG_KEY_RECEIVE_VIDEO);
    return iniparser_getint(configDictionary, searchStr, MSI_RECORD_CONFIG_DEFAULT_RECEIVE_VIDEO);
}

/**
 * 讀取視訊 SRB/SCM 名稱（General:video_path）
 *
 * @return 成功回傳複製的字串指標（呼叫端需自行 free）；找不到時回傳 NULL
 */
char *get_video_path_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", MSI_RECORD_CONFIG_ROOT_KEY, MSI_RECORD_CONFIG_KEY_VIDEO_PATH);
    tmp = iniparser_getstring(configDictionary, searchStr, MSI_RECORD_CONFIG_DEFAULT_VIDEO_PATH);
    return tmp ? strdup(tmp) : NULL;
}

/**
 * 讀取視訊 encoder 指令 FIFO 路徑（General:video_command_fifo）
 * 支援 "@N" 後綴指定 channel，例如："/tmp/venc/c0/command.fifo@0"
 *
 * @return 成功回傳複製的字串指標（呼叫端需自行 free）；找不到時回傳 NULL
 */
char *get_video_cmd_fifo_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", MSI_RECORD_CONFIG_ROOT_KEY, MSI_RECORD_CONFIG_KEY_VIDEO_CMD_FIFO);
    tmp = iniparser_getstring(configDictionary, searchStr, MSI_RECORD_CONFIG_DEFAULT_VIDEO_CMD_FIFO);
    return tmp ? strdup(tmp) : NULL;
}


/***********************************************************************************************/
/**                                        Audio Source                                        **/
/***********************************************************************************************/

/**
 * 讀取是否啟用音訊接收（General:receive_audio）
 *
 * @return 1=啟用, 0=停用；預設值為 MSI_RECORD_CONFIG_DEFAULT_RECEIVE_AUDIO
 */
int get_receive_audio_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", MSI_RECORD_CONFIG_ROOT_KEY, MSI_RECORD_CONFIG_KEY_RECEIVE_AUDIO);
    return iniparser_getint(configDictionary, searchStr, MSI_RECORD_CONFIG_DEFAULT_RECEIVE_AUDIO);
}

/**
 * 讀取音訊 SRB/SCM 名稱（General:audio_path）
 *
 * @return 成功回傳複製的字串指標（呼叫端需自行 free）；找不到時回傳 NULL
 */
char *get_audio_path_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", MSI_RECORD_CONFIG_ROOT_KEY, MSI_RECORD_CONFIG_KEY_AUDIO_PATH);
    tmp = iniparser_getstring(configDictionary, searchStr, MSI_RECORD_CONFIG_DEFAULT_AUDIO_PATH);
    return tmp ? strdup(tmp) : NULL;
}

/**
 * 讀取音訊 encoder 指令 FIFO 路徑（General:audio_command_fifo）
 * 支援 "@N" 後綴指定 channel，例如："/tmp/aenc/c0/command.fifo@0"
 *
 * @return 成功回傳複製的字串指標（呼叫端需自行 free）；找不到時回傳 NULL
 */
char *get_audio_cmd_fifo_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", MSI_RECORD_CONFIG_ROOT_KEY, MSI_RECORD_CONFIG_KEY_AUDIO_CMD_FIFO);
    tmp = iniparser_getstring(configDictionary, searchStr, MSI_RECORD_CONFIG_DEFAULT_AUDIO_CMD_FIFO);
    return tmp ? strdup(tmp) : NULL;
}


/***********************************************************************************************/
/**                                     Storage Management                                     **/
/***********************************************************************************************/

/**
 * 讀取儲存分區最小保留空間（General:reserved）
 *
 * @return 保留空間（MB）；預設值為 MSI_RECORD_CONFIG_DEFAULT_RESERVED_MB
 */
int get_reserved_mb_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", MSI_RECORD_CONFIG_ROOT_KEY, MSI_RECORD_CONFIG_KEY_RESERVED_MB);
    return iniparser_getint(configDictionary, searchStr, MSI_RECORD_CONFIG_DEFAULT_RESERVED_MB);
}

/**
 * 讀取儲存分區使用率上限（General:reserved_percent）
 * 超過此百分比視為磁碟已滿，與 reserved MB 搭配使用。
 *
 * @return 使用率上限（1–100）；預設值為 MSI_RECORD_CONFIG_DEFAULT_RESERVED_PERCENT
 */
int get_reserved_percent_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", MSI_RECORD_CONFIG_ROOT_KEY, MSI_RECORD_CONFIG_KEY_RESERVED_PERCENT);
    return iniparser_getint(configDictionary, searchStr, MSI_RECORD_CONFIG_DEFAULT_RESERVED_PERCENT);
}

/**
 * 讀取是否啟用循環覆蓋舊檔（General:cyclic_storage）
 * 啟用時，磁碟空間不足會自動刪除最舊的錄影檔案。
 *
 * @return 1=啟用, 0=停用；預設值為 MSI_RECORD_CONFIG_DEFAULT_CYCLIC_STORAGE
 */
int get_cyclic_storage_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", MSI_RECORD_CONFIG_ROOT_KEY, MSI_RECORD_CONFIG_KEY_CYCLIC_STORAGE);
    return iniparser_getint(configDictionary, searchStr, MSI_RECORD_CONFIG_DEFAULT_CYCLIC_STORAGE);
}

/**
 * 讀取事件片段保存目錄（General:persistence_path）
 * forceSave 時會將錄影檔移到此目錄下的 videoclips/ 子目錄。
 *
 * @return 成功回傳複製的字串指標（呼叫端需自行 free）；找不到時回傳 NULL
 */
char *get_persistence_path_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", MSI_RECORD_CONFIG_ROOT_KEY, MSI_RECORD_CONFIG_KEY_PERSISTENCE_PATH);
    tmp = iniparser_getstring(configDictionary, searchStr, MSI_RECORD_CONFIG_DEFAULT_PERSISTENCE_PATH);
    return tmp ? strdup(tmp) : NULL;
}

/**
 * 讀取事件片段保留天數（General:persistence_reserved）
 * Checker 執行緒會定期清除超過此天數的事件片段。
 *
 * @return 保留天數；預設值為 MSI_RECORD_CONFIG_DEFAULT_PERSISTENCE_RESERVE
 */
int get_persistence_reserve_days_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", MSI_RECORD_CONFIG_ROOT_KEY, MSI_RECORD_CONFIG_KEY_PERSISTENCE_RESERVE);
    return iniparser_getint(configDictionary, searchStr, MSI_RECORD_CONFIG_DEFAULT_PERSISTENCE_RESERVE);
}


/***********************************************************************************************/
/**                                          Advanced                                          **/
/***********************************************************************************************/


/**
 * 讀取 AVI 建檔時是否寫入完整 header（General:avi_with_header）
 *
 * @return 1=寫入 header, 0=不寫入；預設值為 MSI_RECORD_CONFIG_DEFAULT_AVI_WITH_HEADER
 */
int get_avi_with_header_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", MSI_RECORD_CONFIG_ROOT_KEY, MSI_RECORD_CONFIG_KEY_AVI_WITH_HEADER);
    return iniparser_getint(configDictionary, searchStr, MSI_RECORD_CONFIG_DEFAULT_AVI_WITH_HEADER);
}

/**
 * 讀取 MP4 幀率模式（General:frame_rate_mode）
 *
 * @return 0=Variable Frame Rate（VFR）, 1=Constant Frame Rate（CFR）；
 *         預設值為 MSI_RECORD_CONFIG_DEFAULT_FRAME_RATE_MODE
 */
int get_frame_rate_mode_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", MSI_RECORD_CONFIG_ROOT_KEY, MSI_RECORD_CONFIG_KEY_FRAME_RATE_MODE);
    return iniparser_getint(configDictionary, searchStr, MSI_RECORD_CONFIG_DEFAULT_FRAME_RATE_MODE);
}

/**
 * 讀取是否儲存時間戳記 CSV 檔（General:save_timestamp）
 *
 * @return 1=儲存, 0=不儲存；預設值為 MSI_RECORD_CONFIG_DEFAULT_SAVE_TIMESTAMP
 */
int get_save_timestamp_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", MSI_RECORD_CONFIG_ROOT_KEY, MSI_RECORD_CONFIG_KEY_SAVE_TIMESTAMP);
    return iniparser_getint(configDictionary, searchStr, MSI_RECORD_CONFIG_DEFAULT_SAVE_TIMESTAMP);
}

/**
 * 讀取時間戳記 CSV 輸出路徑（General:timestamp_path）
 * 每筆寫入的 sample 的 nanosecond 時間戳記都會記錄到此檔案。
 *
 * @return 成功回傳複製的字串指標（呼叫端需自行 free）；找不到時回傳 NULL
 */
char *get_timestamp_path_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", MSI_RECORD_CONFIG_ROOT_KEY, MSI_RECORD_CONFIG_KEY_TIMESTAMP_PATH);
    tmp = iniparser_getstring(configDictionary, searchStr, MSI_RECORD_CONFIG_DEFAULT_TIMESTAMP_PATH);
    return tmp ? strdup(tmp) : NULL;
}


/***********************************************************************************************/
/**                                       Load & Validate                                      **/
/***********************************************************************************************/

/**
 * 讀取全部設定並填入 MSI_RECORD_CONFIG_INFO_T 結構
 *
 * 依序呼叫所有 get_*_by_config() getter，將每個欄位填入 msiRecordConfigInfo，
 * 並將所有設定值以 log 方式輸出，分為四個區塊：
 *   [Recording Output] / [Video Source] / [Audio Source] /
 *   [Storage Management] / [Advanced]
 *
 * @param msiRecordConfigInfo  輸出：填寫完成的設定結構指標
 */
void load_msi_record_config(MSI_RECORD_CONFIG_INFO_T *msiRecordConfigInfo) {
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "=====>          Load MSI Record Config          <=====\n");

    /** Recording Output **/
    msiRecordConfigInfo->recordPath    = get_record_path_by_config();
    msiRecordConfigInfo->containerType = (MSI_RECORD_CONTAINER_TYPE_E) get_container_type_by_config();
    msiRecordConfigInfo->fps           = get_fps_by_config();
    msiRecordConfigInfo->durationSec   = get_duration_sec_by_config();
    msiRecordConfigInfo->maxFileSizeMb = (uint32_t) get_max_file_size_mb_by_config();

    /** Video Source **/
    msiRecordConfigInfo->receiveVideo = get_receive_video_by_config();
    msiRecordConfigInfo->videoPath    = get_video_path_by_config();
    msiRecordConfigInfo->videoCmdFifo = get_video_cmd_fifo_by_config();

    /** Audio Source **/
    msiRecordConfigInfo->receiveAudio = get_receive_audio_by_config();
    msiRecordConfigInfo->audioPath    = get_audio_path_by_config();
    msiRecordConfigInfo->audioCmdFifo = get_audio_cmd_fifo_by_config();

    /** Storage Management **/
    msiRecordConfigInfo->reservedMb            = (uint32_t) get_reserved_mb_by_config();
    msiRecordConfigInfo->reservedPercent       = (uint32_t) get_reserved_percent_by_config();
    msiRecordConfigInfo->enableCyclicStorage   = get_cyclic_storage_by_config();

    /** Advanced **/
    msiRecordConfigInfo->aviWithHeader  = get_avi_with_header_by_config();
    msiRecordConfigInfo->frameRateMode  = get_frame_rate_mode_by_config();
    msiRecordConfigInfo->saveTimestamp  = get_save_timestamp_by_config();
    msiRecordConfigInfo->timestampPath  = get_timestamp_path_by_config();

    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "[ Recording Output ]\n");
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "  Record path         : %s\n", msiRecordConfigInfo->recordPath    ? msiRecordConfigInfo->recordPath    : "(null)");
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "  Container type      : %d (0=AVI, 1=MP4v1, 2=MP4v2)\n", msiRecordConfigInfo->containerType);
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "  FPS                 : %d\n", msiRecordConfigInfo->fps);
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "  Duration (sec)      : %d\n", msiRecordConfigInfo->durationSec);
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "  Max file size       : %u MB (0=unlimited)\n", msiRecordConfigInfo->maxFileSizeMb);
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "[ Video Source ]\n");
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "  Receive video       : %d\n", msiRecordConfigInfo->receiveVideo);
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "  Video path          : %s\n", msiRecordConfigInfo->videoPath    ? msiRecordConfigInfo->videoPath    : "(null)");
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "  Video cmd fifo      : %s\n", msiRecordConfigInfo->videoCmdFifo ? msiRecordConfigInfo->videoCmdFifo : "(null)");
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "[ Audio Source ]\n");
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "  Receive audio       : %d\n", msiRecordConfigInfo->receiveAudio);
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "  Audio path          : %s\n", msiRecordConfigInfo->audioPath    ? msiRecordConfigInfo->audioPath    : "(null)");
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "  Audio cmd fifo      : %s\n", msiRecordConfigInfo->audioCmdFifo ? msiRecordConfigInfo->audioCmdFifo : "(null)");
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "[ Storage Management ]\n");
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "  Reserved            : %u MB\n",  msiRecordConfigInfo->reservedMb);
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "  Reserved percent    : %u%%\n",  msiRecordConfigInfo->reservedPercent);
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "  Cyclic storage      : %d\n",     msiRecordConfigInfo->enableCyclicStorage);
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "[ Advanced ]\n");
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "  AVI w/ header       : %d\n",  msiRecordConfigInfo->aviWithHeader);
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "  Frame rate mode     : %d\n",  msiRecordConfigInfo->frameRateMode);
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "  Save timestamp      : %d\n",  msiRecordConfigInfo->saveTimestamp);
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "  Timestamp path      : %s\n",  msiRecordConfigInfo->timestampPath ? msiRecordConfigInfo->timestampPath : "(null)");

    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "====================================================\n");
}


/**
 * 驗證 MSI_RECORD_CONFIG_INFO_T 中的必填欄位與邏輯約束
 *
 * 驗證規則：
 *   1. recordPath 不可為 NULL（錄影目錄必填）
 *   2. receiveVideo 與 receiveAudio 不可同時為 0（至少啟用一個來源）
 *   3. receiveVideo=1 時，videoPath 不可為 NULL
 *   4. receiveAudio=1 時，audioPath 不可為 NULL
 *   5. saveTimestamp=1 時，timestampPath 不可為 NULL
 *
 * @param msiRecordConfigInfo  待驗證的設定結構指標（const）
 *
 * @return [int]  0: 驗證通過
 *               -1: 驗證失敗（一或多個規則不符）
 */
int validate_msi_record_config(const MSI_RECORD_CONFIG_INFO_T *msiRecordConfigInfo) {
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "=====>        Validate MSI Record Config        <=====\n");
    int ret = 0;

    if (msiRecordConfigInfo->recordPath == NULL) {
        print_logs_and_name(LL_ERROR, __FILE__, __FUNCTION__, "[Recording Output] 'path' is required !!!\n");
        ret = -1;
    }

    if (!msiRecordConfigInfo->receiveVideo && !msiRecordConfigInfo->receiveAudio) {
        print_logs_and_name(LL_ERROR, __FILE__, __FUNCTION__, "At least one source (receive_video or receive_audio) must be enabled !!!\n");
        ret = -1;
    }

    if (msiRecordConfigInfo->receiveVideo && msiRecordConfigInfo->videoPath == NULL) {
        print_logs_and_name(LL_ERROR, __FILE__, __FUNCTION__, "[Video Source] 'video_path' is required when receive_video = 1 !!!\n");
        ret = -1;
    }

    if (msiRecordConfigInfo->receiveAudio && msiRecordConfigInfo->audioPath == NULL) {
        print_logs_and_name(LL_ERROR, __FILE__, __FUNCTION__, "[Audio Source] 'audio_path' is required when receive_audio = 1 !!!\n");
        ret = -1;
    }

    if (msiRecordConfigInfo->saveTimestamp && msiRecordConfigInfo->timestampPath == NULL) {
        print_logs_and_name(LL_ERROR, __FILE__, __FUNCTION__, "[Advanced] 'timestamp_path' is required when save_timestamp = 1 !!!\n");
        ret = -1;
    }

    if (ret == 0)
        print_logs_and_name(LL_SUCCESS, __FILE__, __FUNCTION__, "Config validation passed.\n");

    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "====================================================\n");
    return ret;
}