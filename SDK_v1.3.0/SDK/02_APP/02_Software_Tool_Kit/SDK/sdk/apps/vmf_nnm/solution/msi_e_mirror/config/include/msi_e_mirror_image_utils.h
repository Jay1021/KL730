//
// Created by meimei on 2026/5/5.
//

#ifndef SDK_MSI_E_MIRROR_IMAGE_UTILS_H
#define SDK_MSI_E_MIRROR_IMAGE_UTILS_H

#include "../../../msi_common/image/include/image_utils.h"


#define MSI_E_MIRROR_IMAGE_NUM          2
#define MSI_E_MIRROR_IMAGE_SEARCH_STR_LEN  256


/***********************************************************************************************/
/**                                          Config Keys                                      **/
/***********************************************************************************************/
#define MSI_E_MIRROR_IMAGE_CONFIG_KEY_IMAGE_DIR     "icon:icon_dir"

#define MSI_E_MIRROR_IMAGE_CONFIG_RECORD_ENABLE_ROOT_KEY    "record_enable"
#define MSI_E_MIRROR_IMAGE_CONFIG_RECORD_DISABLE_ROOT_KEY   "record_disable"

#define MSI_E_MIRROR_IMAGE_CONFIG_KEY_NAME          "name"
#define MSI_E_MIRROR_IMAGE_CONFIG_KEY_WIDTH         "width"
#define MSI_E_MIRROR_IMAGE_CONFIG_KEY_HEIGHT        "height"
#define MSI_E_MIRROR_IMAGE_CONFIG_KEY_X             "x"
#define MSI_E_MIRROR_IMAGE_CONFIG_KEY_Y             "y"


/***********************************************************************************************/
/**                                           Defaults                                        **/
/***********************************************************************************************/
#define MSI_E_MIRROR_IMAGE_CONFIG_DEFAULT_WIDTH     0
#define MSI_E_MIRROR_IMAGE_CONFIG_DEFAULT_HEIGHT    0
#define MSI_E_MIRROR_IMAGE_CONFIG_DEFAULT_X         0
#define MSI_E_MIRROR_IMAGE_CONFIG_DEFAULT_Y         0


/****************************************************/
/**             MSI E Mirror Image Type            **/
/****************************************************/
typedef enum {
    MSI_E_MIRROR_IMAGE_TYPE_RECORD_ENABLE  = 0,
    MSI_E_MIRROR_IMAGE_TYPE_RECORD_DISABLE = 1,
} MSI_E_MIRROR_IMAGE_TYPE_E;

/**
 * Convert MSI_E_MIRROR_IMAGE_TYPE_E to a human-readable string.
 *
 * @param type  Image type enum value.
 * @return      String representation, or "UNKNOWN" if out of range.
 */
const char *msi_e_mirror_image_type_to_string(MSI_E_MIRROR_IMAGE_TYPE_E type);


/****************************************************/
/**          MSI E Mirror Image Information        **/
/****************************************************/
typedef struct {
    MSI_E_MIRROR_IMAGE_TYPE_E type;
    IMAGE_CONFIG_INFO_T       image;
} MSI_E_MIRROR_IMAGE_CONFIG_INFO_T;


/**
 * Load the ini config dictionary from the given path.
 *
 * @param path  Path to the ini config file.
 * @return      0 on success, -1 on failure.
 */
int set_msi_e_mirror_image_config_dictionary(char *path);

/**
 * Load all MSI E Mirror image configs from the dictionary.
 *
 * @param imageConfig  Output array of size MSI_E_MIRROR_IMAGE_NUM.
 */
void load_msi_e_mirror_image_config(MSI_E_MIRROR_IMAGE_CONFIG_INFO_T imageConfig[]);

/**
 * Release image buffers allocated during load.
 *
 * @param imageConfig  Array of size MSI_E_MIRROR_IMAGE_NUM.
 */
void release_msi_e_mirror_image_config(MSI_E_MIRROR_IMAGE_CONFIG_INFO_T imageConfig[]);


#endif //SDK_MSI_E_MIRROR_IMAGE_UTILS_H