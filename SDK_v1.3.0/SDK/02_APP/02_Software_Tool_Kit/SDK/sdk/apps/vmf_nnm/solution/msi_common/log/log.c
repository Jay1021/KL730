//
// Created by meimei on 2025/3/27.
//

#include <stdio.h>
#include <stdarg.h>
#include <stdbool.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>
#include <sys/stat.h>
#include <dirent.h>
#include <pthread.h>
#include "include/log.h"
#include "../include/directory_utils.h"

static int         logLevel         = LL_DEBUG | LL_INFO | LL_WARNING | LL_ERROR | LL_SUCCESS | LL_DETECT | LL_HIGHLIGHT;
static int         logFileLevel     = LL_WARNING | LL_ERROR;  /* levels written to log file; default: WARNING and ERROR only */
static FILE       *logFile          = NULL;   /* log file handle; NULL = file output disabled */
static const char *appName          = "Default App Name";  /* application name shown in every log line */
static const char *appUid           = NULL;  /* optional UID appended to every log line; NULL = not set */
static char        logDirPath[512]  = {0};  /* directory used by init_logs_file; empty = file output disabled */
static int         logFileDay       = -1;   /* tm_mday of the currently open log file; -1 = none */

static uint64_t        logMaxTotalBytes  = 0;                          /* log 目錄總大小上限（bytes）；0 = 不限制 */
static uint32_t        logCleanupIntervalSec = 60;                    /* 清理執行緒每次休眠時間（秒）；預設 60 秒 */
static pthread_t       logCleanupThread;                               /* log 清理執行緒 handle */
static volatile int    logCleanupRunning = 0;                          /* 1 = 清理執行緒執行中；0 = 已停止 */
static pthread_mutex_t logCleanupMutex   = PTHREAD_MUTEX_INITIALIZER;  /* 搭配 logCleanupCond 使用的 mutex */
static pthread_cond_t  logCleanupCond    = PTHREAD_COND_INITIALIZER;   /* 用於喚醒或停止清理執行緒的條件變數 */

/**
 * Log type to string
 *
 * @param type
 *
 * @return [const char*]
 */
const char* log_type_to_string(LOG_TYPE type) {
    switch (type) {
        case LL_DEBUG:   return "D";
        case LL_INFO:    return "I";
        case LL_WARNING: return "W";
        case LL_ERROR:   return "E";
        case LL_SUCCESS: return "S";
        case LL_DETECT:    return "D";
        case LL_HIGHLIGHT: return "H";
        default:           return "UNKNOWN";
    }
}

/**
 * Get color by log type
 *
 * @param type
 *
 * @return [const char*]
 */
const char* get_color_by_log_type(LOG_TYPE type) {
    switch (type) {
        case LL_DEBUG:   return BROWN_COLOR;
        case LL_INFO:    return ORANGE_COLOR;
        case LL_WARNING: return YELLOW_COLOR;
        case LL_ERROR:   return RED_COLOR;
        case LL_SUCCESS: return GREEN_COLOR;
        case LL_DETECT:    return BLUE_COLOR;
        case LL_HIGHLIGHT: return MAGENTA_COLOR;
        default:           return RESET_COLOR;
    }
}

/**
 * Set the application name shown in every log line.
 *
 * @param name  Application name string (e.g. "msi_record"); must remain valid for the lifetime of the program
 */
void set_logs_app_name(const char *name) {
    if (name) appName = name;
}

/**
 * Set the unique identifier shown in every log line (e.g. a device ID or session token).
 * When set, the UID is appended to the log prefix so log lines from different instances
 * can be distinguished even when they share the same app name.
 *
 * @param uid  UID string; must remain valid for the lifetime of the program.
 *            Pass NULL to clear the UID.
 */
void set_logs_app_uid(const char *uid) {
    appUid = uid;
}

/**
 * Set logs level
 *
 * @param level
 */
void set_logs_level(int level) {
    logLevel = level;
}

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
void set_log_level_from_string(const char *level) {
    int mask;
    if (!level || strcasecmp(level, "debug") == 0)
        mask = LL_DEBUG | LL_INFO | LL_WARNING | LL_ERROR | LL_SUCCESS | LL_DETECT | LL_HIGHLIGHT;
    else if (strcasecmp(level, "info") == 0)
        mask = LL_INFO | LL_WARNING | LL_ERROR | LL_SUCCESS;
    else if (strcasecmp(level, "warning") == 0)
        mask = LL_WARNING | LL_ERROR;
    else if (strcasecmp(level, "error") == 0)
        mask = LL_ERROR;
    else
        mask = LL_DEBUG | LL_INFO | LL_WARNING | LL_ERROR | LL_SUCCESS | LL_DETECT | LL_HIGHLIGHT;
    set_logs_level(mask);
}

/**
 * Set the log level for file output.
 * Only log entries whose type matches the given level will be written to the log file.
 *
 * @param level  Bitmask of LOG_TYPE values (e.g. LL_WARNING | LL_ERROR)
 */
void set_logs_file_level(int level) {
    logFileLevel = level;
}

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
void set_log_file_level_from_string(const char *level) {
    int mask;
    if (!level || strcasecmp(level, "debug") == 0)
        mask = LL_DEBUG | LL_INFO | LL_WARNING | LL_ERROR | LL_SUCCESS | LL_DETECT | LL_HIGHLIGHT;
    else if (strcasecmp(level, "info") == 0)
        mask = LL_INFO | LL_WARNING | LL_ERROR | LL_SUCCESS;
    else if (strcasecmp(level, "warning") == 0)
        mask = LL_WARNING | LL_ERROR;
    else if (strcasecmp(level, "error") == 0)
        mask = LL_ERROR;
    else
        mask = LL_DEBUG | LL_INFO | LL_WARNING | LL_ERROR | LL_SUCCESS | LL_DETECT | LL_HIGHLIGHT;
    set_logs_file_level(mask);
}

/**
 * Close any open log file, create and open today's daily log file, and update logFileDay.
 * Filename format:
 *   - appUid set:     {logDirPath}/{appName}_{YYYYMMDD}_{appUid}.log
 *   - appUid not set: {logDirPath}/{appName}_{YYYYMMDD}.log
 * Opens in append mode so existing content is preserved across restarts.
 *
 * @return  0: succeeded
 *         -1: failed
 */
int _create_and_open_new_log_file() {
    /* Get the current date and build today's log file path */
    const time_t now = time(NULL);
    const struct tm *t = localtime(&now);
    char filePath[1024];
    if (appUid)
        snprintf(filePath, sizeof(filePath), "%s/%s_%04d%02d%02d_%s.log", logDirPath, appName, t->tm_year + 1900, t->tm_mon + 1, t->tm_mday, appUid);
    else
        snprintf(filePath, sizeof(filePath), "%s/%s_%04d%02d%02d.log",    logDirPath, appName, t->tm_year + 1900, t->tm_mon + 1, t->tm_mday);

    if (logFile) fclose(logFile);
    logFile    = fopen(filePath, "a");
    logFileDay = logFile ? t->tm_mday : -1;
    return logFile ? 0 : -1;
}

/**
 * Initialize log file output.
 * Opens the file in append mode so existing logs are preserved across restarts.
 *
 * @param dirPath  Directory to store the log file (e.g. "/mnt/sd"); filename is auto-generated as YYYY-MM-DD.log
 * @return  0: succeeded
 *         -1: failed
 */
int init_logs_file(const char *dirPath) {
    if (!dirPath) return -1;

    struct stat st;
    if (stat(dirPath, &st) != 0 || !S_ISDIR(st.st_mode)) {
        print_msi_logs(LL_INFO, __FILE__, __LINE__, "Log directory not found, creating: %s\n", dirPath);
        if (mkdir_p(dirPath) != 0) {
            print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Create log directory failed: %s\n", dirPath);
            return -1;
        }
        print_msi_logs(LL_SUCCESS, __FILE__, __LINE__, "Create log directory succeeded: %s\n", dirPath);
    }

    snprintf(logDirPath, sizeof(logDirPath), "%s", dirPath);
    return _create_and_open_new_log_file();

    // time_t now = time(NULL);
    // struct tm *t = localtime(&now);
    // char filePath[1024];
    // snprintf(filePath, sizeof(filePath), "%s/%s_%04d-%02d-%02d.log", logDirPath, appName, t->tm_year + 1900, t->tm_mon + 1, t->tm_mday);
    //
    // if (logFile) fclose(logFile);
    // logFile = fopen(filePath, "a");
    // if (!logFile) return -1;
    // logFileDay = t->tm_mday;
    // return 0;
}

/**
 * Close the log file and stop file output.
 */
void close_logs_file(void) {
    if (logFile) {
        fclose(logFile);
        logFile = NULL;
    }
}

/**
 * Reopen the log file if the calendar day has changed since last open.
 * Called before every file write to ensure logs always land in the correct daily file.
 * No-op if file output is not active.
 */
void rotate_log_file_if_needed(void) {
    if (!logFile || logDirPath[0] == '\0') return;

    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    if (t->tm_mday == logFileDay) return;

    _create_and_open_new_log_file();
    // char filePath[1024];
    // snprintf(filePath, sizeof(filePath), "%s/%s_%04d-%02d-%02d.log", logDirPath, appName, t->tm_year + 1900, t->tm_mon + 1, t->tm_mday);
    //
    // fclose(logFile);
    // logFile = fopen(filePath, "a");
    // logFileDay = (logFile) ? t->tm_mday : -1;
}

/**
 * Print log
 *
 * @param type
 * @param showApplicationName
 * @param logMessage
 * @param ...
 */
void print_logs(LOG_TYPE type, bool showApplicationName, const char* logMessage, ...) {
    if (!(logLevel & type)) return;

    if (showApplicationName) {
        printf("%s[%s][%s] ", get_color_by_log_type(type), log_type_to_string(type), appName);
    } else {
        printf("%s[%s] ", get_color_by_log_type(type), log_type_to_string(type));
    }

    va_list args;
    va_start(args, logMessage);
    vprintf(logMessage, args);
    va_end(args);

    printf("%s", RESET_COLOR);
}

/**
 * Print log and file / function name
 *
 * @param type
 * @param filePath
 * @param functionName
 * @param logMessage
 * @param ...
 */
void print_logs_and_name(LOG_TYPE type, const char* filePath, const char* functionName, const char* logMessage, ...) {
    if (!(logLevel & type)) return;

    const char* fileName = strrchr(filePath, '/') ? strrchr(filePath, '/') + 1 : filePath;
//    printf("%s[%s][%s]", appName, "[%s:%s] ", get_color_by_log_type(type), log_type_to_string(type), fileName, functionName);
    printf("%s[%s][%s][%s] ", get_color_by_log_type(type), log_type_to_string(type), appName, fileName);

    va_list args;
    va_start(args, logMessage);
    vprintf(logMessage, args);
    va_end(args);

    printf("%s", RESET_COLOR);
    fflush(stdout);
}







/* Internal: print one console log line using a pre-built va_list (no filter check). */
void _print_msi_logs(LOG_TYPE type, const char* filePath, int codeLineNumber, const char* logMessage, va_list args) {
    const char* fileName = strrchr(filePath, '/') ? strrchr(filePath, '/') + 1 : filePath;
    printf("%s[%s][%s][%s-%d] ", get_color_by_log_type(type), log_type_to_string(type), appName, fileName, codeLineNumber);
    vprintf(logMessage, args);
    printf("%s", RESET_COLOR);
    fflush(stdout);
}

/* Internal: write one log line to file using a pre-built va_list (no filter check). */
static void _write_msi_logs_to_file(LOG_TYPE type, const char* filePath, int codeLineNumber, const char* logMessage, va_list args) {
    rotate_log_file_if_needed();
    if (!logFile) return;
    const char* fileName = strrchr(filePath, '/') ? strrchr(filePath, '/') + 1 : filePath;
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    fprintf(logFile, "%04d-%02d-%02d %02d:%02d:%02d [%s][%s][%s-%d] ",
            t->tm_year + 1900, t->tm_mon + 1, t->tm_mday,
            t->tm_hour, t->tm_min, t->tm_sec,
            log_type_to_string(type), appName, fileName, codeLineNumber);
    vfprintf(logFile, logMessage, args);
    fflush(logFile);
}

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
void force_print_msi_logs(LOG_TYPE type, const char* filePath, const int codeLineNumber, const char* logMessage, ...) {
    va_list args;
    va_start(args, logMessage);
    _print_msi_logs(type, filePath, codeLineNumber, logMessage, args);
    va_end(args);
}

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
void print_msi_logs(LOG_TYPE type, const char* filePath, const int codeLineNumber, const char* logMessage, ...) {
    va_list args;
    va_start(args, logMessage);
    va_list args_for_write;
    va_copy(args_for_write, args);

    if (logLevel & type) {
        _print_msi_logs(type, filePath, codeLineNumber, logMessage, args);
    }

    if (logFileLevel & type) {
        _write_msi_logs_to_file(type, filePath, codeLineNumber, logMessage, args_for_write);
    }

    va_end(args);
    va_end(args_for_write);
}


/**
 * Force write msi log to file only (no console output).
 * Ignores logFileLevel filter; ignored if log file is not open.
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
void force_write_msi_logs_to_file(LOG_TYPE type, const char* filePath, const int codeLineNumber, const char* logMessage, ...) {
    va_list args;
    va_start(args, logMessage);
    _write_msi_logs_to_file(type, filePath, codeLineNumber, logMessage, args);
    va_end(args);
}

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
void write_msi_logs_to_file(LOG_TYPE type, const char* filePath, const int codeLineNumber, const char* logMessage, ...) {
    if (!(logFileLevel & type)) return;
    va_list args;
    va_start(args, logMessage);
    _write_msi_logs_to_file(type, filePath, codeLineNumber, logMessage, args);
    va_end(args);
}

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
void force_print_msi_logs_force_write_file(LOG_TYPE type, const char* filePath, const int codeLineNumber, const char* logMessage, ...) {
    va_list args;
    va_start(args, logMessage);
    va_list args_for_write;
    va_copy(args_for_write, args);

    _print_msi_logs(type, filePath, codeLineNumber, logMessage, args);
    _write_msi_logs_to_file(type, filePath, codeLineNumber, logMessage, args_for_write);

    va_end(args);
    va_end(args_for_write);
}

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
void print_msi_logs_force_write_file(LOG_TYPE type, const char* filePath, const int codeLineNumber, const char* logMessage, ...) {
    va_list args;
    va_start(args, logMessage);
    va_list args_for_write;
    va_copy(args_for_write, args);

    if (logLevel & type) {
        _print_msi_logs(type, filePath, codeLineNumber, logMessage, args);
    }

    _write_msi_logs_to_file(type, filePath, codeLineNumber, logMessage, args_for_write);

    va_end(args);
    va_end(args_for_write);
}


/***********************************************************************************************/
/**                                     Log Cleanup Thread                                     **/
/***********************************************************************************************/

/**
 * Set the maximum total size (in MB) allowed for all log files in the log directory.
 * When the total exceeds this limit, the cleanup thread deletes the oldest log files
 * until the total is back under the limit.
 * Must be called before start_log_cleanup_thread().
 *
 * @param maxMb  Maximum total size in MB; 0 = no limit (cleanup thread does nothing)
 */
void set_logs_max_total_size_mb(uint32_t maxMb) {
    logMaxTotalBytes = (uint64_t) maxMb * 1024 * 1024;
}

/**
 * Set how often the log cleanup thread wakes up to check the log directory size.
 * Must be called before start_log_cleanup_thread().
 *
 * @param intervalSec  Check interval in seconds; 0 resets to the default (60 s)
 */
void set_logs_cleanup_interval_sec(uint32_t intervalSec) {
    logCleanupIntervalSec = (intervalSec > 0) ? intervalSec : 60;
}

/**
 * scandir() filter callback: accept only entries whose name ends with ".log".
 * Used by _log_cleanup_check() to list log files in logDirPath.
 *
 * @param e  Directory entry provided by scandir()
 *
 * @return  1: entry name ends with ".log" (include)
 *          0: otherwise (exclude)
 */
int _log_file_filter(const struct dirent *e) {
    const char *name = e->d_name;
    size_t len = strlen(name);
    return (int)(len > 4 && strcmp(name + len - 4, ".log") == 0);
}

/**
 * Scan logDirPath for all "*.log" files and delete the oldest ones until the total size is back under logMaxTotalBytes.
 * Files are sorted alphabetically via alphasort(); because filenames follow the
 * pattern "{appName}_YYYY-MM-DD.log", this order equals chronological order.
 * No-op if logMaxTotalBytes == 0 (no limit) or logDirPath is empty.
 */
void _log_cleanup_check(void) {
    if (logMaxTotalBytes == 0 || logDirPath[0] == '\0') return;

    struct dirent **entries;
    int n = scandir(logDirPath, &entries, _log_file_filter, NULL);
    if (n < 0) return;

    /* calculate total size of all .log files */
    uint64_t totalBytes = 0;
    char path[1024];
    struct stat st;
    for (int i = 0; i < n; i++) {
        snprintf(path, sizeof(path), "%s/%s", logDirPath, entries[i]->d_name);
        if (stat(path, &st) == 0)
            totalBytes += (uint64_t) st.st_size;
    }

    print_msi_logs(LL_DEBUG, __FILE__, __LINE__, "[log cleanup] total=%.2f MB / limit=%llu MB (%d files)\n",
                   (double) totalBytes / 1024.0 / 1024.0,
                   (unsigned long long)(logMaxTotalBytes / 1024 / 1024),
                   n);

    /* delete oldest files until total is under the limit */
    for (int i = 0; i < n && totalBytes > logMaxTotalBytes; i++) {
        snprintf(path, sizeof(path), "%s/%s", logDirPath, entries[i]->d_name);
        if (stat(path, &st) == 0) {
            uint64_t fileSize = (uint64_t) st.st_size;
            if (remove(path) == 0) {
                totalBytes -= fileSize;
                print_msi_logs(LL_INFO, __FILE__, __LINE__,
                               "[log cleanup] deleted %s (freed %llu bytes, total=%llu MB / limit=%llu MB)\n",
                               entries[i]->d_name,
                               (unsigned long long) fileSize,
                               (unsigned long long)(totalBytes   / 1024 / 1024),
                               (unsigned long long)(logMaxTotalBytes / 1024 / 1024));
            }
        }
    }

    for (int i = 0; i < n; i++) free(entries[i]);
    free(entries);
}

/**
 * Log cleanup thread body.
 * Sleeps for logCleanupIntervalSec seconds between each check using
 * pthread_cond_timedwait(), which also allows stop_log_cleanup_thread()
 * to wake the thread immediately without waiting for the full interval.
 * Calls _log_cleanup_check() on each wake-up as long as logCleanupRunning == 1.
 */
void *_log_cleanup_thread() {
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "*****************************************************\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "**********      MSI Log Cleanup Thread     **********\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "*****************************************************\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "[log cleanup] Log cleanup thread starting (limit=%u MB, interval=%u sec)...\n",
                                                                                     (unsigned)(logMaxTotalBytes / 1024 / 1024), logCleanupIntervalSec);

    while (logCleanupRunning) {
        print_msi_logs(LL_DEBUG, __FILE__, __LINE__, "[log cleanup] thread loop running...\n");

        _log_cleanup_check();

        struct timespec ts;
        clock_gettime(CLOCK_REALTIME, &ts);
        ts.tv_sec += (time_t) logCleanupIntervalSec;

        pthread_mutex_lock(&logCleanupMutex);
        pthread_cond_timedwait(&logCleanupCond, &logCleanupMutex, &ts);
        pthread_mutex_unlock(&logCleanupMutex);
    }

    print_msi_logs(LL_INFO, __FILE__, __LINE__, "Log cleanup thread exited.\n");
    pthread_exit(NULL);
}

/**
 * Start the background log cleanup thread.
 * The thread wakes every 60 seconds and deletes the oldest .log files in the
 * log directory when the total size exceeds the limit set by set_logs_max_total_size_mb().
 * No-op if the thread is already running.
 *
 * @return  0: success
 *         -1: pthread_create failed
 */
int start_log_cleanup_thread(void) {
    if (logCleanupRunning) return 0;
    logCleanupRunning = 1;
    if (pthread_create(&logCleanupThread, NULL, _log_cleanup_thread, NULL) != 0) {
        logCleanupRunning = 0;
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "[log cleanup] pthread_create failed !!!\n");
        return -1;
    }
    return 0;
}

/**
 * Stop the background log cleanup thread and wait for it to exit.
 * No-op if the thread is not running.
 */
void stop_log_cleanup_thread(void) {
    if (!logCleanupRunning) return;
    logCleanupRunning = 0;
    pthread_mutex_lock(&logCleanupMutex);
    pthread_cond_signal(&logCleanupCond);  /* wake thread immediately so it can exit */
    pthread_mutex_unlock(&logCleanupMutex);
    pthread_join(logCleanupThread, NULL);
}

