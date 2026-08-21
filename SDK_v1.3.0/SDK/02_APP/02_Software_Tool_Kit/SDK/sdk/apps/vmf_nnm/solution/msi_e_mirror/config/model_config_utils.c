//
// Created by meimei on 2025/12/30.
//

#include <string.h>
#include <sys/stat.h>

#include "include/model_config_utils.h"

#include "../../msi_common/log/include/log.h"
#include "../../msi_common/include/nnm_model_utils.h"

#include "iniparser/iniparser.h"

static char* configPath = NULL;
static dictionary* configDictionary = NULL;
static char searchStr[SEARCH_STRING_LENGTH] = {0};
static const char* tmp = NULL;

/**
 * Set model config dictionary
 *
 * @param path
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_model_config_dictionary(char* path) {
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "=====>   Set Model Config Dictionary   <=====\n");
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
    print_logs_and_name(LL_SUCCESS, __FILE__, __FUNCTION__,  "Set Model config dictionary succeeded.\n");

    RETURN:
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "=============================================\n");
    return ret;
}

/**
 * Get model path
 *
 * @return [char*]
 */
char* get_model_path() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", MODEL_CONFIG_ROOT_KEY, MODEL_CONFIG_KEY_MODEL_PATH);
    tmp = iniparser_getstring(configDictionary, searchStr, NULL);
    return tmp ? strdup(tmp) : NULL;
}

/**
 * Get model id
 *
 * @return [int]
 */
int get_mode_id() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", MODEL_CONFIG_ROOT_KEY, MODEL_CONFIG_KEY_MODEL_ID);
    return iniparser_getint(configDictionary, searchStr, MODEL_CONFIG_DEFAULT_MODEL_ID);
}

/**
 * Get job id
 *
 * @return [int]
 */
int get_model_job_id() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", MODEL_CONFIG_ROOT_KEY, MODEL_CONFIG_KEY_JOB_ID);
    return iniparser_getint(configDictionary, searchStr, MODEL_CONFIG_DEFAULT_JOB_ID);
}

/**
 * Get inference width
 *
 * @return [int]
 */
int get_model_inference_width() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", MODEL_CONFIG_ROOT_KEY, MODEL_CONFIG_KEY_INFERENCE_WIDTH);
    return iniparser_getint(configDictionary, searchStr, MODEL_CONFIG_DEFAULT_INFERENCE_WIDTH);
}

/**
 * Get inference height
 *
 * @return [int]
 */
int get_model_inference_height() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", MODEL_CONFIG_ROOT_KEY, MODEL_CONFIG_KEY_INFERENCE_HEIGHT);
    return iniparser_getint(configDictionary, searchStr, MODEL_CONFIG_DEFAULT_INFERENCE_HEIGHT);
}

/**
 * Get confidence threshold
 *
 * @return [float]
 */
float get_model_confidence_threshold() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", MODEL_CONFIG_ROOT_KEY, MODEL_CONFIG_KEY_CONFERENCE_THRESHOLD);
    return (float) iniparser_getdouble(configDictionary, searchStr, MODEL_CONFIG_DEFAULT_CONFIDENCE_THRESHOLD);
}

/**
 * Get nms threshold
 *
 * @return [float]
 */
float get_model_nms_threshold() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", MODEL_CONFIG_ROOT_KEY, MODEL_CONFIG_KEY_NNM_THRESHOLD);
    return (float) iniparser_getdouble(configDictionary, searchStr, MODEL_CONFIG_DEFAULT_NNM_THRESHOLD);
}

/**
 * Get get image buffer mode
 *
 * @return [int]
 */
int get_model_get_image_buffer_mode() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", MODEL_CONFIG_ROOT_KEY, MODEL_CONFIG_KEY_GET_IMAGE_BUFFER_MODE);
    return iniparser_getint(configDictionary, searchStr, MODEL_CONFIG_DEFAULT_GET_IMAGE_BUFFER_MODE);
}

/**
 * Get inference sensor num
 *
 * @return [int]
 */
int get_model_inference_sensor_num() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", MODEL_CONFIG_ROOT_KEY, MODEL_CONFIG_KEY_INFERENCE_SENSOR_NUM);
    return iniparser_getint(configDictionary, searchStr, MODEL_CONFIG_DEFAULT_INFERENCE_SENSOR_NUM);
}

/**
 * Get inference ssm name
 *
 * @return [char*]
 */
char* get_model_inference_ssm_name() {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s:%s", MODEL_CONFIG_ROOT_KEY, MODEL_CONFIG_KEY_INFERENCE_SSM_NAME);
    tmp = iniparser_getstring(configDictionary, searchStr, NULL);
    return tmp ? strdup(tmp) : NULL;
}

/**
 * Load model config
 *
 * @param modelConfigInfo
 */
void load_model_config(MODEL_CONFIG_INFO_T* modelConfigInfo) {
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "=====>          Load Model Config          <=====\n");

    modelConfigInfo->nnmModelInfo.modelPath = get_model_path();
    modelConfigInfo->nnmModelInfo.modelId = get_mode_id();
    modelConfigInfo->nnmModelInfo.jobId = get_model_job_id();
    modelConfigInfo->nnmModelInfo.inferenceWidth = get_model_inference_width();
    modelConfigInfo->nnmModelInfo.inferenceHeight = get_model_inference_height();
    modelConfigInfo->nnmModelInfo.confidenceThreshold = get_model_confidence_threshold();
    modelConfigInfo->nnmModelInfo.nnmThreshold = get_model_nms_threshold();
    modelConfigInfo->getImageBufMode = get_model_get_image_buffer_mode();
    modelConfigInfo->inferenceSensorNum = get_model_inference_sensor_num();
    modelConfigInfo->inferenceSsmName = get_model_inference_ssm_name();

    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "Model path: %s\n", modelConfigInfo->nnmModelInfo.modelPath);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "Model ID: %d\n", modelConfigInfo->nnmModelInfo.modelId);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "Job ID: %d\n", modelConfigInfo->nnmModelInfo.jobId);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "Inference width: %d\n", modelConfigInfo->nnmModelInfo.inferenceWidth);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "Inference height: %d\n", modelConfigInfo->nnmModelInfo.inferenceHeight);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "Confidence threshold: %.2f\n", modelConfigInfo->nnmModelInfo.confidenceThreshold);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "NMS threshold: %.2f\n", modelConfigInfo->nnmModelInfo.nnmThreshold);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "Get image buffer mode: %d\n", modelConfigInfo->getImageBufMode);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "Inference sensor num: %d\n", modelConfigInfo->inferenceSensorNum);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "Inference ssm name: %s\n", modelConfigInfo->inferenceSsmName);
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "=================================================\n");
}