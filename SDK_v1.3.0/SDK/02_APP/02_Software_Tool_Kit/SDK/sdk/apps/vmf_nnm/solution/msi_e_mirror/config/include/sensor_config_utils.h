//
// Created by meimei on 2025/12/30.
//

#ifndef SDK_SENSOR_CONFIG_UTILS_H
#define SDK_SENSOR_CONFIG_UTILS_H

#include "../../../msi_common/include/video_source_utils.h"


#define MAX_SENSOR_NUM                                  2
#define SEARCH_STRING_LENGTH                            256


/***********************************************************************************************/
/**                                             Key                                           **/
/***********************************************************************************************/
/****************************************************/
/**            Sensor Config Root Key              **/
/****************************************************/
#define SENSOR_CONFIG_ROOT_KEY                          "sensor_"


/****************************************************/
/**               Sensor Config Key                **/
/****************************************************/
#define SENSOR_CONFIG_KEY_SENSOR_CONFIG_PATH            "sensor_config_path"
#define SENSOR_CONFIG_KEY_AUTOSCENE_CONFIG_PATH         "autoscene_config_path"
#define SENSOR_CONFIG_KEY_FEC_CALIBRATE_PATH            "fec_calibrate_path"
#define SENSOR_CONFIG_KEY_FEC_CONFIG_PATH               "fec_config_path"
#define SENSOR_CONFIG_KEY_FEC_MODE                      "fec_mode"
#define SENSOR_CONFIG_KEY_FEC_APP_TYPE                  "fec_app_type"
#define SENSOR_CONFIG_KEY_WIDTH                         "width"
#define SENSOR_CONFIG_KEY_HEIGHT                        "height"
#define SENSOR_CONFIG_KEY_ISP_ROTATION_TYPE             "isp_rotation_type"
#define SENSOR_CONFIG_KEY_ENCODER_NUM                   "encoder_num"


/****************************************************/
/**            Encoder Config Root Key             **/
/****************************************************/
#define ENCODER_CONFIG_ROOT_KEY                         "encoder_"


/****************************************************/
/**               Encoder Config Key               **/
/****************************************************/
#define ENCODER_CONFIG_KEY_CODEC                        "codec"
#define ENCODER_CONFIG_KEY_WIDTH                        "width"
#define ENCODER_CONFIG_KEY_HEIGHT                       "height"
#define ENCODER_CONFIG_KEY_FPS                          "fps"
#define ENCODER_CONFIG_KEY_QP                           "qp"
#define ENCODER_CONFIG_KEY_MIN_I_QP                     "min_i_qp"
#define ENCODER_CONFIG_KEY_MAX_I_QP                     "max_i_qp"
#define ENCODER_CONFIG_KEY_MIN_P_QP                     "min_p_qp"
#define ENCODER_CONFIG_KEY_MAX_P_QP                     "max_p_qp"
#define ENCODER_CONFIG_KEY_BITRATE                      "bitrate"
#define ENCODER_CONFIG_KEY_GOP                          "gop"
#define ENCODER_CONFIG_KEY_KEEP_FRAME_RATIO             "keep_frame_ratio"
#define ENCODER_CONFIG_KEY_ENCODE_BUFFER_SIZE           "encode_buffer_size"
#define ENCODER_CONFIG_KEY_ENCODE_BUFFER_AMOUNT         "encode_buffer_amount"



/***********************************************************************************************/
/**                                           Default                                         **/
/***********************************************************************************************/
/****************************************************/
/**                 Sensor Config                  **/
/****************************************************/
#define SENSOR_CONFIG_DEFAULT_FEC_MODE                  0
#define SENSOR_CONFIG_DEFAULT_FEC_APP_TYPE              0
#define SENSOR_CONFIG_DEFAULT_WIDTH                     1920
#define SENSOR_CONFIG_DEFAULT_HEIGHT                    1080
#define SENSOR_CONFIG_DEFAULT_ISP_ROTATION_TYPE         0
#define SENSOR_CONFIG_DEFAULT_ENCODER_NUM               0


/****************************************************/
/**                 Encoder Config                 **/
/****************************************************/
#define ENCODER_CONFIG_DEFAULT_CODEC                    1
#define ENCODER_CONFIG_DEFAULT_WIDTH                    1920
#define ENCODER_CONFIG_DEFAULT_HEIGHT                   1080
#define ENCODER_CONFIG_DEFAULT_FPS                      30
#define ENCODER_CONFIG_DEFAULT_QP                       30
#define ENCODER_CONFIG_DEFAULT_MIN_I_QP                 10
#define ENCODER_CONFIG_DEFAULT_MAX_I_QP                 50
#define ENCODER_CONFIG_DEFAULT_MIN_P_QP                 10
#define ENCODER_CONFIG_DEFAULT_MAX_P_QP                 50
#define ENCODER_CONFIG_DEFAULT_BITRATE                  12441600
#define ENCODER_CONFIG_DEFAULT_GOP                      30
#define ENCODER_CONFIG_DEFAULT_KEEP_FRAME_RATIO         0
#define ENCODER_CONFIG_DEFAULT_BUFFER_SIZE              6291456
#define ENCODER_CONFIG_DEFAULT_BUFFER_AMOUNT            3


/**
 * Set sensor config dictionary
 *
 * @param configPath
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_sensor_config_dictionary(char* configPath);

/**
 * Load sensor config
 *
 * @param sensorInfo
 */
void load_sensor_config(SENSOR_INFO_T sensorInfo[]);


#endif //SDK_SENSOR_CONFIG_UTILS_H
