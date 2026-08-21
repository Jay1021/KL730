//
// Created by meimei on 2025/7/14.
//

#ifndef SDK_VIDEO_SOURCE_UTILS_H
#define SDK_VIDEO_SOURCE_UTILS_H

#include "video_encoder_utils.h"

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
#include "../../../../vtcs_root_leipzig/include/vmf/video_encoder.h"
#include "../../../../vtcs_root_leipzig/include/vmf/video_encoder_output_srb.h"
#include "../../../../vtcs_root_leipzig/include/vmf/video_encoder_output_scm.h"
#include "../../../../modules/msgbroker/msg_broker.h"



// VOC
// #include <sync_shared_memory.h>
// #include <ssm_info.h>
// #include <video_display.h>
// #include <video_buf.h>

#include "../../../../vtcs_root_leipzig/include/util/sync_shared_memory.h"
#include "../../../../vtcs_root_leipzig/include/vmf/ssm_info.h"
#include "../../../../vtcs_root_leipzig/include/vmf/video_display.h"
#include "../../../../vtcs_root_leipzig/include/vmf/video_buf.h"



//#define SENSOR_COUNT                2
#define MAX_ENCODER_NUM               2
#define VSRC_PIN                    "vsrc"                  //! video source pin
#define VENC_OUTPUT_PIN             "venc_srb"              //! video encode output pin
#define VENC_CMD_FIFO               "/tmp/venc/c0/command.fifo"


/****************************************************/
/**              Sensor Information                **/
/****************************************************/
typedef struct {
    //! Sensor config
    FEC_INIT_T sensorConfig;

    //! Source
    VMF_VSRC_HANDLE_T* g_ptVsrcHandle;
    int width;
    int height;
    char vsrcPin[16];

    //! Bind
    VMF_BIND_CONTEXT_T* g_ptBind;

    //! Layout
    VMF_LAYOUT_T g_tLayout;

    //! ISP rotation
    int ispRotationType;

    //! Encode
    int encoderNum;
    VIDEO_ENCODER_T videoEncoder[MAX_ENCODER_NUM];

    //! SSM Reader
    char ssmPinName[32];
    ssm_handle_t *ptSsmHandle;
} SENSOR_INFO_T;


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
int init_video_source(SENSOR_INFO_T* sensorInfo, int sensorVencPinNumber, unsigned int eisEnable, void* initCallback);

/**
 * Release video source
 *
 * @param sensorInfo
 */
void release_video_source(SENSOR_INFO_T* sensorInfo);

/**
 * Initialize bind
 *
 * @param sensorInfo
 *
  * @return [int]  0: Success
  *               -1: Fail
 */
int init_bind(SENSOR_INFO_T* sensorInfo);

/**
 * Release bind
 *
 * @param sensorInfo
 */
void release_bind(SENSOR_INFO_T* sensorInfo);

///**
// * Initialize output SRB (Synchronous Ring Buffer)
// *
// * @param pcName
// * @param bufNumber
// * @param bufSize
// * @param pptVencOutputSRB
// *
//  * @return [int]  0: Success
//  *               -1: Fail
// */
//int init_output_srb(const char* pcName, unsigned int bufNumber, unsigned int bufSize, VMF_VENC_OUT_SRB_T** pptVencOutputSRB);



#endif //SDK_VIDEO_SOURCE_UTILS_H
