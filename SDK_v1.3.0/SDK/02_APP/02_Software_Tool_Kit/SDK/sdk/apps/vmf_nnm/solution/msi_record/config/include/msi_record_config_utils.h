//
// Created by meimei on 2026/4/8.
//

#ifndef SDK_MSI_RECORD_CONFIG_UTILS_H
#define SDK_MSI_RECORD_CONFIG_UTILS_H

#include <stdint.h>
#include "../../../msi_common/record/include/record_utils.h"  /* MSI_RECORD_CONTAINER_TYPE_E */

#define SEARCH_STRING_LENGTH    256


/***********************************************************************************************/
/**                                             Key                                            **/
/***********************************************************************************************/
/****************************************************/
/**           MSI Record Config Key [Root]         **/
/****************************************************/
#define MSI_RECORD_CONFIG_ROOT_KEY                  "General"


/****************************************************/
/**             MSI Record Config Key              **/
/****************************************************/

/** Recording Output **/
#define MSI_RECORD_CONFIG_KEY_RECORD_PATH           "path"
#define MSI_RECORD_CONFIG_KEY_CONTAINER_TYPE        "container_type"
#define MSI_RECORD_CONFIG_KEY_FPS                   "fps"
#define MSI_RECORD_CONFIG_KEY_DURATION_SEC          "duration"
#define MSI_RECORD_CONFIG_KEY_MAX_FILE_SIZE         "maximum_file_size"

/** Video Source **/
#define MSI_RECORD_CONFIG_KEY_RECEIVE_VIDEO         "receive_video"
#define MSI_RECORD_CONFIG_KEY_VIDEO_PATH            "video_path"
#define MSI_RECORD_CONFIG_KEY_VIDEO_CMD_FIFO        "video_command_fifo"

/** Audio Source **/
#define MSI_RECORD_CONFIG_KEY_RECEIVE_AUDIO         "receive_audio"
#define MSI_RECORD_CONFIG_KEY_AUDIO_PATH            "audio_path"
#define MSI_RECORD_CONFIG_KEY_AUDIO_CMD_FIFO        "audio_command_fifo"

/** Storage Management **/
#define MSI_RECORD_CONFIG_KEY_RESERVED_MB           "reserved"
#define MSI_RECORD_CONFIG_KEY_RESERVED_PERCENT      "reserved_percent"
#define MSI_RECORD_CONFIG_KEY_CYCLIC_STORAGE        "cyclic_storage"
#define MSI_RECORD_CONFIG_KEY_PERSISTENCE_PATH      "persistence_path"
#define MSI_RECORD_CONFIG_KEY_PERSISTENCE_RESERVE   "persistence_reserved"

/** Advanced **/
#define MSI_RECORD_CONFIG_KEY_LOG_PATH              "log_path"
#define MSI_RECORD_CONFIG_KEY_LOG_LEVEL             "log_level"
#define MSI_RECORD_CONFIG_KEY_AVI_WITH_HEADER       "avi_with_header"
#define MSI_RECORD_CONFIG_KEY_FRAME_RATE_MODE       "frame_rate_mode"
#define MSI_RECORD_CONFIG_KEY_SAVE_TIMESTAMP        "save_timestamp"
#define MSI_RECORD_CONFIG_KEY_TIMESTAMP_PATH        "timestamp_path"


/***********************************************************************************************/
/**                                           Default                                          **/
/***********************************************************************************************/
/****************************************************/
/**             MSI Record Config Default          **/
/****************************************************/

/** Recording Output **/
#define MSI_RECORD_CONFIG_DEFAULT_RECORD_PATH       NULL
#define MSI_RECORD_CONFIG_DEFAULT_CONTAINER_TYPE    0
#define MSI_RECORD_CONFIG_DEFAULT_FPS               30
#define MSI_RECORD_CONFIG_DEFAULT_DURATION_SEC      180
#define MSI_RECORD_CONFIG_DEFAULT_MAX_FILE_SIZE     0

/** Video Source **/
#define MSI_RECORD_CONFIG_DEFAULT_RECEIVE_VIDEO     1
#define MSI_RECORD_CONFIG_DEFAULT_VIDEO_PATH        NULL
#define MSI_RECORD_CONFIG_DEFAULT_VIDEO_CMD_FIFO    NULL

/** Audio Source **/
#define MSI_RECORD_CONFIG_DEFAULT_RECEIVE_AUDIO     0
#define MSI_RECORD_CONFIG_DEFAULT_AUDIO_PATH        NULL
#define MSI_RECORD_CONFIG_DEFAULT_AUDIO_CMD_FIFO    NULL

/** Storage Management **/
#define MSI_RECORD_CONFIG_DEFAULT_RESERVED_MB       1024
#define MSI_RECORD_CONFIG_DEFAULT_RESERVED_PERCENT  90
#define MSI_RECORD_CONFIG_DEFAULT_CYCLIC_STORAGE    1
#define MSI_RECORD_CONFIG_DEFAULT_PERSISTENCE_PATH  NULL
#define MSI_RECORD_CONFIG_DEFAULT_PERSISTENCE_RESERVE 1024

/** Advanced **/
#define MSI_RECORD_CONFIG_DEFAULT_LOG_PATH          NULL
#define MSI_RECORD_CONFIG_DEFAULT_LOG_LEVEL         "warning"
#define MSI_RECORD_CONFIG_DEFAULT_AVI_WITH_HEADER   0
#define MSI_RECORD_CONFIG_DEFAULT_FRAME_RATE_MODE   0
#define MSI_RECORD_CONFIG_DEFAULT_SAVE_TIMESTAMP    0
#define MSI_RECORD_CONFIG_DEFAULT_TIMESTAMP_PATH    NULL


/***********************************************************************************************/
/**                                        Data Structure                                      **/
/***********************************************************************************************/
/****************************************************/
/**         MSI Record Config Information          **/
/****************************************************/
typedef struct {
    /** Recording Output **/
    char                       *recordPath;     // General:path
    MSI_RECORD_CONTAINER_TYPE_E containerType;  // General:container_type (0=AVI, 1=MP4v1, 2=MP4v2, 3=TS)
    int                         fps;            // General:fps
    int                         durationSec;    // General:duration
    uint32_t                    maxFileSizeMb;  // General:maximum_file_size (MB, 0=unlimited)

    /** Video Source **/
    int   receiveVideo;     // General:receive_video
    char *videoPath;        // General:video_path
    char *videoCmdFifo;     // General:video_command_fifo

    /** Audio Source **/
    int   receiveAudio;     // General:receive_audio
    char *audioPath;        // General:audio_path
    char *audioCmdFifo;     // General:audio_command_fifo

    /** Storage Management **/
    uint32_t  reservedMb;           // General:reserved
    uint32_t  reservedPercent;      // General:reserved_percent
    int       enableCyclicStorage;  // General:cyclic_storage

    /** Advanced **/
    int   aviWithHeader;    // General:avi_with_header
    int   frameRateMode;    // General:frame_rate_mode
    int   saveTimestamp;    // General:save_timestamp
    char *timestampPath;    // General:timestamp_path
} MSI_RECORD_CONFIG_INFO_T;


/***********************************************************************************************/
/**                                       Function Declaration                                 **/
/***********************************************************************************************/
/**
 * Set MSI record config dictionary
 *
 * @param path
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_msi_record_config_dictionary(char *path);

/** Recording Output **/
char    *get_record_path_by_config();
int      get_container_type_by_config();
int      get_fps_by_config();
int      get_duration_sec_by_config();
int      get_max_file_size_mb_by_config();

/** Video Source **/
int      get_receive_video_by_config();
char    *get_video_path_by_config();
char    *get_video_cmd_fifo_by_config();

/** Audio Source **/
int      get_receive_audio_by_config();
char    *get_audio_path_by_config();
char    *get_audio_cmd_fifo_by_config();

/** Storage Management **/
int      get_reserved_mb_by_config();
int      get_reserved_percent_by_config();
int      get_cyclic_storage_by_config();
char    *get_persistence_path_by_config();
int      get_persistence_reserve_days_by_config();

/** Advanced **/
char    *get_log_path_by_config();
char    *get_log_level_by_config();
int      get_avi_with_header_by_config();
int      get_frame_rate_mode_by_config();
int      get_save_timestamp_by_config();
char    *get_timestamp_path_by_config();

/**
 * Load MSI record config
 *
 * @param msiRecordConfigInfo
 */
void load_msi_record_config(MSI_RECORD_CONFIG_INFO_T *msiRecordConfigInfo);

/**
 * Validate MSI record config
 * Checks required fields and logical constraints.
 *
 * @param msiRecordConfigInfo
 *
 * @return [int]  0: Valid
 *               -1: Invalid
 */
int validate_msi_record_config(const MSI_RECORD_CONFIG_INFO_T *msiRecordConfigInfo);

#endif //SDK_MSI_RECORD_CONFIG_UTILS_H