//
// Created by meimei on 2025/12/30.
//

#ifndef SDK_MSI_E_MIRROR_CONFIG_UTILS_H
#define SDK_MSI_E_MIRROR_CONFIG_UTILS_H

#include "sensor_config_utils.h"
#include "../../include/line_utils.h"

#define DEFAULT_MSI_E_MIRROR_CONFIG_LEFT_PATH           "./kp_firmware/msi_e_mirror/config/default/msi_e_mirror_config_left.ini"
#define DEFAULT_MSI_E_MIRROR_CONFIG_RIGHT_PATH          "./kp_firmware/msi_e_mirror/config/default/msi_e_mirror_config_right.ini"
#define SEARCH_STRING_LENGTH                            256

/***********************************************************************************************/
/**                                             Key                                           **/
/***********************************************************************************************/
/****************************************************/
/**              MSI Config Key [Root]             **/
/****************************************************/
#define MSI_E_MIRROR_CONFIG_ROOT_KEY                            "msi"


/****************************************************/
/**                  MSI Config Key                **/
/****************************************************/
#define MSI_E_MIRROR_CONFIG_KEY_E_MIRROR_SIDE                   "e_mirror_side"
#define MSI_E_MIRROR_CONFIG_KEY_VERBOSE                         "verbose"
#define MSI_E_MIRROR_CONFIG_KEY_WARNING_SOUND                   "warning_sound"
#define MSI_E_MIRROR_CONFIG_KEY_SETTING_TEST_SOUND              "setting_test_sound"
#define MSI_E_MIRROR_CONFIG_KEY_ACC_OFF_SHUTDOWN_DELAY_SEC      "acc_off_shutdown_delay_sec"


/****************************************************/
/**            Speaker Config Key [Root]           **/
/****************************************************/
#define SPEAKER_CONFIG_ROOT_KEY                                 "speaker"


/****************************************************/
/**               Speaker Config Key               **/
/****************************************************/
#define SPEAKER_CONFIG_KEY_ENABLE                               "enable"
#define SPEAKER_CONFIG_KEY_VOLUME_LEVEL                         "volume_level"


/****************************************************/
/**             Screen Config Key [Root]           **/
/****************************************************/
#define SCREEN_CONFIG_ROOT_KEY                                  "screen"


/****************************************************/
/**                Screen Config Key               **/
/****************************************************/
#define SCREEN_CONFIG_KEY_AUTO_DIMMING                          "auto_dimming"
#define SCREEN_CONFIG_KEY_BRIGHTNESS_LEVEL                      "brightness_level"


/****************************************************/
/**          Sensor Show Config Key [Root]         **/
/****************************************************/
#define SENSOR_SHOW_CONFIG_ROOT_KEY                             "sensor_"


/****************************************************/
/**              Sensor Show Config Key            **/
/****************************************************/
#define SENSOR_SHOW_CONFIG_KEY_RESIZE_WIDTH                     "resize_width"
#define SENSOR_SHOW_CONFIG_KEY_RESIZE_HEIGHT                    "resize_height"
#define SENSOR_SHOW_CONFIG_KEY_CROP_START_X                     "crop_start_x"
#define SENSOR_SHOW_CONFIG_KEY_CROP_START_Y                     "crop_start_y"
#define SENSOR_SHOW_CONFIG_KEY_CROP_WIDTH                       "crop_width"
#define SENSOR_SHOW_CONFIG_KEY_CROP_HEIGHT                      "crop_height"
#define SENSOR_SHOW_CONFIG_KEY_SHOW_VOC_START_X                 "voc_start_x"
#define SENSOR_SHOW_CONFIG_KEY_SHOW_VOC_START_Y                 "voc_start_y"


/****************************************************/
/**        Dividing Line Config Key [Root]         **/
/****************************************************/
#define DIVIDING_LINE_CONFIG_ROOT_KEY                           "dividing_line"


/****************************************************/
/**           Dividing Line Config Key             **/
/****************************************************/
#define DIVIDING_LINE_CONFIG_KEY_X                              "x"
#define DIVIDING_LINE_CONFIG_KEY_Y                              "y"
#define DIVIDING_LINE_CONFIG_KEY_WIDTH                          "width"
#define DIVIDING_LINE_CONFIG_KEY_HEIGHT                         "height"
#define DIVIDING_LINE_CONFIG_KEY_YUV_COLOR                      "yuv_color"


/****************************************************/
/**        Distance Line Config Key [Root]         **/
/****************************************************/
#define VEHICLE_REAR_LINE_CONFIG_ROOT_KEY                       "vehicle_rear_line"
#define DISTANCE_LINE_10_M_CONFIG_ROOT_KEY                      "distance_line_10_m"
#define DISTANCE_LINE_15_M_CONFIG_ROOT_KEY                      "distance_line_15_m"
#define DISTANCE_LINE_20_M_CONFIG_ROOT_KEY                      "distance_line_20_m"


/****************************************************/
/**           Distance Line Config Key             **/
/****************************************************/
#define DISTANCE_LINE_CONFIG_KEY_X                              "x"
#define DISTANCE_LINE_CONFIG_KEY_Y                              "y"
#define DISTANCE_LINE_CONFIG_KEY_WIDTH                          "width"
#define DISTANCE_LINE_CONFIG_KEY_HEIGHT                         "height"
#define DISTANCE_LINE_CONFIG_KEY_YUV_COLOR                      "yuv_color"


/****************************************************/
/**           Record Config Key [Root]             **/
/****************************************************/
#define RECORD_CONFIG_ROOT_KEY                                  "record"


/****************************************************/
/**               Record Config Key                **/
/****************************************************/
#define RECORD_CONFIG_KEY_CAMERA1_UID                           "camera1_uid"
#define RECORD_CONFIG_KEY_CAMERA1_ENABLE                        "camera1_enable"
#define RECORD_CONFIG_KEY_CAMERA1_CONFIG_PATH                   "camera1_config_path"
#define RECORD_CONFIG_KEY_CAMERA2_UID                           "camera2_uid"
#define RECORD_CONFIG_KEY_CAMERA2_ENABLE                        "camera2_enable"
#define RECORD_CONFIG_KEY_CAMERA2_CONFIG_PATH                   "camera2_config_path"




/***********************************************************************************************/
/**                                           Default                                         **/
/***********************************************************************************************/
/****************************************************/
/**                    MSI Config                  **/
/****************************************************/
#define MSI_E_MIRROR_DEFAULT_E_MIRROR_SIDE                      0
#define MSI_E_MIRROR_DEFAULT_VERBOSE                            0
#define MSI_E_MIRROR_DEFAULT_WARNING_SOUND_PATH                 "./kp_firmware/msi_e_mirror/sounds/warning_sound_01.wav"
#define MSI_E_MIRROR_DEFAULT_SETTING_TEST_SOUND_PATH            "./kp_firmware/msi_e_mirror/sounds/test_sound_01.wav"
#define MSI_E_MIRROR_DEFAULT_ACC_OFF_SHUTDOWN_DELAY_SEC         5


/****************************************************/
/**                  Speaker Config                **/
/****************************************************/
#define SPEAKER_CONFIG_DEFAULT_ENABLE                           1
#define SPEAKER_CONFIG_DEFAULT_VOLUME_LEVEL                     2


/****************************************************/
/**                  Screen Config                 **/
/****************************************************/
#define SCREEN_CONFIG_DEFAULT_AUTO_DIMMING                      1
#define SCREEN_CONFIG_DEFAULT_BRIGHTNESS_LEVEL                  4


/****************************************************/
/**               Sensor Show Config               **/
/****************************************************/
#define SENSOR_SHOW_CONFIG_DEFAULT_RESIZE_WIDTH                 1920
#define SENSOR_SHOW_CONFIG_DEFAULT_RESIZE_HEIGHT                1080
#define SENSOR_SHOW_CONFIG_DEFAULT_CROP_START_X                 0
#define SENSOR_SHOW_CONFIG_DEFAULT_CROP_START_Y                 0
#define SENSOR_SHOW_CONFIG_DEFAULT_CROP_WIDTH                   1920
#define SENSOR_SHOW_CONFIG_DEFAULT_CROP_HEIGHT                  1080
#define SENSOR_SHOW_CONFIG_DEFAULT_SHOW_VOC_START_X             0
#define SENSOR_SHOW_CONFIG_DEFAULT_SHOW_VOC_START_Y             0


/****************************************************/
/**             Dividing Line Config               **/
/****************************************************/
#define DIVIDING_LINE_CONFIG_DEFAULT_X                          0
#define DIVIDING_LINE_CONFIG_DEFAULT_Y                          1276
#define DIVIDING_LINE_CONFIG_DEFAULT_WIDTH                      720
#define DIVIDING_LINE_CONFIG_DEFAULT_HEIGHT                     10
#define DIVIDING_LINE_CONFIG_DEFAULT_YUV_COLOR                  "195,137,89"


/****************************************************/
/**             Distance Line Config               **/
/****************************************************/
#define DISTANCE_LINE_CONFIG_DEFAULT_X                          0
#define DISTANCE_LINE_CONFIG_DEFAULT_Y                          1276
#define DISTANCE_LINE_CONFIG_DEFAULT_WIDTH                      720
#define DISTANCE_LINE_CONFIG_DEFAULT_HEIGHT                     10
#define DISTANCE_LINE_CONFIG_DEFAULT_YUV_COLOR                  "255,128,128"


/****************************************************/
/**               Record Config Default            **/
/****************************************************/
#define RECORD_CONFIG_DEFAULT_CAMERA1_UID                       "cam1"
#define RECORD_CONFIG_DEFAULT_CAMERA1_ENABLE                    0
#define RECORD_CONFIG_DEFAULT_CAMERA1_CONFIG_PATH               ""
#define RECORD_CONFIG_DEFAULT_CAMERA2_UID                       "cam2"
#define RECORD_CONFIG_DEFAULT_CAMERA2_ENABLE                    0
#define RECORD_CONFIG_DEFAULT_CAMERA2_CONFIG_PATH               ""




/****************************************************/
/**           Record Camera Config Info            **/
/****************************************************/
typedef struct {
    int   enable;      // 1 = enable recording for this camera, 0 = disable
    char *uid;         // camera uid appended to recording filename
    char *configPath;  // path to the record config file for this camera
} MSI_E_MIRROR_RECORD_CAMERA_CONFIG_T;


/****************************************************/
/**         Sensor Show Config Information         **/
/****************************************************/
typedef struct {
    int resizeWidth;
    int resizeHeight;

    int cropStartX;
    int cropStartY;
    int cropWidth;
    int cropHeight;

    int showVocStartX;
    int showVocStartY;
} SENSOR_SHOW_CONFIG_INFO_T;


/****************************************************/
/**        MSI E Mirror Config Information         **/
/****************************************************/
typedef struct {
    /** MSI **/
    int eMirrorSide;
    int verbose;
    char* warningSoundPath;
    char* settingTestSoundPath;
    int   accOffShutdownDelaySec;

    /** Speaker **/
    int speakerEnable;
    int speakerVolumeLevel;

    /** Screen **/
    int screenAutoDimming;
    int screenBrightnessLevel;

    /** Sensor Show Info **/
    SENSOR_SHOW_CONFIG_INFO_T sensorShowInfo[MAX_SENSOR_NUM];

    /** Dividing Line **/
    LINE_INFO_T dividingLine;

    /** Vehicle Rear Line **/
    LINE_INFO_T vehicleRearLine;

    /** Distance Line **/
    LINE_INFO_T distanceLine10m;
    LINE_INFO_T distanceLine15m;
    LINE_INFO_T distanceLine20m;

    /** Record **/
    MSI_E_MIRROR_RECORD_CAMERA_CONFIG_T recordCamera[2];  // [0]=camera1, [1]=camera2

} MSI_E_MIRROR_CONFIG_INFO_T;


/**
 * Set MSI e mirror config dictionary
 *
 * @param path
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_msi_e_mirror_config_dictionary(char* path);

/**
 * Get e mirror side
 *
 * @return [int]
 */
int get_msi_e_mirror_side_by_config();

/**
 * Set e mirror side
 *
 * @param side
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_msi_e_mirror_side_to_config(int side);

/**
 * Get e mirror verbose
 *
 * @return [int]
 */
int get_msi_e_mirror_verbose_by_config();

/**
 * Set e mirror verbose
 *
 * @param verbose
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_msi_e_mirror_verbose_to_config(int verbose);

/**
 * Get speaker enable
 *
 * @return [int]
 */
int get_speaker_enable_by_config();

/**
 * Set speaker enable
 *
 * @param enable
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_speaker_enable_to_config(int enable);

/**
 * Get speaker volume level
 *
 * @return [int]
 */
int get_speaker_volume_level_by_config();

/**
 * Set speaker volume level
 *
 * @param volumeLevel
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_speaker_volume_level_to_config(int volumeLevel);

/**
 * Get screen auto dimming
 *
 * @return [int]
 */
int get_screen_auto_dimming_by_config();

/**
 * Set screen auto dimming
 *
 * @param enable
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_screen_auto_dimming_to_config(int enable);

/**
 * Get screen brightness level
 *
 * @return [int]
 */
int get_screen_brightness_level_by_config();

/**
 * Set screen brightness level
 *
 * @param brightnessLevel
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_screen_brightness_level_to_config(int brightnessLevel);

/**
 * Get sensor show info resize width
 *
 * @param sensorIndex
 *
 * @return [int]
 */
int get_sensor_show_info_resize_width_by_config(int sensorIndex);

/**
 * Get sensor show info resize height
 *
 * @param sensorIndex
 *
 * @return [int]
 */
int get_sensor_show_info_resize_height_by_config(int sensorIndex);

/**
 * Get sensor show info crop start x
 *
 * @param sensorIndex
 *
 * @return [int]
 */
int get_sensor_show_info_crop_start_x_by_config(int sensorIndex);

/**
 * Set sensor show info crop start x
 *
 * @param sensorIndex
 * @param cropStartX
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_sensor_show_info_crop_start_x_to_config(int sensorIndex, int cropStartX);

/**
 * Get sensor show info crop start y
 *
 * @param sensorIndex
 *
 * @return [int]
 */
int get_sensor_show_info_crop_start_y_by_config(int sensorIndex);

/**
 * Set sensor show info crop start y
 *
 * @param sensorIndex
 * @param cropStartY
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_sensor_show_info_crop_start_y_to_config(int sensorIndex, int cropStartY);

/**
 * Get sensor show info crop width
 *
 * @param sensorIndex
 *
 * @return [int]
 */
int get_sensor_show_info_crop_width_by_config(int sensorIndex);

/**
 * Get sensor show info crop height
 *
 * @param sensorIndex
 *
 * @return [int]
 */
int get_sensor_show_info_crop_height_by_config(int sensorIndex);

/**
 * Get sensor show info show voc start x
 *
 * @param sensorIndex
 *
 * @return [int]
 */
int get_sensor_show_info_show_voc_start_x_by_config(int sensorIndex);

/**
 * Get sensor show info show voc start y
 *
 * @param sensorIndex
 *
 * @return [int]
 */
int get_sensor_show_info_show_voc_start_y_by_config(int sensorIndex);

/**
 * Get dividing line x
 *
 * @return [int]
 */
int get_dividing_line_x_by_config();

/**
 * Get dividing line y
 *
 * @return [int]
 */
int get_dividing_line_y_by_config();

/**
 * Get dividing line width
 *
 * @return [int]
 */
int get_dividing_line_width_by_config();

/**
 * Get dividing line height
 *
 * @return [int]
 */
int get_dividing_line_height_by_config();

/**
 * Get dividing line yuv color
 *
 * @return [int*]
 */
int* get_dividing_line_yuv_color_by_config();

/**
 * Get vehicle rear line x
 *
 * @return [int]
 */
int get_vehicle_rear_line_x_by_config();

/**
 * Get vehicle rear line y
 *
 * @return [int]
 */
int get_vehicle_rear_line_y_by_config();

/**
 * Set vehicle rear line y
 *
 * @param y
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_vehicle_rear_line_y_to_config(int y);

/**
 * Get vehicle rear line width
 *
 * @return [int]
 */
int get_vehicle_rear_line_width_by_config();

/**
 * Get vehicle rear line height
 *
 * @return [int]
 */
int get_vehicle_rear_line_height_by_config();

/**
 * Get vehicle rear line yuv color
 *
 * @return [int*]
 */
int* get_vehicle_rear_line_yuv_color_by_config();

/**
 * Get distance 10 meter line x
 *
 * @return [int]
 */
int get_distance_10_m_line_x_by_config();

/**
 * Get distance 10 meter line y
 *
 * @return [int]
 */
int get_distance_10_m_line_y_by_config();

/**
 * Set distance 10 meter line y
 *
 * @param y
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_distance_10_m_line_y_to_config(int y);

/**
 * Get distance 10 meter line width
 *
 * @return [int]
 */
int get_distance_10_m_line_width_by_config();

/**
 * Get distance 10 meter line height
 *
 * @return [int]
 */
int get_distance_10_m_line_height_by_config();

/**
 * Get distance 10 meter line yuv color
 *
 * @return [int*]
 */
int* get_distance_10_m_line_yuv_color_by_config();

/**
 * Get distance 15 meter line x
 *
 * @return [int]
 */
int get_distance_15_m_line_x_by_config();

/**
 * Get distance 15 meter line y
 *
 * @return [int]
 */
int get_distance_15_m_line_y_by_config();

/**
 * Set distance 15 meter line y
 *
 * @param y
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_distance_15_m_line_y_to_config(int y);

/**
 * Get distance 15 meter line width
 *
 * @return [int]
 */
int get_distance_15_m_line_width_by_config();

/**
 * Get distance 15 meter line height
 *
 * @return [int]
 */
int get_distance_15_m_line_height_by_config();

/**
 * Get distance 15 meter line yuv color
 *
 * @return [int*]
 */
int* get_distance_15_m_line_yuv_color_by_config();

/**
 * Get distance 20 meter line x
 *
 * @return [int]
 */
int get_distance_20_m_line_x_by_config();

/**
 * Get distance 20 meter line y
 *
 * @return [int]
 */
int get_distance_20_m_line_y_by_config();

/**
 * Set distance 20 meter line y
 *
 * @param y
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_distance_20_m_line_y_to_config(int y);

/**
 * Get distance 20 meter line width
 *
 * @return [int]
 */
int get_distance_20_m_line_width_by_config();

/**
 * Get distance 20 meter line height
 *
 * @return [int]
 */
int get_distance_20_m_line_height_by_config();

/**
 * Get distance 20 meter line yuv color
 *
 * @return [int*]
 */
int* get_distance_20_m_line_yuv_color_by_config();

/**
 * Get ACC off shutdown delay seconds
 *
 * @return [int]
 */
int get_msi_e_mirror_acc_off_shutdown_delay_sec_by_config();

/**
 * Get record camera1 uid
 *
 * @return [char*]
 */
char *get_record_camera1_uid_by_config();

/**
 * Get record camera1 enable
 *
 * @return [int]
 */
int get_record_camera1_enable_by_config();

/**
 * Get record camera2 uid
 *
 * @return [char*]
 */
char *get_record_camera2_uid_by_config();

/**
 * Get record camera2 enable
 *
 * @return [int]
 */
int get_record_camera2_enable_by_config();

/**
 * Get record camera1 config path
 *
 * @return [char*]
 */
char *get_record_camera1_config_path_by_config();

/**
 * Get record camera2 config path
 *
 * @return [char*]
 */
char *get_record_camera2_config_path_by_config();

/**
 * Load MSI e mirror config
 *
 * @param msiEMirrorConfigInfo
 */
void load_msi_e_mirror_config(MSI_E_MIRROR_CONFIG_INFO_T* msiEMirrorConfigInfo);

/**
 * MSI E Mirror config utils unit test
 */
void msi_e_mirror_config_utils_unit_test();

#endif //SDK_MSI_E_MIRROR_CONFIG_UTILS_H
