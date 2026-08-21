//
// Created by meimei on 2026/4/21.
//

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <sys/stat.h>

#include "include/log_config_utils.h"
#include "include/log.h"

#include "../../../../../vtcs_root_leipzig/include/iniparser/iniparser.h"
#include "../../../../../vtcs_root_leipzig/include/iniparser/dictionary.h"

static char       *configPath       = NULL;
static dictionary *configDictionary = NULL;
static char        searchStr[LOG_CONFIG_SEARCH_STRING_LENGTH] = {0};
static const char *tmp = NULL;


/**
 * Load the INI config file and build the internal dictionary.
 * Validates that path is non-NULL, exists, and is a regular file,
 * then loads it with iniparser_load() for subsequent getter calls.
 *
 * @param path  Absolute or relative path to the INI config file
 *
 * @return [int]  0: Success
 *               -1: Failure (path is NULL, file does not exist, or is not a regular file)
 */
int set_msi_log_config_dictionary(char *path) {
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "=====>   Set MSI Log Config Dictionary   <=====\n");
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
    print_msi_logs_force_write_file(LL_SUCCESS, __FILE__, __LINE__, "Set MSI Log config dictionary succeeded.\n");

    RETURN:
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "=================================================\n");
    return ret;
}


/***********************************************************************************************/
/**                                          Getters                                           **/
/***********************************************************************************************/

/**
 * Read log output level (Log:level).
 * Supported values: debug / info / warning / error
 *
 * @return Duplicated string pointer (caller must free); default value copy if not set
 */
char *get_log_level_by_log_config() {
    snprintf(searchStr, LOG_CONFIG_SEARCH_STRING_LENGTH, "%s:%s", MSI_LOG_CONFIG_ROOT_KEY, MSI_LOG_CONFIG_KEY_LEVEL);
    tmp = iniparser_getstring(configDictionary, searchStr, MSI_LOG_CONFIG_DEFAULT_LEVEL);
    return tmp ? strdup(tmp) : NULL;
}

/**
 * Read log file output level (Log:file_level).
 * Only log entries whose type matches this level will be written to the log file.
 * Supported values: debug / info / warning / error
 *
 * @return Duplicated string pointer (caller must free); default value copy if not set
 */
char *get_log_file_level_by_log_config() {
    snprintf(searchStr, LOG_CONFIG_SEARCH_STRING_LENGTH, "%s:%s", MSI_LOG_CONFIG_ROOT_KEY, MSI_LOG_CONFIG_KEY_FILE_LEVEL);
    tmp = iniparser_getstring(configDictionary, searchStr, MSI_LOG_CONFIG_DEFAULT_FILE_LEVEL);
    return tmp ? strdup(tmp) : NULL;
}

/**
 * Read maximum total log directory size (Log:max_size_mb).
 *
 * @return Size in MB; 0 = no limit
 */
uint32_t get_log_max_size_mb_by_log_config() {
    snprintf(searchStr, LOG_CONFIG_SEARCH_STRING_LENGTH, "%s:%s", MSI_LOG_CONFIG_ROOT_KEY, MSI_LOG_CONFIG_KEY_MAX_SIZE_MB);
    return (uint32_t) iniparser_getint(configDictionary, searchStr, MSI_LOG_CONFIG_DEFAULT_MAX_SIZE_MB);
}

/**
 * Read the log cleanup thread check interval (Log:cleanup_interval_sec).
 *
 * @return Interval in seconds; default MSI_LOG_CONFIG_DEFAULT_CLEANUP_INTERVAL
 */
uint32_t get_log_cleanup_interval_sec_by_log_config() {
    snprintf(searchStr, LOG_CONFIG_SEARCH_STRING_LENGTH, "%s:%s", MSI_LOG_CONFIG_ROOT_KEY, MSI_LOG_CONFIG_KEY_CLEANUP_INTERVAL);
    return (uint32_t) iniparser_getint(configDictionary, searchStr, MSI_LOG_CONFIG_DEFAULT_CLEANUP_INTERVAL);
}


/***********************************************************************************************/
/**                                       Load & Validate                                      **/
/***********************************************************************************************/

/**
 * Load all log config fields into MSI_LOG_CONFIG_INFO_T and print them.
 *
 * @param msiLogConfigInfo  Output: pointer to the struct to fill
 */
void load_msi_log_config(MSI_LOG_CONFIG_INFO_T *msiLogConfigInfo) {
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "=====>          Load MSI Log Config          <=====\n");

    msiLogConfigInfo->logLevel     = get_log_level_by_log_config();
    msiLogConfigInfo->logFileLevel = get_log_file_level_by_log_config();
    msiLogConfigInfo->logMaxSizeMb          = get_log_max_size_mb_by_log_config();
    msiLogConfigInfo->logCleanupIntervalSec = get_log_cleanup_interval_sec_by_log_config();

    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "[ Log ]\n");
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "  Level            : %s\n", msiLogConfigInfo->logLevel     ? msiLogConfigInfo->logLevel     : "(null)");
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "  File level       : %s\n", msiLogConfigInfo->logFileLevel ? msiLogConfigInfo->logFileLevel : "(null)");
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "  Max size         : %u MB%s\n", msiLogConfigInfo->logMaxSizeMb, msiLogConfigInfo->logMaxSizeMb == 0 ? " (no limit)" : "");
    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "  Cleanup interval : %u sec\n", msiLogConfigInfo->logCleanupIntervalSec);

    print_msi_logs_force_write_file(LL_INFO, __FILE__, __LINE__, "===================================================\n");
}

/**
 * Validate required fields in MSI_LOG_CONFIG_INFO_T.
 * Checks that logLevel is one of: debug / info / warning / error.
 *
 * @param msiLogConfigInfo  Pointer to the config struct to validate (const)
 *
 * @return [int]  0: Valid
 *               -1: Invalid
 */
int validate_msi_log_config(const MSI_LOG_CONFIG_INFO_T *msiLogConfigInfo) {
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "=====>        Validate MSI Log Config        <=====\n");
    int ret = 0;

    if (msiLogConfigInfo->logLevel != NULL) {
        if (strcasecmp(msiLogConfigInfo->logLevel, "debug")   != 0 &&
            strcasecmp(msiLogConfigInfo->logLevel, "info")    != 0 &&
            strcasecmp(msiLogConfigInfo->logLevel, "warning") != 0 &&
            strcasecmp(msiLogConfigInfo->logLevel, "error")   != 0) {
            print_msi_logs(LL_ERROR, __FILE__, __LINE__,
                           "[Log] Invalid log level: '%s'. Must be debug / info / warning / error !!!\n",
                           msiLogConfigInfo->logLevel);
            ret = -1;
        }
    }

    if (ret == 0)
        print_msi_logs(LL_SUCCESS, __FILE__, __LINE__, "Log config validation passed.\n");

    print_msi_logs(LL_INFO, __FILE__, __LINE__, "===================================================\n");
    return ret;
}