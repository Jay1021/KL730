//
// Created by meimei on 2026/5/5.
//

#include <string.h>
#include <sys/stat.h>

#include "include/msi_e_mirror_image_utils.h"

#include "../../msi_common/log/include/log.h"

#include "../../../../../vtcs_root_leipzig/include/iniparser/iniparser.h"
#include "../../../../../vtcs_root_leipzig/include/util/mem_broker.h"


/****************************************************/
/**         MSI E Mirror Image Type [String]       **/
/****************************************************/
static const char *MSI_E_MIRROR_IMAGE_TYPE_STRING[] = {
        "RECORD_ENABLE",
        "RECORD_DISABLE",
};

/**
 * Convert MSI_E_MIRROR_IMAGE_TYPE_E to a human-readable string.
 *
 * @param type  Image type enum value.
 * @return      String representation, or "UNKNOWN" if out of range.
 */
const char *msi_e_mirror_image_type_to_string(MSI_E_MIRROR_IMAGE_TYPE_E type) {
    if (type >= sizeof(MSI_E_MIRROR_IMAGE_TYPE_STRING) / sizeof(char *))
        return "UNKNOWN";
    return MSI_E_MIRROR_IMAGE_TYPE_STRING[type];
}


static char        *_configPath       = NULL;
static dictionary  *_configDictionary = NULL;
static char         _searchStr[MSI_E_MIRROR_IMAGE_SEARCH_STR_LEN] = {0};


/**
 * Load the ini config dictionary from the given path.
 *
 * @param path  Path to the ini config file.
 * @return      0 on success, -1 on failure.
 */
int set_msi_e_mirror_image_config_dictionary(char *path) {
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "=====>   Set MSI E Mirror Image Config Dictionary   <=====\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "Config path: %s\n", path);
    int ret = -1;

    if (path == NULL) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Config path is NULL\n");
        goto RETURN;
    }

    struct stat info;
    if (stat(path, &info) != 0) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Config file does not exist\n");
        goto RETURN;
    }
    if (!(info.st_mode & S_IFREG)) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Config path is not a regular file\n");
        goto RETURN;
    }

    _configPath       = strdup(path);
    _configDictionary = iniparser_load(_configPath);
    ret = 0;
    print_msi_logs(LL_SUCCESS, __FILE__, __LINE__, "Set MSI E Mirror image config dictionary succeeded\n");

    RETURN:
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "=========================================================\n");
    return ret;
}


/**
 * Read the image directory path from the config dictionary.
 *
 * @return  Heap-allocated directory string (caller must free), or NULL if not found.
 */
static char *get_image_dir() {
    snprintf(_searchStr, sizeof(_searchStr), "%s", MSI_E_MIRROR_IMAGE_CONFIG_KEY_IMAGE_DIR);
    const char *tmp = iniparser_getstring(_configDictionary, _searchStr, NULL);
    return tmp ? strdup(tmp) : NULL;
}

/**
 * Read the image file name for the given root key.
 *
 * @param rootKey  Section name in the ini file (e.g. "record_enable").
 * @return         Heap-allocated name string (caller must free), or NULL if not found.
 */
static char *get_image_name(const char *rootKey) {
    snprintf(_searchStr, sizeof(_searchStr), "%s:%s", rootKey, MSI_E_MIRROR_IMAGE_CONFIG_KEY_NAME);
    const char *tmp = iniparser_getstring(_configDictionary, _searchStr, NULL);
    return tmp ? strdup(tmp) : NULL;
}

/**
 * Read the image width for the given root key.
 *
 * @param rootKey  Section name in the ini file.
 * @return         Width in pixels, or MSI_E_MIRROR_IMAGE_CONFIG_DEFAULT_WIDTH if not found.
 */
static int get_image_width(const char *rootKey) {
    snprintf(_searchStr, sizeof(_searchStr), "%s:%s", rootKey, MSI_E_MIRROR_IMAGE_CONFIG_KEY_WIDTH);
    return iniparser_getint(_configDictionary, _searchStr, MSI_E_MIRROR_IMAGE_CONFIG_DEFAULT_WIDTH);
}

/**
 * Read the image height for the given root key.
 *
 * @param rootKey  Section name in the ini file.
 * @return         Height in pixels, or MSI_E_MIRROR_IMAGE_CONFIG_DEFAULT_HEIGHT if not found.
 */
static int get_image_height(const char *rootKey) {
    snprintf(_searchStr, sizeof(_searchStr), "%s:%s", rootKey, MSI_E_MIRROR_IMAGE_CONFIG_KEY_HEIGHT);
    return iniparser_getint(_configDictionary, _searchStr, MSI_E_MIRROR_IMAGE_CONFIG_DEFAULT_HEIGHT);
}

/**
 * Read the image X position for the given root key.
 *
 * @param rootKey  Section name in the ini file.
 * @return         X position in pixels, or MSI_E_MIRROR_IMAGE_CONFIG_DEFAULT_X if not found.
 */
static int get_image_x(const char *rootKey) {
    snprintf(_searchStr, sizeof(_searchStr), "%s:%s", rootKey, MSI_E_MIRROR_IMAGE_CONFIG_KEY_X);
    return iniparser_getint(_configDictionary, _searchStr, MSI_E_MIRROR_IMAGE_CONFIG_DEFAULT_X);
}

/**
 * Read the image Y position for the given root key.
 *
 * @param rootKey  Section name in the ini file.
 * @return         Y position in pixels, or MSI_E_MIRROR_IMAGE_CONFIG_DEFAULT_Y if not found.
 */
static int get_image_y(const char *rootKey) {
    snprintf(_searchStr, sizeof(_searchStr), "%s:%s", rootKey, MSI_E_MIRROR_IMAGE_CONFIG_KEY_Y);
    return iniparser_getint(_configDictionary, _searchStr, MSI_E_MIRROR_IMAGE_CONFIG_DEFAULT_Y);
}


/**
 * Load all MSI E Mirror image configs from the dictionary.
 *
 * @param imageConfig  Output array of size MSI_E_MIRROR_IMAGE_NUM.
 */
void load_msi_e_mirror_image_config(MSI_E_MIRROR_IMAGE_CONFIG_INFO_T imageConfig[]) {
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "\n");
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "=====>       Load MSI E Mirror Image Config       <=====\n");

    static const char *ROOT_KEY_LIST[MSI_E_MIRROR_IMAGE_NUM] = {
            MSI_E_MIRROR_IMAGE_CONFIG_RECORD_ENABLE_ROOT_KEY,
            MSI_E_MIRROR_IMAGE_CONFIG_RECORD_DISABLE_ROOT_KEY,
    };
    static const MSI_E_MIRROR_IMAGE_TYPE_E TYPE_LIST[MSI_E_MIRROR_IMAGE_NUM] = {
            MSI_E_MIRROR_IMAGE_TYPE_RECORD_ENABLE,
            MSI_E_MIRROR_IMAGE_TYPE_RECORD_DISABLE,
    };

    char *iconDir = get_image_dir();
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "Icon dir: %s\n", iconDir);

    for (int i = 0; i < MSI_E_MIRROR_IMAGE_NUM; i++) {
        imageConfig[i].type = TYPE_LIST[i];

        char *imageName = get_image_name(ROOT_KEY_LIST[i]);
        imageConfig[i].image.filePath = malloc(strlen(iconDir) + strlen(imageName) + 1);
        strcpy(imageConfig[i].image.filePath, iconDir);
        strcat(imageConfig[i].image.filePath, imageName);

        // load image
        load_image(&imageConfig[i].image,
                   imageConfig[i].image.filePath,
                   get_image_width(ROOT_KEY_LIST[i]),
                   get_image_height(ROOT_KEY_LIST[i]),
                   get_image_x(ROOT_KEY_LIST[i]),
                   get_image_y(ROOT_KEY_LIST[i]));
        free(imageName);
    }

    free(iconDir);

    for (int i = 0; i < MSI_E_MIRROR_IMAGE_NUM; i++) {
        print_msi_logs(LL_INFO, __FILE__, __LINE__, "[%s]\n",                               msi_e_mirror_image_type_to_string(imageConfig[i].type));
        print_msi_logs(LL_INFO, __FILE__, __LINE__, "  File path  : %s\n",                  imageConfig[i].image.filePath);
        print_msi_logs(LL_INFO, __FILE__, __LINE__, "  Format     : %s\n",                  image_format_type_to_string(imageConfig[i].image.formatType));
        print_msi_logs(LL_INFO, __FILE__, __LINE__, "  Size       : width=%d, height=%d\n", imageConfig[i].image.width, imageConfig[i].image.height);
        print_msi_logs(LL_INFO, __FILE__, __LINE__, "  Location   : x=%d, y=%d\n",          imageConfig[i].image.x, imageConfig[i].image.y);
        print_msi_logs(LL_INFO, __FILE__, __LINE__, "  Buffer addr: %p\n",                  imageConfig[i].image.buffer);
    }
    print_msi_logs(LL_INFO, __FILE__, __LINE__, "======================================================\n");
}

/**
 * Release image buffers allocated during load.
 *
 * @param imageConfig  Array of size MSI_E_MIRROR_IMAGE_NUM.
 */
void release_msi_e_mirror_image_config(MSI_E_MIRROR_IMAGE_CONFIG_INFO_T imageConfig[]) {
    for (int i = 0; i < MSI_E_MIRROR_IMAGE_NUM; i++) {
        MemBroker_FreeMemory(imageConfig[i].image.buffer);
    }
}