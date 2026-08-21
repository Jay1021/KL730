//
// Created by meimei on 2025/12/22.
//

#ifndef SDK_PLAY_WAV_UTILS_H
#define SDK_PLAY_WAV_UTILS_H

#define AMIXER_ID_NAME        "Playback Volume - Digital"

/**
 * Play wav file to speaker
 *
 * @param wavFilePath
 *
 * @return  0: Success
 *          Other integers: Fail
 */
int play_wav(const char* wavFilePath);

/**
 * Play wav file to speaker with thread
 *
 * @param wavFilePath
 */
void play_wav_with_thread(const char* wavFilePath);

/**
 * Set volume percentage
 *
 * @param value
 *
 * @return  0: Success
 *          Other integers: Fail
 */
int set_volume_percentage(int value);

/**
 * Get volume
 *
 * @param value
 * @param percentage
 */
void get_volume(int* value, int* percentage);

/**
 * Get volume percentage
 *
 * @return [int]
 */
int get_volume_percentage();

/**
 * Get volume value
 *
 * @return [int]
 */
int get_volume_value();

#endif //SDK_PLAY_WAV_UTILS_H
