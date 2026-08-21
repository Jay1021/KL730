//
// Created by meimei on 2025/12/24.
//

#ifndef SDK_SETTINGS_VOLUME_UTILS_H
#define SDK_SETTINGS_VOLUME_UTILS_H

#include "settings_utils.h"
#include "button_utils.h"
#include "../config/include/msi_e_mirror_config_utils.h"

//#define TEST_SOUND_FILE_PATH            "test_sound_05.wav"


/****************************************************/
/**              Speaker Volume Level              **/
/****************************************************/
typedef enum {
    SPEAKER_VOLUME_LEVEL_0,
    SPEAKER_VOLUME_LEVEL_25,
    SPEAKER_VOLUME_LEVEL_50,
    SPEAKER_VOLUME_LEVEL_75,
    SPEAKER_VOLUME_LEVEL_100,
} SPEAKER_VOLUME_LEVEL;

/****************************************************/
/**          Speaker Volume Information            **/
/****************************************************/
typedef struct {
    SPEAKER_VOLUME_LEVEL level;
    SPEAKER_VOLUME_LEVEL previousLevel;
    SPEAKER_VOLUME_LEVEL nextLevel;
    int percentage;
    SETTINGS_TYPE settingsType;
} SPEAKER_VOLUME_INFO_T;

/**
 * Get speaker volume info by level
 *
 * @param level
 *
 * @return [SPEAKER_VOLUME_INFO_T*]
 */
SPEAKER_VOLUME_INFO_T* get_speaker_volume_info_by_level(SPEAKER_VOLUME_LEVEL level);

/**
 * Get speaker volume info by settings type
 *
 * @param type
 *
 * @return [SPEAKER_VOLUME_INFO_T*]
 */
SPEAKER_VOLUME_INFO_T* get_speaker_volume_info_by_settings_type(SETTINGS_TYPE type);

/**
 * Set speaker volume
 *
 * @param msiEMirrorConfig
 * @param settingsConfig
 * @param nextSpeakerVolume
 * @return
 */
int set_speaker_volume(MSI_E_MIRROR_CONFIG_INFO_T* msiEMirrorConfig,
                       SETTINGS_CONFIG_INFO_T settingsConfig[],
                       SPEAKER_VOLUME_INFO_T nextSpeakerVolume,
                       int playTestSound);

/**
 * Initialize speaker volume
 *
 * @param config
 * @param settingsConfig
 */
void init_speaker_volume(MSI_E_MIRROR_CONFIG_INFO_T* msiEMirrorConfig,
                         SETTINGS_CONFIG_INFO_T settingsConfig[]);

/**
 * Set volume
 *
 * @param msiEMirrorConfig
 * @param settingsConfig
 * @param currentSetting
 * @param buttonInfo
 *
 * @return [SETTINGS_CONFIG_INFO_T*]
 */
SETTINGS_CONFIG_INFO_T* set_speaker_volume_by_button(MSI_E_MIRROR_CONFIG_INFO_T* msiEMirrorConfig,
                                                     SETTINGS_CONFIG_INFO_T settingsConfig[],
                                                     SETTINGS_CONFIG_INFO_T* currentSetting,
                                                     BUTTON_INFO_T buttonInfo);

#endif //SDK_SETTINGS_VOLUME_UTILS_H
