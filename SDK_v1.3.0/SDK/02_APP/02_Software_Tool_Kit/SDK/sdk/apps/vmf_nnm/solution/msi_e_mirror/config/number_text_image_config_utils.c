//
// Created by meimei on 2026/1/9.
//

#include <string.h>
#include <sys/stat.h>

#include "include/number_text_image_config_utils.h"

#include "../../msi_common/log/include/log.h"
#include "../../msi_common/include/bgra8888_utils.h"

#include "../../../../../vtcs_root_leipzig/include/iniparser/iniparser.h"
#include "../../../../../vtcs_root_leipzig/include/util/mem_broker.h"


/****************************************************/
/**         Number Text Image Type [String]        **/
/****************************************************/
const char* NUMBER_TEXT_IMAGE_TYPE_STRING[] = {
        "0",
        "1",
        "2",
        "3",
        "4",
        "5",
        "6",
        "7",
        "8",
        "9",
        "DOT"
};

/**
 * Number text image type to string
 *
 * @param type
 *
 * @return [const char*]
 */
const char* number_text_image_type_to_string(NUMBER_TEXT_IMAGE_TYPE type) {
    if (type >= sizeof(NUMBER_TEXT_IMAGE_TYPE_STRING) / sizeof(char*)) {
        return "UNKNOWN_NUMBER_TEXT_IMAGE_TYPE";
    }
    return NUMBER_TEXT_IMAGE_TYPE_STRING[type];
}


static char* configPath = NULL;
static dictionary* configDictionary = NULL;
static char searchStr[SEARCH_STRING_LENGTH] = {0};
static const char* tmp = NULL;

/**
 * Set number text image config dictionary
 *
 * @param path
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_number_text_image_config_dictionary(char* path) {
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "=====>   Set Number Text Image Config Dictionary   <=====\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "Config path: %s\n", path);
    int ret = -1;

    if (path == NULL) {
        print_logs_and_name(LL_ERROR, __FILE__, __FUNCTION__, "Config path is NULL !!!\n");
        goto RETURN;
    }

    struct stat info;
    if (stat(path, &info) != 0) {
        print_logs_and_name(LL_ERROR, __FILE__, __FUNCTION__, "Config is not exist !!!\n");
        goto RETURN;
    }
    if (!(info.st_mode & S_IFREG)) {
        print_logs_and_name(LL_ERROR, __FILE__, __FUNCTION__, "Config is not a file !!!\n");
        goto RETURN;
    }

    configPath = strdup(path);
    configDictionary = iniparser_load(configPath);
    ret = 0;
    print_logs_and_name(LL_SUCCESS, __FILE__, __FUNCTION__,  "Set number text image config dictionary succeeded.\n");

    RETURN:
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "=========================================================\n");
    return ret;
}

/**
 * Get warning area icon path
 *
 * @return [char*]
 */
char* get_number_text_image_dir_by_config() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s", NUMBER_TEXT_IMAGE_CONFIG_KEY_IMAGE_DIR);
    tmp = iniparser_getstring(configDictionary, searchStr, NULL);
    return tmp ? strdup(tmp) : NULL;
}

/**
 * Get number text image name by config
 *
 * @param rootKey
 *
 * @return [int]
 */
char* get_number_text_image_name_by_config(char* rootKey) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", rootKey, NUMBER_TEXT_IMAGE_CONFIG_KEY_NAME);
    tmp = iniparser_getstring(configDictionary, searchStr, NULL);
    return tmp ? strdup(tmp) : NULL;
}

/**
 * Get number text image width by config
 *
 * @param rootKey
 *
 * @return [int]
 */
int get_number_text_image_width_by_config(char* rootKey) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", rootKey, NUMBER_TEXT_IMAGE_CONFIG_KEY_WIDTH);
    return iniparser_getint(configDictionary, searchStr, NUMBER_TEXT_IMAGE_CONFIG_DEFAULT_WIDTH);
}

/**
 * Get number text image height by config
 *
 * @param rootKey
 *
 * @return [int]
 */
int get_number_text_image_height_by_config(char* rootKey) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", rootKey, NUMBER_TEXT_IMAGE_CONFIG_KEY_HEIGHT);
    return iniparser_getint(configDictionary, searchStr, NUMBER_TEXT_IMAGE_CONFIG_DEFAULT_HEIGHT);
}

/**
 * Load number text image config
 *
 * @param numberTextImageConfig
 */
void load_number_text_image_config(NUMBER_TEXT_IMAGE_CONFIG_INFO_T numberTextImageConfig[]) {
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "=====>          Load Number Text Image          <=====\n");

    /** Icon Path **/
    char* iconDir = get_number_text_image_dir_by_config();
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "Icon dir: %s\n", iconDir);

    char* rootKeyList[] = {
            NUMBER_TEXT_IMAGE_CONFIG_0_ROOT_KEY,
            NUMBER_TEXT_IMAGE_CONFIG_1_ROOT_KEY,
            NUMBER_TEXT_IMAGE_CONFIG_2_ROOT_KEY,
            NUMBER_TEXT_IMAGE_CONFIG_3_ROOT_KEY,
            NUMBER_TEXT_IMAGE_CONFIG_4_ROOT_KEY,
            NUMBER_TEXT_IMAGE_CONFIG_5_ROOT_KEY,
            NUMBER_TEXT_IMAGE_CONFIG_6_ROOT_KEY,
            NUMBER_TEXT_IMAGE_CONFIG_7_ROOT_KEY,
            NUMBER_TEXT_IMAGE_CONFIG_8_ROOT_KEY,
            NUMBER_TEXT_IMAGE_CONFIG_9_ROOT_KEY,
            NUMBER_TEXT_IMAGE_CONFIG_DOT_ROOT_KEY
    };
    NUMBER_TEXT_IMAGE_TYPE numberTextImageTypeList[] = {
            NUMBER_TEXT_IMAGE_TYPE_0,
            NUMBER_TEXT_IMAGE_TYPE_1,
            NUMBER_TEXT_IMAGE_TYPE_2,
            NUMBER_TEXT_IMAGE_TYPE_3,
            NUMBER_TEXT_IMAGE_TYPE_4,
            NUMBER_TEXT_IMAGE_TYPE_5,
            NUMBER_TEXT_IMAGE_TYPE_6,
            NUMBER_TEXT_IMAGE_TYPE_7,
            NUMBER_TEXT_IMAGE_TYPE_8,
            NUMBER_TEXT_IMAGE_TYPE_9,
            NUMBER_TEXT_IMAGE_TYPE_DOT,
    };

    for (int index = 0; index < NUMBER_TEXT_IMAGE_NUM; ++index) {
        numberTextImageConfig[index].type = numberTextImageTypeList[index];

        char* imageName = get_number_text_image_name_by_config(rootKeyList[index]);
        numberTextImageConfig[index].icon.filePath = malloc(strlen(iconDir) + strlen(imageName) + 1);
        strcpy(numberTextImageConfig[index].icon.filePath, iconDir);
        strcat(numberTextImageConfig[index].icon.filePath, imageName);
        free(imageName);
        numberTextImageConfig[index].icon.width = get_number_text_image_width_by_config(rootKeyList[index]);
        numberTextImageConfig[index].icon.height = get_number_text_image_height_by_config(rootKeyList[index]);
        numberTextImageConfig[index].icon.formatType = ICON_FORMAT_BGRA8888;
        numberTextImageConfig[index].icon.buffer = load_bgra8888_image(numberTextImageConfig[index].icon.filePath,
                                                                       numberTextImageConfig[index].icon.width,
                                                                       numberTextImageConfig[index].icon.height,
                                                                       0);
    }

    free(iconDir);

    /** Print **/
    for (int index = 0; index < NUMBER_TEXT_IMAGE_NUM; ++index) {
        print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__,
                            "[%s] size (width x height): %d x %d, buffer: %p\n",
                            number_text_image_type_to_string(numberTextImageConfig[index].type),
                            numberTextImageConfig[index].icon.width,
                            numberTextImageConfig[index].icon.height,
                            numberTextImageConfig[index].icon.buffer);
    }
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "======================================================\n");
}

/**
 * Release number text image config
 *
 * @param numberTextImageConfig
 */
void release_number_text_image_config(NUMBER_TEXT_IMAGE_CONFIG_INFO_T numberTextImageConfig[]) {
    for (int index = 0; index < NUMBER_TEXT_IMAGE_NUM; ++index) {
        // release icon buffer
        MemBroker_FreeMemory(numberTextImageConfig[index].icon.buffer);
    }
}