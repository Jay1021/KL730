//
// Created by meimei on 2026/4/21.
//

#ifndef SDK_MSI_LOG_CONFIG_UTILS_H
#define SDK_MSI_LOG_CONFIG_UTILS_H

#include <stdint.h>


#define LOG_CONFIG_SEARCH_STRING_LENGTH  256


/***********************************************************************************************/
/**                                             Key                                            **/
/***********************************************************************************************/
#define MSI_LOG_CONFIG_ROOT_KEY                     "Log"

#define MSI_LOG_CONFIG_KEY_LEVEL                    "level"
#define MSI_LOG_CONFIG_KEY_FILE_LEVEL               "file_level"
#define MSI_LOG_CONFIG_KEY_MAX_SIZE_MB              "max_size_mb"
#define MSI_LOG_CONFIG_KEY_CLEANUP_INTERVAL         "cleanup_interval_sec"


/***********************************************************************************************/
/**                                           Default                                          **/
/***********************************************************************************************/
#define MSI_LOG_CONFIG_DEFAULT_LEVEL                "warning"
#define MSI_LOG_CONFIG_DEFAULT_FILE_LEVEL           "warning"
#define MSI_LOG_CONFIG_DEFAULT_MAX_SIZE_MB          0    /* 0 = no limit */
#define MSI_LOG_CONFIG_DEFAULT_CLEANUP_INTERVAL     60    /* seconds */


/***********************************************************************************************/
/**                                        Data Structure                                      **/
/***********************************************************************************************/
typedef struct {
    char     *logLevel;                 // Log:level                — console output level: "debug" / "info" / "warning" / "error"
    char     *logFileLevel;             // Log:file_level           — file output level:    "debug" / "info" / "warning" / "error"
    uint32_t  logMaxSizeMb;             // Log:max_size_mb          — max total log dir size in MB; 0 = no limit
    uint32_t  logCleanupIntervalSec;    // Log:cleanup_interval_sec — how often the cleanup thread runs (seconds)
} MSI_LOG_CONFIG_INFO_T;


/***********************************************************************************************/
/**                                       Function Declaration                                 **/
/***********************************************************************************************/
/**
 * Load the INI config file and build the internal dictionary.
 * Must be called before any get_* function.
 *
 * @param path  Absolute or relative path to the INI config file
 *
 * @return [int]  0: Success
 *               -1: Failure (path is NULL, file does not exist, or is not a regular file)
 */
int set_msi_log_config_dictionary(char *path);

/**
 * Read log output level (Log:level).
 * Supported values: debug / info / warning / error
 *
 * @return Duplicated string pointer (caller must free); default value copy if not set
 */
char *get_log_level_by_log_config();

/**
 * Read log file output level (Log:file_level).
 * Only log entries whose type matches this level will be written to the log file.
 * Supported values: debug / info / warning / error
 *
 * @return Duplicated string pointer (caller must free); default value copy if not set
 */
char *get_log_file_level_by_log_config();

/**
 * Read maximum total log directory size (Log:max_size_mb).
 * When the total size of all .log files exceeds this value the cleanup thread
 * deletes the oldest log files until the total is back under the limit.
 *
 * @return Size in MB; 0 = no limit
 */
uint32_t get_log_max_size_mb_by_log_config();

/**
 * Read the log cleanup thread check interval (Log:cleanup_interval_sec).
 *
 * @return Interval in seconds; default MSI_LOG_CONFIG_DEFAULT_CLEANUP_INTERVAL
 */
uint32_t get_log_cleanup_interval_sec_by_log_config();

/**
 * Load all log config fields into MSI_LOG_CONFIG_INFO_T.
 *
 * @param msiLogConfigInfo  Output: pointer to the struct to fill
 */
void load_msi_log_config(MSI_LOG_CONFIG_INFO_T *msiLogConfigInfo);

/**
 * Validate required fields in MSI_LOG_CONFIG_INFO_T.
 * Currently validates that logLevel is one of: debug / info / warning / error.
 *
 * @param msiLogConfigInfo  Pointer to the config struct to validate (const)
 *
 * @return [int]  0: Valid
 *               -1: Invalid
 */
int validate_msi_log_config(const MSI_LOG_CONFIG_INFO_T *msiLogConfigInfo);

#endif //SDK_MSI_LOG_CONFIG_UTILS_H