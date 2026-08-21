//
// Created by meimei on 2025/12/30.
//

#ifndef SDK_MODEL_CONFIG_UTILS_H
#define SDK_MODEL_CONFIG_UTILS_H

#include "../../../msi_common/include/nnm_model_utils.h"

#define SEARCH_STRING_LENGTH                            256

/***********************************************************************************************/
/**                                             Key                                           **/
/***********************************************************************************************/
/****************************************************/
/**           Model Config Key [Root]              **/
/****************************************************/
#define MODEL_CONFIG_ROOT_KEY                       "model"


/****************************************************/
/**               Model Config Key                 **/
/****************************************************/
#define MODEL_CONFIG_KEY_MODEL_PATH                 "model_path"
#define MODEL_CONFIG_KEY_MODEL_ID                   "model_id"
#define MODEL_CONFIG_KEY_JOB_ID                     "job_id"
#define MODEL_CONFIG_KEY_INFERENCE_WIDTH            "inference_width"
#define MODEL_CONFIG_KEY_INFERENCE_HEIGHT           "inference_height"
#define MODEL_CONFIG_KEY_CONFERENCE_THRESHOLD       "confidence_threshold"
#define MODEL_CONFIG_KEY_NNM_THRESHOLD              "nnm_threshold"
#define MODEL_CONFIG_KEY_GET_IMAGE_BUFFER_MODE      "get_image_buffer_mode"
#define MODEL_CONFIG_KEY_INFERENCE_SENSOR_NUM       "inference_sensor_num"
#define MODEL_CONFIG_KEY_INFERENCE_SSM_NAME         "inference_ssm_name"



/***********************************************************************************************/
/**                                           Default                                         **/
/***********************************************************************************************/
/****************************************************/
/**                 Model Config                   **/
/****************************************************/
#define MODEL_CONFIG_DEFAULT_MODEL_ID               0
#define MODEL_CONFIG_DEFAULT_JOB_ID                 0
#define MODEL_CONFIG_DEFAULT_INFERENCE_WIDTH        640
#define MODEL_CONFIG_DEFAULT_INFERENCE_HEIGHT       640
#define MODEL_CONFIG_DEFAULT_CONFIDENCE_THRESHOLD   0.5
#define MODEL_CONFIG_DEFAULT_NNM_THRESHOLD          0.5
#define MODEL_CONFIG_DEFAULT_GET_IMAGE_BUFFER_MODE  0
#define MODEL_CONFIG_DEFAULT_INFERENCE_SENSOR_NUM   0



/****************************************************/
/**            Model Config Information            **/
/****************************************************/
typedef struct {
    NNM_MODEL_INFO_T nnmModelInfo;                      //! Model information
    unsigned int getImageBufMode;                       //! 0: block mode 1: non-block mode
    unsigned int inferenceSensorNum;                    //! Use sensor number for inference
    char* inferenceSsmName;                             //! Name of Nnm source SSM name
} MODEL_CONFIG_INFO_T;

/**
 * Set model config dictionary
 *
 * @param path
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_model_config_dictionary(char* path);

/**
 * Get model path
 *
 * @return [char*]
 */
char* get_model_path();

/**
 * Get model id
 *
 * @return [int]
 */
int get_mode_id();

/**
 * Get job id
 *
 * @return [int]
 */
int get_model_job_id();

/**
 * Get inference width
 *
 * @return [int]
 */
int get_model_inference_width();

/**
 * Get inference height
 *
 * @return [int]
 */
int get_model_inference_height();

/**
 * Get confidence threshold
 *
 * @return [float]
 */
float get_model_confidence_threshold();

/**
 * Get nms threshold
 *
 * @return [float]
 */
float get_model_nms_threshold();

/**
 * Get get image buffer mode
 *
 * @return [int]
 */
int get_model_get_image_buffer_mode();

/**
 * Get inference sensor num
 *
 * @return [int]
 */
int get_model_inference_sensor_num();

/**
 * Get inference ssm name
 *
 * @return [char*]
 */
char* get_model_inference_ssm_name();

/**
 * Load model config
 *
 * @param modelConfigInfo
 */
void load_model_config(MODEL_CONFIG_INFO_T* modelConfigInfo);


#endif //SDK_MODEL_CONFIG_UTILS_H
