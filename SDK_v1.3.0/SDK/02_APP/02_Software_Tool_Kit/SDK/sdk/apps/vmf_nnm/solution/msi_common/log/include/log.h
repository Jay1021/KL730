//
// Created by meimei on 2025/3/27.
//

#ifndef SDK_LOG_H
#define SDK_LOG_H

#include <stdbool.h>
#include <stdint.h>

//! Print Logcat Color
#define RED_COLOR     "\033[38;5;1m"
#define GREEN_COLOR   "\033[38;5;2m"
#define YELLOW_COLOR  "\033[38;5;3m"
#define ORANGE_COLOR  "\033[38;5;130m"
#define BROWN_COLOR   "\033[38;5;94m"
#define BLUE_COLOR    "\033[38;5;39m"
#define MAGENTA_COLOR "\033[38;5;201m"
#define RESET_COLOR   "\033[0m"


/****************************************************/
/**                   LOG TYPE                     **/
/****************************************************/
typedef enum {
    LL_NONE    = 0,
    LL_DEBUG   = 1 << 0,   // 0x01
    LL_INFO    = 1 << 1,   // 0x02
    LL_WARNING = 1 << 2,   // 0x04
    LL_ERROR   = 1 << 3,   // 0x08
    LL_SUCCESS   = 1 << 4,   // 0x10
    LL_DETECT    = 1 << 5,   // 0x20
    LL_HIGHLIGHT = 1 << 6    // 0x40 — 臨時 debug 用，輸出為亮洋紅色，方便在 log 中一眼定位
} LOG_TYPE;

/**
 * Set the application name shown in every log line.
 *
 * @param name  Application name string (e.g. "msi_record"); must remain valid for the lifetime of the program
 */
void set_logs_app_name(const char *name);

/**
 * Set the unique identifier shown in every log line (e.g. a device ID or session token).
 * When set, the UID is appended to the log prefix so log lines from different instances
 * can be distinguished even when they share the same app name.
 *
 * @param uid  UID string; must remain valid for the lifetime of the program.
 *            Pass NULL to clear the UID.
 */
void set_logs_app_uid(const char *uid);

/**
 * Set logs level
 *
 * @param level
 */
void set_logs_level(int level);

/**
 * Parse a log level string and apply it via set_logs_level().
 *
 * Supported values (case-insensitive):
 *   "debug"   → LL_DEBUG | LL_INFO | LL_WARNING | LL_ERROR | LL_SUCCESS | LL_DETECT
 *   "info"    → LL_INFO | LL_WARNING | LL_ERROR | LL_SUCCESS
 *   "warning" → LL_WARNING | LL_ERROR
 *   "error"   → LL_ERROR
 *   other / NULL → same as "debug" (all levels)
 *
 * @param level  Level string from config (e.g. "warning")
 */
void set_log_level_from_string(const char *level);

/**
 * Set the log level for file output.
 * Only log entries whose type matches the given level will be written to the log file.
 *
 * @param level  Bitmask of LOG_TYPE values (e.g. LL_WARNING | LL_ERROR)
 */
void set_logs_file_level(int level);

/**
 * Parse a log file level string and apply it via set_logs_level().
 *
 * Supported values (case-insensitive):
 *   "debug"   → LL_DEBUG | LL_INFO | LL_WARNING | LL_ERROR | LL_SUCCESS | LL_DETECT
 *   "info"    → LL_INFO | LL_WARNING | LL_ERROR | LL_SUCCESS
 *   "warning" → LL_WARNING | LL_ERROR
 *   "error"   → LL_ERROR
 *   other / NULL → same as "debug" (all levels)
 *
 * @param level  Level string from config (e.g. "warning")
 */
void set_log_file_level_from_string(const char *level);

/**
 * Initialize log file output.
 * Opens the file in append mode so existing logs are preserved across restarts.
 *
 * @param dirPath  Directory to store the log file (e.g. "/mnt/sd"); filename is auto-generated as YYYY-MM-DD.log
 * @return 0 on success, -1 on failure
 */
int init_logs_file(const char *dirPath);

/**
 * Close the log file and stop file output.
 */
void close_logs_file(void);

/**
 * Print log
 *
 * @param type
 * @param showApplicationName
 * @param logMessage
 * @param ...
 */
void print_logs(LOG_TYPE type, bool showApplicationName, const char* logMessage, ...);

/**
 * Print log and file / function name
 *
 * @param type
 * @param filePath
 * @param functionName
 * @param logMessage
 * @param ...
 */
void print_logs_and_name(LOG_TYPE type, const char* filePath, const char* functionName, const char* logMessage, ...);

/**
 * Force to print msi log (ignores logLevel filter)
 *
 * Console format:  [{TYPE}][{appName}][{fileName}-{lineNumber}] {message}
 *   e.g. [W][My App][msi_record.c-1059] video_get_buf() failed with ret=-1.
 *
 * @param type
 * @param filePath
 * @param codeLineNumber
 * @param logMessage
 * @param ...
 */
void force_print_msi_logs(LOG_TYPE type, const char* filePath, const int codeLineNumber, const char* logMessage, ...);

/**
 * Print msi log
 *
 * Console format:  [{TYPE}][{appName}][{fileName}-{lineNumber}] {message}
 *   e.g. [W][My App][msi_record.c-1059] video_get_buf() failed with ret=-1.
 *
 * @param type
 * @param filePath
 * @param codeLineNumber
 * @param logMessage
 * @param ...
 */
void print_msi_logs(LOG_TYPE type, const char* filePath, const int codeLineNumber, const char* logMessage, ...);

/**
 * Force write msi log to file only (no console output).
 * Respects logFileLevel filter; ignored if log file is not open.
 *
 * File format:    {YYYY-MM-DD HH:MM:SS} [{TYPE}][{appName}][{fileName}-{lineNumber}] {message}
 *   e.g. 2026-04-20 14:32:05 [W][My App][msi_record.c-1059] video_get_buf() failed with ret=-1.
 *
 * @param type
 * @param filePath
 * @param codeLineNumber
 * @param logMessage
 * @param ...
 */
void force_write_msi_logs_to_file(LOG_TYPE type, const char* filePath, const int codeLineNumber, const char* logMessage, ...);

/**
 * Write msi log to file only (no console output).
 * Respects logFileLevel filter; ignored if log file is not open.
 *
 * File format:    {YYYY-MM-DD HH:MM:SS} [{TYPE}][{appName}][{fileName}-{lineNumber}] {message}
 *   e.g. 2026-04-20 14:32:05 [W][My App][msi_record.c-1059] video_get_buf() failed with ret=-1.
 *
 * @param type
 * @param filePath
 * @param codeLineNumber
 * @param logMessage
 * @param ...
 */
void write_msi_logs_to_file(LOG_TYPE type, const char* filePath, const int codeLineNumber, const char* logMessage, ...);

/**
 * Force print msi log with forced file write (respects logLevel filter for console, always writes to file)
 *
 * Console format:  [{TYPE}][{appName}][{fileName}-{lineNumber}] {message}
 *   e.g. [W][My App][msi_record.c-1059] video_get_buf() failed with ret=-1.
 *
 * File format:    {YYYY-MM-DD HH:MM:SS} [{TYPE}][{appName}][{fileName}-{lineNumber}] {message}
 *   e.g. 2026-04-20 14:32:05 [W][My App][msi_record.c-1059] video_get_buf() failed with ret=-1.
 *
 * @param type
 * @param filePath
 * @param codeLineNumber
 * @param logMessage
 * @param ...
 */
void force_print_msi_logs_force_write_file(LOG_TYPE type, const char* filePath, const int codeLineNumber, const char* logMessage, ...);

/**
 * Print msi log with forced file write (respects logLevel filter for console, always writes to file)
 *
 * Console format:  [{TYPE}][{appName}][{fileName}-{lineNumber}] {message}
 *   e.g. [W][My App][msi_record.c-1059] video_get_buf() failed with ret=-1.
 *
 * File format:    {YYYY-MM-DD HH:MM:SS} [{TYPE}][{appName}][{fileName}-{lineNumber}] {message}
 *   e.g. 2026-04-20 14:32:05 [W][My App][msi_record.c-1059] video_get_buf() failed with ret=-1.
 *
 * @param type
 * @param filePath
 * @param codeLineNumber
 * @param logMessage
 * @param ...
 */
void print_msi_logs_force_write_file(LOG_TYPE type, const char* filePath, const int codeLineNumber, const char* logMessage, ...);

/**
 * Set the maximum total size (in MB) allowed for all log files in the log directory.
 * Must be called before start_log_cleanup_thread().
 *
 * @param maxMb  Maximum total size in MB; 0 = no limit
 */
void set_logs_max_total_size_mb(uint32_t maxMb);

/**
 * Set how often the log cleanup thread wakes up to check the log directory size.
 * Must be called before start_log_cleanup_thread().
 *
 * @param intervalSec  Check interval in seconds; 0 resets to the default (60 s)
 */
void set_logs_cleanup_interval_sec(uint32_t intervalSec);

/**
 * Start the background log cleanup thread.
 * Wakes every 60 seconds; deletes the oldest .log files when total size exceeds the limit.
 *
 * @return  0: success  -1: pthread_create failed
 */
int start_log_cleanup_thread(void);

/**
 * Stop the background log cleanup thread and wait for it to exit.
 * No-op if the thread is not running.
 */
void stop_log_cleanup_thread(void);

#endif //SDK_LOG_H
