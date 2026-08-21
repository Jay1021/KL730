//
// Created by meimei on 2026/4/10.
//

#include <string.h>
#include <sys/stat.h>

#include "include/shutdown_icon_utils.h"

#include "../../msi_common/log/include/log.h"
#include "../../msi_common/include/bgra8888_utils.h"

#include "../../../../../vtcs_root_leipzig/include/iniparser/iniparser.h"
#include "../../../../../vtcs_root_leipzig/include/util/mem_broker.h"


/****************************************************/
/**         Shutdown Icon Config 初始值            **/
/****************************************************/
static SHUTDOWN_ICON_CONFIG_INFO_T initShutdownIconConfig[SHUTDOWN_ICON_TYPE_NUM] = {
        {SHUTDOWN_ICON_TYPE_SHUTDOWN_ANIMATION_01, "shutdown_animation_01", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},
        {SHUTDOWN_ICON_TYPE_SHUTDOWN_ANIMATION_02, "shutdown_animation_02", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},
        {SHUTDOWN_ICON_TYPE_SHUTDOWN_ANIMATION_03, "shutdown_animation_03", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},
        {SHUTDOWN_ICON_TYPE_SHUTDOWN_ANIMATION_04, "shutdown_animation_04", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},
        {SHUTDOWN_ICON_TYPE_SHUTDOWN_ANIMATION_05, "shutdown_animation_05", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},
        {SHUTDOWN_ICON_TYPE_SHUTDOWN_ANIMATION_06, "shutdown_animation_06", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},
        {SHUTDOWN_ICON_TYPE_SHUTDOWN_ANIMATION_07, "shutdown_animation_07", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},
        {SHUTDOWN_ICON_TYPE_SHUTDOWN_ANIMATION_08, "shutdown_animation_08", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},
        {SHUTDOWN_ICON_TYPE_SHUTDOWN_ANIMATION_09, "shutdown_animation_09", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},
        {SHUTDOWN_ICON_TYPE_SHUTDOWN_ANIMATION_10, "shutdown_animation_10", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},
        {SHUTDOWN_ICON_TYPE_SHUTDOWN_ANIMATION_11, "shutdown_animation_11", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},
        {SHUTDOWN_ICON_TYPE_SHUTDOWN_ANIMATION_12, "shutdown_animation_12", {ICON_FORMAT_BGRA8888, NULL, NULL, 0, 0, 0, 0}},
};

static const char *SHUTDOWN_ICON_TYPE_STR[] = {
        "NONE",
        "SHUTDOWN_ANIMATION_01",
        "SHUTDOWN_ANIMATION_02",
        "SHUTDOWN_ANIMATION_03",
        "SHUTDOWN_ANIMATION_04",
        "SHUTDOWN_ANIMATION_05",
        "SHUTDOWN_ANIMATION_06",
        "SHUTDOWN_ANIMATION_07",
        "SHUTDOWN_ANIMATION_08",
        "SHUTDOWN_ANIMATION_09",
        "SHUTDOWN_ANIMATION_10",
        "SHUTDOWN_ANIMATION_11",
        "SHUTDOWN_ANIMATION_12",
};


/**
 * Shutdown icon type to string
 *
 * @param type
 *
 * @return [const char*]
 */
const char *shutdown_icon_type_to_string(SHUTDOWN_ICON_TYPE_E type) {
    if (type <= SHUTDOWN_ICON_TYPE_SHUTDOWN_ANIMATION_12)
        return SHUTDOWN_ICON_TYPE_STR[type];
    return "UNKNOWN_SHUTDOWN_ICON_TYPE";
}


/**
 * Load shutdown icon config
 *
 * @param configPath   INI 設定檔路徑
 * @param iconConfig   輸出：icon config 陣列（大小 SHUTDOWN_ICON_TYPE_NUM）
 * @param verbose      是否印詳細 log
 */
void load_shutdown_icon(char *configPath,
                        SHUTDOWN_ICON_CONFIG_INFO_T iconConfig[],
                        int verbose) {
    if (verbose) {
        print_logs(LL_INFO, true, "\n");
        print_logs(LL_INFO, true, "=====>       Load Shutdown Icon        <=====\n");
        print_logs(LL_INFO, true, "Config path: %s\n", configPath ? configPath : "(null)");
    }

    struct stat info;
    dictionary *ini = NULL;
    char searchStr[SEARCH_STRING_LENGTH_SDI] = {0};

    if (configPath == NULL) {
        print_logs(LL_ERROR, true, "configPath is NULL !!!\n");
        goto RETURN;
    }

    if (stat(configPath, &info) != 0) {
        print_logs(LL_ERROR, true, "Configuration (%s) does not exist !!!\n", configPath);
        goto RETURN;
    }

    if (!(info.st_mode & S_IFREG)) {
        print_logs(LL_ERROR, true, "Configuration (%s) is not a file !!!\n", configPath);
        goto RETURN;
    }

    ini = iniparser_load(configPath);
    if (ini == NULL) {
        print_logs(LL_ERROR, true, "iniparser_load failed !!!\n");
        goto RETURN;
    }

    /** 取得 icon 目錄 **/
    const char *iconDir = iniparser_getstring(ini, "shutdown_icon:icon_dir", NULL);
    if (iconDir == NULL) {
        print_logs(LL_ERROR, true, "shutdown_icon:icon_dir is NULL !!!\n");
        goto RETURN;
    }
    print_logs(LL_INFO, true, "Icon directory: %s\n", iconDir);

    /** 逐一讀取每個 icon 的設定 **/
    for (int i = 0; i < SHUTDOWN_ICON_TYPE_NUM; ++i) {
        /** icon file name **/
        snprintf(searchStr, SEARCH_STRING_LENGTH_SDI, "%s:name", initShutdownIconConfig[i].configTag);
        const char *tmp = iniparser_getstring(ini, searchStr, NULL);
        if (tmp == NULL) continue;

        char *iconPath = (char *) malloc(strlen(iconDir) + strlen(tmp) + 1);
        if (iconPath == NULL) continue;
        strcpy(iconPath, iconDir);
        strcat(iconPath, tmp);
        initShutdownIconConfig[i].icon.filePath = iconPath;

        /** width **/
        snprintf(searchStr, SEARCH_STRING_LENGTH_SDI, "%s:width", initShutdownIconConfig[i].configTag);
        initShutdownIconConfig[i].icon.width = iniparser_getint(ini, searchStr, 0);

        /** height **/
        snprintf(searchStr, SEARCH_STRING_LENGTH_SDI, "%s:height", initShutdownIconConfig[i].configTag);
        initShutdownIconConfig[i].icon.height = iniparser_getint(ini, searchStr, 0);

        /** x **/
        snprintf(searchStr, SEARCH_STRING_LENGTH_SDI, "%s:x", initShutdownIconConfig[i].configTag);
        initShutdownIconConfig[i].icon.x = iniparser_getint(ini, searchStr, 0);

        /** y **/
        snprintf(searchStr, SEARCH_STRING_LENGTH_SDI, "%s:y", initShutdownIconConfig[i].configTag);
        initShutdownIconConfig[i].icon.y = iniparser_getint(ini, searchStr, 0);

        /** 載入 BGRA8888 icon **/
        initShutdownIconConfig[i].icon.buffer = load_bgra8888_image(
                initShutdownIconConfig[i].icon.filePath,
                initShutdownIconConfig[i].icon.width,
                initShutdownIconConfig[i].icon.height,
                false);
    }

    /** 印出讀取結果 **/
    if (verbose) {
        for (int i = 0; i < SHUTDOWN_ICON_TYPE_NUM; ++i) {
            print_logs(LL_INFO, true, "\n");
            print_logs(LL_INFO, true, "(%d) [%s]\n", i, shutdown_icon_type_to_string(initShutdownIconConfig[i].type));
            print_logs(LL_INFO, true, "  Config tag  : %s\n",   initShutdownIconConfig[i].configTag);
            print_logs(LL_INFO, true, "  Icon path   : %s\n",   initShutdownIconConfig[i].icon.filePath);
            print_logs(LL_INFO, true, "  Size        : %d x %d\n", initShutdownIconConfig[i].icon.width,
                                                                    initShutdownIconConfig[i].icon.height);
            print_logs(LL_INFO, true, "  Location    : x=%d, y=%d\n", initShutdownIconConfig[i].icon.x,
                                                                       initShutdownIconConfig[i].icon.y);
            print_logs(LL_INFO, true, "  Buffer addr : %p\n",  initShutdownIconConfig[i].icon.buffer);
        }
    }

    RETURN:
    if (ini) iniparser_freedict(ini);
    memcpy(iconConfig, initShutdownIconConfig,
           sizeof(SHUTDOWN_ICON_CONFIG_INFO_T) * SHUTDOWN_ICON_TYPE_NUM);
    if (verbose)
        print_logs(LL_INFO, true, "=============================================\n");
}


/**
 * Get shutdown icon by type
 *
 * @param iconConfig   icon config 陣列
 * @param type         要查詢的 icon type
 *
 * @return [SHUTDOWN_ICON_CONFIG_INFO_T*]
 */
SHUTDOWN_ICON_CONFIG_INFO_T *get_shutdown_icon(SHUTDOWN_ICON_CONFIG_INFO_T iconConfig[],
                                               SHUTDOWN_ICON_TYPE_E type) {
    for (int i = 0; i < SHUTDOWN_ICON_TYPE_NUM; ++i) {
        if (iconConfig[i].type == type)
            return &iconConfig[i];
    }
    return NULL;
}


/**
 * Release shutdown icon utils（釋放 buffer 記憶體）
 *
 * @param iconConfig   icon config 陣列
 */
void release_shutdown_icon_utils(SHUTDOWN_ICON_CONFIG_INFO_T iconConfig[]) {
    for (int i = 0; i < SHUTDOWN_ICON_TYPE_NUM; ++i) {
        if (iconConfig[i].icon.buffer) {
            MemBroker_FreeMemory(iconConfig[i].icon.buffer);
            iconConfig[i].icon.buffer = NULL;
        }
        if (iconConfig[i].icon.filePath) {
            free(iconConfig[i].icon.filePath);
            iconConfig[i].icon.filePath = NULL;
        }
    }
}