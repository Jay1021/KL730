//
// Created by meimei on 2025/7/14.
//

#include "include/video_source_utils.h"
#include "log/include/log.h"
#include "include/isp_utils.h"

// video source
#include "../fec/fec_api.h"
// #include <video_source.h>
// #include <video_bind.h>
// #include <video_encoder.h>
// #include <video_encoder_output_srb.h>
// #include <video_encoder_output_scm.h>
// #include <msgbroker/msg_broker.h>

#include "../../../../vtcs_root_leipzig/include/vmf/video_source.h"
#include "../../../../vtcs_root_leipzig/include/vmf/video_bind.h"
#include "../../../../vtcs_root_leipzig/include/vmf/video_encoder_output_scm.h"


/****************************************************************/
/**                        Video Source                        **/
/****************************************************************/
/**
 * Initialize video source
 * @param sensorInfo
 * @param sensorVencPinNumber
 * @param eisEnable
 * @param initCallback
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int init_video_source(SENSOR_INFO_T* sensorInfo, int sensorVencPinNumber, unsigned int eisEnable, void* initCallback) {
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "[%s] =====>   Initialize video source   <=====\n", __FUNCTION__);

    int ret = 0;
    VMF_VSRC_INITOPT_T tVsrcInitOpt;
    VMF_VSRC_FRONTEND_CONFIG_T tVsrcFrontendConfig;
    memset(&tVsrcInitOpt, 0, sizeof(VMF_VSRC_INITOPT_T));
    memset(&tVsrcFrontendConfig, 0, sizeof(VMF_VSRC_FRONTEND_CONFIG_T));

    // vsrc venc pin
    snprintf(sensorInfo->vsrcPin, 16, "%s_%d", VSRC_PIN, sensorVencPinNumber);
    print_logs(LL_INFO, true, "[%s] VSRC VENC pin: %s\n", __FUNCTION__, sensorInfo->vsrcPin);

    // load fec config
    ret = loadFECConfig(&sensorInfo->sensorConfig, &tVsrcFrontendConfig);
    if (ret == 0) {
        print_logs(LL_SUCCESS, true, "[%s] Load FEC config succeeded.\n", __FUNCTION__);
    } else {
        print_logs(LL_ERROR, true, "[%s] Load FEC config failed (%d) !!!\n", __FUNCTION__, ret);
        goto RETURN;
    }

    tVsrcFrontendConfig.tFecInitConfig.eFecMethod = VMF_FEC_METHOD_GTR;
    tVsrcFrontendConfig.dwSensorConfigCount = 1;
    tVsrcFrontendConfig.apszSensorConfig[0] = sensorInfo->sensorConfig.pszSensorConfigPath;

    tVsrcInitOpt.eAppMode = VMF_VSRC_APP_MODE_NORMAL;
    tVsrcInitOpt.dwFrontConfigCount = 1;
    tVsrcInitOpt.ptFrontConfig = &tVsrcFrontendConfig;
    tVsrcInitOpt.pszAutoSceneConfig = sensorInfo->sensorConfig.pszAutoSceneConfigPath;
    tVsrcInitOpt.pszOutPinPrefix = sensorInfo->vsrcPin;
    tVsrcInitOpt.fnInitCallback = initCallback;
    tVsrcInitOpt.pszResourceDir = "./Resource/";
    tVsrcInitOpt.tEngConfig.dwIspMode = VMF_ISP_MODE_FEC;
    tVsrcInitOpt.tEngConfig.dwIfpOutDataType = 1;
    tVsrcInitOpt.tEngConfig.dwIspOutDataType = 1;

    // initialize video source
    sensorInfo->g_ptVsrcHandle = VMF_VSRC_Init(&tVsrcInitOpt);
    if (sensorInfo->g_ptVsrcHandle) {
        print_logs(LL_SUCCESS, true, "[%s] Initialize video source [VMF_VSRC_Init] succeeded.\n", __FUNCTION__);
    } else {
        print_logs(LL_ERROR, true, "[%s] Initialize video source [VMF_VSRC_Init] failed !!!\n", __FUNCTION__);
        ret = -1;
        goto RETURN;
    }

    // start video source
    ret = VMF_VSRC_Start(sensorInfo->g_ptVsrcHandle, NULL);
    if (ret == 0) {
        print_logs(LL_SUCCESS, true, "[%s] Start video source [VMF_VSRC_Start] succeeded.\n", __FUNCTION__);
    } else {
        print_logs(LL_ERROR, true, "[%s] Start video source [VMF_VSRC_Start] failed (%d) !!!\n", __FUNCTION__, ret);
        goto RETURN;
    }

    // setup fec mode
    // 一定要 setup fec mode 不然不會有 isp memory (vsrc_x_0)
    ret = setup_fec_mode(sensorInfo->g_ptVsrcHandle,
                         &sensorInfo->g_tLayout,
                         (FEC_MODE)sensorInfo->sensorConfig.dwFecMode,
                         eisEnable);
    if (ret == 0) {
        print_logs(LL_SUCCESS, true, "[%s] Setup fec mode to %d [%s] succeeded.\n",
                   __FUNCTION__, sensorInfo->sensorConfig.dwFecMode, fec_mode_to_string(sensorInfo->sensorConfig.dwFecMode));
    } else {
        print_logs(LL_ERROR, true, "[%s] Setup fec mode to %d [%s] failed (%d) !!!\n",
                   __FUNCTION__, sensorInfo->sensorConfig.dwFecMode, fec_mode_to_string(sensorInfo->sensorConfig.dwFecMode), ret);
        goto RETURN;
    }

    // set isp rotation
    if (sensorInfo->ispRotationType != 0) {
        print_logs(LL_INFO, true, "[%s] Set ISP rotation type: %d\n", __FUNCTION__, sensorInfo->ispRotationType);
        ret = set_isp_rotation(sensorInfo->g_ptVsrcHandle, sensorInfo->ispRotationType);
        if (ret == 0) {
            print_logs(LL_SUCCESS, true, "[%s] Set ISP rotation succeeded.\n", __FUNCTION__);
        } else {
            print_logs(LL_ERROR, true, "[%s] Set ISP rotation failed (%d) !!!\n", __FUNCTION__, ret);
        }
    }

    RETURN:
    print_logs(LL_INFO, true, "=========================================\n");
    return ret;
}


/**
 * Release video source
 *
 * @param sensorInfo
 */
void release_video_source(SENSOR_INFO_T* sensorInfo) {
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "[%s] =====>   Release video source   <=====\n", __FUNCTION__);

    if (sensorInfo->g_ptVsrcHandle) {
        int ret = VMF_VSRC_Stop(sensorInfo->g_ptVsrcHandle);
        if (ret == 0) print_logs(LL_SUCCESS, true, "[%s] Stop video source [VMF_VSRC_Stop] succeeded.\n", __FUNCTION__);
        else print_logs(LL_ERROR, true, "[%s] Stop video source [VMF_VSRC_Stop] failed (%d) !!!\n", __FUNCTION__, ret);

        ret = VMF_VSRC_Release(sensorInfo->g_ptVsrcHandle);
        if (ret == 0) print_logs(LL_SUCCESS, true, "[%s] Release video source [VMF_VSRC_Release] succeeded.\n", __FUNCTION__);
        else print_logs(LL_ERROR, true, "[%s] Release video source [VMF_VSRC_Release] failed (%d) !!!\n", __FUNCTION__, ret);
    } else {
        print_logs(LL_ERROR, true, "[%s] g_ptVsrcHandle is null.\n", __FUNCTION__);
    }

    // release fec config
    releaseFECConfig();

    print_logs(LL_INFO, true, "[%s] ======================================\n", __FUNCTION__);
}


/****************************************************************/
/**                            Bind                            **/
/****************************************************************/
/**
 * Initialize bind
 *
 * @param sensorInfo
 *
  * @return [int]  0: Success
  *               -1: Fail
 */
int init_bind(SENSOR_INFO_T* sensorInfo) {
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "[%s] =====>   Initialize bind <=====\n", __FUNCTION__);

    int ret = 0;
    VMF_BIND_INITOPT_T tBindOpt;
    memset(&tBindOpt, 0, sizeof(VMF_BIND_INITOPT_T));

    tBindOpt.dwSrcOutputIndex = 0;
    tBindOpt.ptSrcHandle = sensorInfo->g_ptVsrcHandle;
    tBindOpt.pfnQueryFunc = (VMF_BIND_QUERY_FUNC) VMF_VSRC_GetInfo;
    tBindOpt.pfnIspFunc = (VMF_BIND_CONFIG_ISP_FUNC) VMF_VSRC_ConfigISP;

    sensorInfo->g_ptBind = VMF_BIND_Init(&tBindOpt);
    if (sensorInfo->g_ptBind) {
        print_logs(LL_SUCCESS, true, "[%s] Initialize bind [VMF_BIND_Init] succeeded.\n", __FUNCTION__);
    } else {
        print_logs(LL_ERROR, true, "[%s] Initialize bind [VMF_BIND_Init] failed !!!\n", __FUNCTION__);
        ret = -1;
    }

    print_logs(LL_INFO, true, "[%s] ===============================\n", __FUNCTION__);
    return ret;
}

/**
 * Release bind
 *
 * @param sensorInfo
 */
void release_bind(SENSOR_INFO_T* sensorInfo) {
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "[%s] =====>   Release  bind   <=====\n", __FUNCTION__);

    if (sensorInfo->g_ptBind) {
        int ret = VMF_BIND_Release(sensorInfo->g_ptBind);
        if (ret == 0) {
            print_logs(LL_SUCCESS, true, "[%s] Release bind [VMF_BIND_Release] succeeded.\n", __FUNCTION__);
        } else {
            print_logs(LL_ERROR, true, "[%s] Release bind [VMF_BIND_Release] failed (%d) !!!\n", __FUNCTION__, ret);
        }
    }
    else
        print_logs(LL_ERROR, true, "[%s] g_ptBind is null.\n", __FUNCTION__);

    print_logs(LL_INFO, true, "[%s] ===============================\n", __FUNCTION__);
}
