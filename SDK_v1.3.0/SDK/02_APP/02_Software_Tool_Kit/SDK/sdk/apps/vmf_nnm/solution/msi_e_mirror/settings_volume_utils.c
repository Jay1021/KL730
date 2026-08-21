//
// Created by meimei on 2025/12/24.
//

#include "include/settings_volume_utils.h"
#include "include/button_utils.h"
#include "include/settings_utils.h"
#include "include/msi_e_mirror.h"
#include "config/include/msi_e_mirror_config_utils.h"

#include "../msi_common/log/include/log.h"
#include "../msi_common/include/play_wav_utils.h"


static SPEAKER_VOLUME_INFO_T speakerVolumeInfoList[] = {
        {SPEAKER_VOLUME_LEVEL_0, SPEAKER_VOLUME_LEVEL_0, SPEAKER_VOLUME_LEVEL_25, 0, SETTINGS_TYPE_VOLUME_SET_SEEKBAR_0},
        {SPEAKER_VOLUME_LEVEL_25, SPEAKER_VOLUME_LEVEL_0, SPEAKER_VOLUME_LEVEL_50, 70, SETTINGS_TYPE_VOLUME_SET_SEEKBAR_25},
        {SPEAKER_VOLUME_LEVEL_50, SPEAKER_VOLUME_LEVEL_25, SPEAKER_VOLUME_LEVEL_75, 80, SETTINGS_TYPE_VOLUME_SET_SEEKBAR_50},
        {SPEAKER_VOLUME_LEVEL_75, SPEAKER_VOLUME_LEVEL_50, SPEAKER_VOLUME_LEVEL_100, 90, SETTINGS_TYPE_VOLUME_SET_SEEKBAR_75},
        {SPEAKER_VOLUME_LEVEL_100, SPEAKER_VOLUME_LEVEL_75, SPEAKER_VOLUME_LEVEL_100, 100, SETTINGS_TYPE_VOLUME_SET_SEEKBAR_100},
};

/**
 * Get speaker volume info by level
 *
 * @param level
 *
 * @return [SPEAKER_VOLUME_INFO_T*]
 */
SPEAKER_VOLUME_INFO_T* get_speaker_volume_info_by_level(SPEAKER_VOLUME_LEVEL level) {
    SPEAKER_VOLUME_INFO_T* volumeInfo = NULL;
    for (int speakerVolumeIndex = 0; speakerVolumeIndex < 5; ++speakerVolumeIndex) {
        if (speakerVolumeInfoList[speakerVolumeIndex].level == level) {
            volumeInfo = &speakerVolumeInfoList[speakerVolumeIndex];
            break;
        }
    }
    return volumeInfo;
}

/**
 * Get speaker volume info by settings type
 *
 * @param type
 *
 * @return [SPEAKER_VOLUME_INFO_T*]
 */
SPEAKER_VOLUME_INFO_T* get_speaker_volume_info_by_settings_type(SETTINGS_TYPE type) {
    SPEAKER_VOLUME_INFO_T* volumeInfo = NULL;
    for (int speakerVolumeIndex = 0; speakerVolumeIndex < 5; ++speakerVolumeIndex) {
        if (speakerVolumeInfoList[speakerVolumeIndex].settingsType == type) {
            volumeInfo = &speakerVolumeInfoList[speakerVolumeIndex];
            break;
        }
    }
    return volumeInfo;
}

/**
 * Set speaker volume settings control type flow
 *
 * @param settingsConfig
 * @param currentSpeakerVolume
 */
void set_speaker_volume_settings_control_type_flow(SETTINGS_CONFIG_INFO_T settingsConfig[],
                                                   SPEAKER_VOLUME_INFO_T currentSpeakerVolume) {
    get_settings(settingsConfig, SETTINGS_TYPE_ROOT_VOLUME)->controlTypeFlow[0] = currentSpeakerVolume.settingsType;
}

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
                       int playTestSound) {
    // set speaker volume
    int ret = set_volume_percentage(nextSpeakerVolume.percentage);

    // if set speaker volume succeeded, set settings type and config
    if (ret == 0) {
        if (playTestSound) {
            play_wav_with_thread(msiEMirrorConfig->settingTestSoundPath);
        }
        msiEMirrorConfig->speakerVolumeLevel = nextSpeakerVolume.level;
        set_speaker_volume_settings_control_type_flow(settingsConfig, nextSpeakerVolume);
        set_speaker_volume_level_to_config(msiEMirrorConfig->speakerVolumeLevel);
    }

    return ret;
}

/**
 * Initialize speaker volume
 *
 * @param config
 * @param settingsConfig
 */
void init_speaker_volume(MSI_E_MIRROR_CONFIG_INFO_T* msiEMirrorConfig,
                         SETTINGS_CONFIG_INFO_T settingsConfig[]) {
    SPEAKER_VOLUME_INFO_T* currentSpeakerVolume = get_speaker_volume_info_by_level(msiEMirrorConfig->speakerVolumeLevel);
    if (currentSpeakerVolume == NULL) {
        currentSpeakerVolume = get_speaker_volume_info_by_level(SPEAKER_VOLUME_LEVEL_0);
    }
    set_speaker_volume(msiEMirrorConfig, settingsConfig, *currentSpeakerVolume, 0);
}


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
                                                     BUTTON_INFO_T buttonInfo) {
    SPEAKER_VOLUME_INFO_T* currentVolume = get_speaker_volume_info_by_settings_type(currentSetting->type);
    SPEAKER_VOLUME_INFO_T* nextVolume = NULL;

    switch (buttonInfo.type) {
        case BUTTON_TYPE_BUTTON_2:
            nextVolume = get_speaker_volume_info_by_level(currentVolume->nextLevel);
            break;

        case BUTTON_TYPE_BUTTON_3:
            nextVolume = get_speaker_volume_info_by_level(currentVolume->previousLevel);
            break;

        default:
            break;
    }

    if (nextVolume != NULL && currentVolume->level != nextVolume->level) {
        int ret = set_speaker_volume(msiEMirrorConfig, settingsConfig, *nextVolume, 1);
        if (ret != 0) nextVolume = currentVolume;       // set fail

    } else {
         nextVolume = currentVolume;
    }
    return get_settings(settingsConfig, nextVolume->settingsType);
}