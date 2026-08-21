//
// Created by meimei on 2025/12/30.
//

#ifndef SDK__CONFIG_UTILS_H
#define SDK__CONFIG_UTILS_H

#define SEARCH_STRING_LENGTH                            256


/***********************************************************************************************/
/**                                             Key                                           **/
/***********************************************************************************************/
#define CONFIG_ROOT_KEY                                 "config"
#define CONFIG_KEY_MSI_E_MIRROR_CONFIG_PATH             "msi_e_mirror_config_path"
#define CONFIG_KEY_MSI_E_MIRROR_IMAGE_CONFIG_PATH       "msi_e_mirror_image_config_path"
#define CONFIG_KEY_SENSOR_CONFIG_PATH                   "sensor_config_path"
#define CONFIG_KEY_MODEL_CONFIG_PATH                    "model_config_path"
#define CONFIG_KEY_VOC_CONFIG_PATH                      "voc_config_path"
#define CONFIG_KEY_WARNING_AREA_CONFIG_PATH             "warning_area_config_path"
#define CONFIG_KEY_WARNING_ICON_CONFIG_PATH             "warning_icon_config_path"
#define CONFIG_KEY_SETTINGS_ICON_CONFIG_PATH            "settings_icon_config_path"
#define CONFIG_KEY_NUMBER_TEXT_IMAGE_CONFIG_PATH        "number_text_image_config_path"
#define CONFIG_KEY_SCREEN_AUTO_DIMMING_CONFIG_PATH      "screen_auto_dimming_config_path"
#define CONFIG_KEY_SHUTDOWN_ICON_CONFIG_PATH            "shutdown_icon_config_path"


/**
 * Set config dictionary
 *
 * @param path
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_config_dictionary(char* path);

/**
 * Get msi e mirror config path
 *
 * @return [char*]
 */
char* get_msi_e_mirror_config_path();

/**
 * Get msi e mirror image config path
 *
 * @return [char*]
 */
char* get_msi_e_mirror_image_config_path();

/**
 * Get sensor config path
 *
 * @return [char*]
 */
char* get_msi_sensor_config_path();

/**
 * Get model config path
 *
 * @return [char*]
 */
char* get_msi_model_config_path();

/**
 * Get VOC config path
 *
 * @return [char*]
 */
char* get_msi_voc_config_path();

/**
 * Get warning area config path
 *
 * @return [char*]
 */
char* get_msi_warning_area_config_path();

/**
 * Get warning icon config path
 *
 * @return [char*]
 */
char* get_msi_warning_icon_config_path();

/**
 * Get settings icon config path
 *
 * @return [char*]
 */
char* get_msi_settings_icon_config_path();

/**
 * Get number text image config path
 *
 * @return [char*]
 */
char* get_number_text_image_config_path();

/**
 * Get screen auto dimming config path
 *
 * @return [char*]
 */
char* get_screen_auto_dimming_config_path();

/**
 * Get shutdown icon config path
 *
 * @return [char*]
 */
char* get_shutdown_icon_config_path();

#endif //SDK__CONFIG_UTILS_H
