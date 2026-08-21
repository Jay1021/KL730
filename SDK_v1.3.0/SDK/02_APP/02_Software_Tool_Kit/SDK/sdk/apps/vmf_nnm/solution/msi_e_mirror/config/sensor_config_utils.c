//
// Created by meimei on 2025/12/30.
//

#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "include/sensor_config_utils.h"

#include "../../msi_common/log/include/log.h"
#include "../../msi_common/include/video_source_utils.h"
#include "../../msi_common/include/fec_utils.h"

#include "iniparser/iniparser.h"

static char* sensorConfigPath = NULL;
static dictionary* sensorConfigDictionary = NULL;
static char searchStr[SEARCH_STRING_LENGTH] = {0};
static const char* tmp = NULL;

/**
 * Set sensor config dictionary
 *
 * @param configPath
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int set_sensor_config_dictionary(char* configPath) {
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "=====>   Set Sensor Config Dictionary   <=====\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "Config path: %s\n", configPath);
    int ret = -1;

    if (configPath == NULL) {
        print_logs_and_name(LL_ERROR, __FILE__, __FUNCTION__, "Config path is NULL !!!\n");
        goto RETURN;
    }

    struct stat info;
    if (stat(configPath, &info) != 0) {
        print_logs_and_name(LL_ERROR, __FILE__, __FUNCTION__, "Config is not exist !!!\n");
        goto RETURN;
    }
    if (!(info.st_mode & S_IFREG)) {
        print_logs_and_name(LL_ERROR, __FILE__, __FUNCTION__, "Config is not a file !!!\n");
        goto RETURN;
    }

    sensorConfigPath = strdup(configPath);
    sensorConfigDictionary = iniparser_load(sensorConfigPath);
    ret = 0;
    print_logs_and_name(LL_SUCCESS, __FILE__, __FUNCTION__,  "Set sensor config dictionary succeeded.\n");

    RETURN:
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "==============================================\n");
    return ret;
}


/**
 * Get sensor config path
 *
 * @param sensorIndex
 *
 * @return [char*]
 */
char* get_sensor_config_path(int sensorIndex) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s%d:%s", SENSOR_CONFIG_ROOT_KEY, sensorIndex, SENSOR_CONFIG_KEY_SENSOR_CONFIG_PATH);
    tmp = iniparser_getstring(sensorConfigDictionary, searchStr, NULL);
    return tmp ? strdup(tmp) : NULL;
}

/**
 * Get autoscene config path
 *
 * @param sensorIndex
 *
 * @return [char*]
 */
char* get_autoscene_config_path(int sensorIndex) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s%d:%s", SENSOR_CONFIG_ROOT_KEY, sensorIndex, SENSOR_CONFIG_KEY_AUTOSCENE_CONFIG_PATH);
    tmp = iniparser_getstring(sensorConfigDictionary, searchStr, NULL);
    return tmp ? strdup(tmp) : NULL;
}

/**
 * Get FEC calibrate path
 *
 * @param sensorIndex
 *
 * @return [char*]
 */
char* get_fec_calibrate_path(int sensorIndex) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s%d:%s", SENSOR_CONFIG_ROOT_KEY, sensorIndex, SENSOR_CONFIG_KEY_FEC_CALIBRATE_PATH);
    tmp = iniparser_getstring(sensorConfigDictionary, searchStr, NULL);
    return tmp ? strdup(tmp) : NULL;
}

/**
 * Get FEC config path
 *
 * @param sensorIndex
 *
 * @return [char*]
 */
char* get_fec_config_path(int sensorIndex) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s%d:%s", SENSOR_CONFIG_ROOT_KEY, sensorIndex, SENSOR_CONFIG_KEY_FEC_CONFIG_PATH);
    tmp = iniparser_getstring(sensorConfigDictionary, searchStr, NULL);
    return tmp ? strdup(tmp) : NULL;
}

/**
 * Get FEC mode
 *
 * @param sensorIndex
 *
 * @return [int]
 */
int get_fec_mode(int sensorIndex) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s%d:%s", SENSOR_CONFIG_ROOT_KEY, sensorIndex, SENSOR_CONFIG_KEY_FEC_MODE);
    return iniparser_getint(sensorConfigDictionary, searchStr, SENSOR_CONFIG_DEFAULT_FEC_MODE);
}

/**
 * Get FEC app type
 *
 * @param sensorIndex
 *
 * @return [int]
 */
int get_fec_app_type(int sensorIndex) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s%d:%s", SENSOR_CONFIG_ROOT_KEY, sensorIndex, SENSOR_CONFIG_KEY_FEC_APP_TYPE);
    return iniparser_getint(sensorConfigDictionary, searchStr, SENSOR_CONFIG_DEFAULT_FEC_APP_TYPE);
}

/**
 * Get sensor width
 *
 * @param sensorIndex
 *
 * @return [int]
 */
int get_sensor_width(int sensorIndex) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s%d:%s", SENSOR_CONFIG_ROOT_KEY, sensorIndex, SENSOR_CONFIG_KEY_WIDTH);
    return iniparser_getint(sensorConfigDictionary, searchStr, SENSOR_CONFIG_DEFAULT_WIDTH);
}

/**
 * Get sensor height
 *
 * @param sensorIndex
 *
 * @return [int]
 */
int get_sensor_height(int sensorIndex) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s%d:%s", SENSOR_CONFIG_ROOT_KEY, sensorIndex, SENSOR_CONFIG_KEY_HEIGHT);
    return iniparser_getint(sensorConfigDictionary, searchStr, SENSOR_CONFIG_DEFAULT_HEIGHT);
}

/**
 * Get sensor ISP rotation type
 *
 * @param sensorIndex
 *
 * @return [int]
 */
int get_sensor_isp_rotation_type(int sensorIndex) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s%d:%s", SENSOR_CONFIG_ROOT_KEY, sensorIndex, SENSOR_CONFIG_KEY_ISP_ROTATION_TYPE);
    return iniparser_getint(sensorConfigDictionary, searchStr, SENSOR_CONFIG_DEFAULT_ISP_ROTATION_TYPE);
}

/**
 * Get encoder number
 *
 * @param sensorIndex
 *
 * @return [int]
 */
int get_encoder_num(int sensorIndex) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s%d:%s", SENSOR_CONFIG_ROOT_KEY, sensorIndex, SENSOR_CONFIG_KEY_ENCODER_NUM);
    return iniparser_getint(sensorConfigDictionary, searchStr, SENSOR_CONFIG_DEFAULT_ENCODER_NUM);
}

/**
 * Get encoder code
 *
 * @param sensorIndex
 * @param encoderIndex
 *
 * @return [int]
 */
int get_encoder_codec(int sensorIndex, int encoderIndex) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s%d_%s%d:%s", SENSOR_CONFIG_ROOT_KEY, sensorIndex, ENCODER_CONFIG_ROOT_KEY, encoderIndex, ENCODER_CONFIG_KEY_CODEC);
    return iniparser_getint(sensorConfigDictionary, searchStr, ENCODER_CONFIG_DEFAULT_CODEC);
}

/**
 * Get encoder width
 *
 * @param sensorIndex
 * @param encoderIndex
 *
 * @return [int]
 */
int get_encoder_width(int sensorIndex, int encoderIndex) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s%d_%s%d:%s", SENSOR_CONFIG_ROOT_KEY, sensorIndex, ENCODER_CONFIG_ROOT_KEY, encoderIndex, ENCODER_CONFIG_KEY_WIDTH);
    return iniparser_getint(sensorConfigDictionary, searchStr, ENCODER_CONFIG_DEFAULT_WIDTH);
}

/**
 * Get encoder height
 *
 * @param sensorIndex
 * @param encoderIndex
 *
 * @return [int]
 */
int get_encoder_height(int sensorIndex, int encoderIndex) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s%d_%s%d:%s", SENSOR_CONFIG_ROOT_KEY, sensorIndex, ENCODER_CONFIG_ROOT_KEY, encoderIndex, ENCODER_CONFIG_KEY_HEIGHT);
    return iniparser_getint(sensorConfigDictionary, searchStr, ENCODER_CONFIG_DEFAULT_HEIGHT);
}

/**
 * Get encoder fps
 *
 * @param sensorIndex
 * @param encoderIndex
 *
 * @return [int]
 */
float get_encoder_fps(int sensorIndex, int encoderIndex) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s%d_%s%d:%s", SENSOR_CONFIG_ROOT_KEY, sensorIndex, ENCODER_CONFIG_ROOT_KEY, encoderIndex, ENCODER_CONFIG_KEY_FPS);
    return (float) iniparser_getdouble(sensorConfigDictionary, searchStr, ENCODER_CONFIG_DEFAULT_FPS);
}

/**
 * Get encoder QP
 *
 * @param sensorIndex
 * @param encoderIndex
 *
 * @return [int]
 */
int get_encoder_qp(int sensorIndex, int encoderIndex) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s%d_%s%d:%s", SENSOR_CONFIG_ROOT_KEY, sensorIndex, ENCODER_CONFIG_ROOT_KEY, encoderIndex, ENCODER_CONFIG_KEY_QP);
    return iniparser_getint(sensorConfigDictionary, searchStr, ENCODER_CONFIG_DEFAULT_QP);
}

/**
 * Get encoder min I QP
 *
 * @param sensorIndex
 * @param encoderIndex
 *
 * @return [int]
 */
int get_encoder_min_i_qp(int sensorIndex, int encoderIndex) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s%d_%s%d:%s", SENSOR_CONFIG_ROOT_KEY, sensorIndex, ENCODER_CONFIG_ROOT_KEY, encoderIndex, ENCODER_CONFIG_KEY_MIN_I_QP);
    return iniparser_getint(sensorConfigDictionary, searchStr, ENCODER_CONFIG_DEFAULT_MIN_I_QP);
}

/**
 * Get encoder max I QP
 *
 * @param sensorIndex
 * @param encoderIndex
 *
 * @return [int]
 */
int get_encoder_max_i_qp(int sensorIndex, int encoderIndex) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s%d_%s%d:%s", SENSOR_CONFIG_ROOT_KEY, sensorIndex, ENCODER_CONFIG_ROOT_KEY, encoderIndex, ENCODER_CONFIG_KEY_MAX_I_QP);
    return iniparser_getint(sensorConfigDictionary, searchStr, ENCODER_CONFIG_DEFAULT_MAX_I_QP);
}

/**
 * Get encoder min P QP
 *
 * @param sensorIndex
 * @param encoderIndex
 *
 * @return [int]
 */
int get_encoder_min_p_qp(int sensorIndex, int encoderIndex) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s%d_%s%d:%s", SENSOR_CONFIG_ROOT_KEY, sensorIndex, ENCODER_CONFIG_ROOT_KEY, encoderIndex, ENCODER_CONFIG_KEY_MIN_P_QP);
    return iniparser_getint(sensorConfigDictionary, searchStr, ENCODER_CONFIG_DEFAULT_MIN_P_QP);
}

/**
 * Get encoder max P QP
 *
 * @param sensorIndex
 * @param encoderIndex
 *
 * @return [int]
 */
int get_encoder_max_p_qp(int sensorIndex, int encoderIndex) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s%d_%s%d:%s", SENSOR_CONFIG_ROOT_KEY, sensorIndex, ENCODER_CONFIG_ROOT_KEY, encoderIndex, ENCODER_CONFIG_KEY_MAX_P_QP);
    return iniparser_getint(sensorConfigDictionary, searchStr, ENCODER_CONFIG_DEFAULT_MAX_P_QP);
}

/**
 * Get encoder bitrate
 *
 * @param sensorIndex
 * @param encoderIndex
 *
 * @return [int]
 */
int get_encoder_bitrate(int sensorIndex, int encoderIndex) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s%d_%s%d:%s", SENSOR_CONFIG_ROOT_KEY, sensorIndex, ENCODER_CONFIG_ROOT_KEY, encoderIndex, ENCODER_CONFIG_KEY_BITRATE);
    return iniparser_getint(sensorConfigDictionary, searchStr, ENCODER_CONFIG_DEFAULT_BITRATE);
}

/**
 * Get encoder GOP
 *
 * @param sensorIndex
 * @param encoderIndex
 *
 * @return [int]
 */
int get_encoder_gop(int sensorIndex, int encoderIndex) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s%d_%s%d:%s", SENSOR_CONFIG_ROOT_KEY, sensorIndex, ENCODER_CONFIG_ROOT_KEY, encoderIndex, ENCODER_CONFIG_KEY_GOP);
    return iniparser_getint(sensorConfigDictionary, searchStr, ENCODER_CONFIG_DEFAULT_GOP);
}

/**
 * Get encoder keep frame ratio
 *
 * @param sensorIndex
 * @param encoderIndex
 *
 * @return [int]
 */
int get_encoder_keep_frame_ratio(int sensorIndex, int encoderIndex) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s%d_%s%d:%s", SENSOR_CONFIG_ROOT_KEY, sensorIndex, ENCODER_CONFIG_ROOT_KEY, encoderIndex, ENCODER_CONFIG_KEY_KEEP_FRAME_RATIO);
    return iniparser_getint(sensorConfigDictionary, searchStr, ENCODER_CONFIG_DEFAULT_KEEP_FRAME_RATIO);
}

/**
 * Get encoder encode buffer size
 *
 * @param sensorIndex
 * @param encoderIndex
 *
 * @return [int]
 */
int get_encoder_encode_buffer_size(int sensorIndex, int encoderIndex) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s%d_%s%d:%s", SENSOR_CONFIG_ROOT_KEY, sensorIndex, ENCODER_CONFIG_ROOT_KEY, encoderIndex, ENCODER_CONFIG_KEY_ENCODE_BUFFER_SIZE);
    return iniparser_getint(sensorConfigDictionary, searchStr, ENCODER_CONFIG_DEFAULT_BUFFER_SIZE);
}

/**
 * Get encoder encode buffer amount
 *
 * @param sensorIndex
 * @param encoderIndex
 *
 * @return [int]
 */
int get_encoder_encode_buffer_amount(int sensorIndex, int encoderIndex) {
    snprintf(searchStr, SEARCH_STRING_LENGTH, "%s%d_%s%d:%s", SENSOR_CONFIG_ROOT_KEY, sensorIndex, ENCODER_CONFIG_ROOT_KEY, encoderIndex, ENCODER_CONFIG_KEY_ENCODE_BUFFER_AMOUNT);
    return iniparser_getint(sensorConfigDictionary, searchStr, ENCODER_CONFIG_DEFAULT_BUFFER_AMOUNT);
}


/**
 * Load sensor config
 *
 * @param sensorInfo
 */
void load_sensor_config(SENSOR_INFO_T sensorInfo[]) {
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "=====>          Load Sensor Config          <=====\n");

    for (int sensorIndex = 0; sensorIndex < MAX_SENSOR_NUM; ++sensorIndex) {
        sensorInfo[sensorIndex].sensorConfig.pszSensorConfigPath = get_sensor_config_path(sensorIndex);
        sensorInfo[sensorIndex].sensorConfig.pszAutoSceneConfigPath = get_autoscene_config_path(sensorIndex);
        sensorInfo[sensorIndex].sensorConfig.pszFecCalibratePath = get_fec_calibrate_path(sensorIndex);
        sensorInfo[sensorIndex].sensorConfig.pszFecConfPath = get_fec_config_path(sensorIndex);
        sensorInfo[sensorIndex].sensorConfig.dwFecMode = get_fec_mode(sensorIndex);
        sensorInfo[sensorIndex].sensorConfig.dwFecAppType = get_fec_app_type(sensorIndex);
        sensorInfo[sensorIndex].width = get_sensor_width(sensorIndex);
        sensorInfo[sensorIndex].height = get_sensor_height(sensorIndex);
        sensorInfo[sensorIndex].ispRotationType = get_sensor_isp_rotation_type(sensorIndex);
        sensorInfo[sensorIndex].encoderNum = get_encoder_num(sensorIndex);

        for (int encoderIndex = 0; encoderIndex < sensorInfo[sensorIndex].encoderNum; ++encoderIndex) {
            sensorInfo[sensorIndex].videoEncoder[encoderIndex].videoEncoderInfo.eCodecType = get_encoder_codec(sensorIndex, encoderIndex);
            sensorInfo[sensorIndex].videoEncoder[encoderIndex].videoEncoderInfo.dwWidth = get_encoder_width(sensorIndex, encoderIndex);
            sensorInfo[sensorIndex].videoEncoder[encoderIndex].videoEncoderInfo.dwHeight = get_encoder_height(sensorIndex, encoderIndex);
            sensorInfo[sensorIndex].videoEncoder[encoderIndex].videoEncoderInfo.fFps = get_encoder_fps(sensorIndex, encoderIndex);
            sensorInfo[sensorIndex].videoEncoder[encoderIndex].videoEncoderInfo.dwQp = get_encoder_qp(sensorIndex, encoderIndex);
            sensorInfo[sensorIndex].videoEncoder[encoderIndex].videoEncoderInfo.dwMinIQp = get_encoder_min_i_qp(sensorIndex, encoderIndex);
            sensorInfo[sensorIndex].videoEncoder[encoderIndex].videoEncoderInfo.dwMaxIQp = get_encoder_max_i_qp(sensorIndex, encoderIndex);
            sensorInfo[sensorIndex].videoEncoder[encoderIndex].videoEncoderInfo.dwMinPQp = get_encoder_min_p_qp(sensorIndex, encoderIndex);
            sensorInfo[sensorIndex].videoEncoder[encoderIndex].videoEncoderInfo.dwMaxPQp = get_encoder_max_p_qp(sensorIndex, encoderIndex);
            sensorInfo[sensorIndex].videoEncoder[encoderIndex].videoEncoderInfo.dwBitrate = get_encoder_bitrate(sensorIndex, encoderIndex);
            sensorInfo[sensorIndex].videoEncoder[encoderIndex].videoEncoderInfo.dwGop = get_encoder_gop(sensorIndex, encoderIndex);
            sensorInfo[sensorIndex].videoEncoder[encoderIndex].videoEncoderInfo.dwKeepRatio = get_encoder_keep_frame_ratio(sensorIndex, encoderIndex);
            sensorInfo[sensorIndex].videoEncoder[encoderIndex].videoEncoderInfo.dwEncodeBufferSize = get_encoder_encode_buffer_size(sensorIndex, encoderIndex);
            sensorInfo[sensorIndex].videoEncoder[encoderIndex].videoEncoderInfo.dwEncodeBufferAmount = get_encoder_encode_buffer_amount(sensorIndex, encoderIndex);
        }
    }

    for (int sensorIndex = 0; sensorIndex < MAX_SENSOR_NUM; ++sensorIndex) {
        print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "\n");
        print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "[ Sensor %d ]\n", sensorIndex);
        print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Sensor configuration path: %s\n", sensorInfo[sensorIndex].sensorConfig.pszSensorConfigPath);
        print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Auto scene configuration path: %s\n", sensorInfo[sensorIndex].sensorConfig.pszAutoSceneConfigPath);
        print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  FEC calibrate path: %s\n", sensorInfo[sensorIndex].sensorConfig.pszFecCalibratePath);
        print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  FEC configuration path: %s\n", sensorInfo[sensorIndex].sensorConfig.pszFecConfPath);
        print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  FEC mode: %d [%s]\n", sensorInfo[sensorIndex].sensorConfig.dwFecMode, fecMethodIntToStr(sensorInfo[sensorIndex].sensorConfig.dwFecMode));
        print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  FEC app type: %d [%s]\n", sensorInfo[sensorIndex].sensorConfig.dwFecAppType, fecAppTypeIntToStr(sensorInfo[sensorIndex].sensorConfig.dwFecAppType));
        print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Width: %d\n", sensorInfo[sensorIndex].width);
        print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Height: %d\n", sensorInfo[sensorIndex].height);
        print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  ISP rotation type: %d\n", sensorInfo[sensorIndex].ispRotationType);
        print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  Encoder number: %d\n", sensorInfo[sensorIndex].encoderNum);

        for (int encoderIndex = 0; encoderIndex < sensorInfo[sensorIndex].encoderNum; ++encoderIndex) {
            print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "\n");
            print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "  [ Video Encoder %d ]\n", encoderIndex);
            print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "    Codec: %d\n", sensorInfo[sensorIndex].videoEncoder[encoderIndex].videoEncoderInfo.eCodecType);
            print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "    Width: %d\n", sensorInfo[sensorIndex].videoEncoder[encoderIndex].videoEncoderInfo.dwWidth);
            print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "    Height: %d\n", sensorInfo[sensorIndex].videoEncoder[encoderIndex].videoEncoderInfo.dwHeight);
            print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "    FPS: %.2f\n", sensorInfo[sensorIndex].videoEncoder[encoderIndex].videoEncoderInfo.fFps);
            print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "    QP: %d\n", sensorInfo[sensorIndex].videoEncoder[encoderIndex].videoEncoderInfo.dwQp);
            print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "    Min IQP: %d\n", sensorInfo[sensorIndex].videoEncoder[encoderIndex].videoEncoderInfo.dwMinIQp);
            print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "    Max IQP: %d\n", sensorInfo[sensorIndex].videoEncoder[encoderIndex].videoEncoderInfo.dwMaxIQp);
            print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "    Min PQP: %d\n", sensorInfo[sensorIndex].videoEncoder[encoderIndex].videoEncoderInfo.dwMinPQp);
            print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "    Max PQP: %d\n", sensorInfo[sensorIndex].videoEncoder[encoderIndex].videoEncoderInfo.dwMaxPQp);
            print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "    Bitrate: %d\n", sensorInfo[sensorIndex].videoEncoder[encoderIndex].videoEncoderInfo.dwBitrate);
            print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "    GOP: %d\n", sensorInfo[sensorIndex].videoEncoder[encoderIndex].videoEncoderInfo.dwGop);
            print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "    Keep frame ratio: %d\n", sensorInfo[sensorIndex].videoEncoder[encoderIndex].videoEncoderInfo.dwKeepRatio);
            print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "    Encode buffer size: %d\n", sensorInfo[sensorIndex].videoEncoder[encoderIndex].videoEncoderInfo.dwEncodeBufferSize);
            print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "    Encode buffer amount: %d\n", sensorInfo[sensorIndex].videoEncoder[encoderIndex].videoEncoderInfo.dwEncodeBufferAmount);
        }
    }
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "==================================================\n");
}
