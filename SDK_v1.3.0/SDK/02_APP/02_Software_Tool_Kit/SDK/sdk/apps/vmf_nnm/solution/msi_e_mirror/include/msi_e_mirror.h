//
// Created by meimei on 2025/12/3.
//

#ifndef SDK_MSI_E_MIRROR_H
#define SDK_MSI_E_MIRROR_H

#include "e_mirror_utils.h"
#include "warning_area_utils.h"
#include "line_utils.h"
#include "../config/include/warning_area_config_utils.h"
#include "../../fec/fec_api.h"
#include "../../msi_common/include/video_source_utils.h"
#include "../../msi_common/include/nnm_model_utils.h"
#include "../../msi_common/include/video_display_voc_utils.h"
#include "../../msi_common/include/location_utils.h"
#include "../../msi_common/models/include/msi_model_utils.h"
#include "../../msi_record/include/msi_record.h"


/****************************************************/
/**             Default Config (MSI)               **/
/****************************************************/
#define DEFAULT_MSI_VERBOSE                 0


/****************************************************/
/**                   Speaker                      **/
/****************************************************/
#define DEFAULT_SPEAKER_ENABLE              1
#define DEFAULT_SPEAKER_VOLUME_LEVEL        2


/****************************************************/
/**                    Screen                      **/
/****************************************************/
#define DEFAULT_SCREEN_AUTO_DIMMING         0
#define DEFAULT_SCREEN_BRIGHTNESS_LEVEL     0


/****************************************************/
/**            Default Config (Sensor)             **/
/****************************************************/
#define DEFAULT_FEC_MODE                    0
#define DEFAULT_FEC_APP_TYPE                0
#define DEFAULT_SENSOR_WIDTH                1920
#define DEFAULT_SENSOR_HEIGHT               1080
#define DEFAULT_SENSOR_ISP_ROTATION_TYPE    0
#define DEFAULT_SENSOR_ENCODER_NUM          0
#define DEFAULT_SENSOR_RESIZE_WIDTH         1920
#define DEFAULT_SENSOR_RESIZE_HEIGHT        1080
#define DEFAULT_SENSOR_CROP_START_X         0
#define DEFAULT_SENSOR_CROP_START_Y         0
#define DEFAULT_SENSOR_CROP_WIDTH            1920
#define DEFAULT_SENSOR_CROP_HEIGHT           1080
#define DEFAULT_SENSOR_VOC_START_X          0
#define DEFAULT_SENSOR_VOC_START_Y          0


/****************************************************/
/**            Default Config (Encoder)            **/
/****************************************************/
#define DEFAULT_ENCODER_NUM                 0
#define DEFAULT_ENCODER_CODEC_TYPE          1
#define DEFAULT_ENCODER_WIDTH               1920
#define DEFAULT_ENCODER_HEIGHT              1080
#define DEFAULT_ENCODER_FPS                 25.0
#define DEFAULT_ENCODER_QP                  25
#define DEFAULT_ENCODER_MIN_I_QP            10
#define DEFAULT_ENCODER_MAX_I_QP            50
#define DEFAULT_ENCODER_MIN_P_QP            10
#define DEFAULT_ENCODER_MAX_P_QP            50
#define DEFAULT_ENCODER_BITRATE             2000000
#define DEFAULT_ENCODER_GOP                 50
#define DEFAULT_ENCODER_KEEP_FRAME_RATIO    0
#define DEFAULT_ENCODER_BUFFER_SIZE         6291456
#define DEFAULT_ENCODER_BUFFER_AMOUNT       3


/****************************************************/
/**              Default Config (NNM)              **/
/****************************************************/
#define DEFAULT_MODEL_ID                    211
#define DEFAULT_JOB_ID                      11
#define DEFAULT_INFERENCE_WIDTH             640
#define DEFAULT_INFERENCE_HEIGHT            640
#define DEFAULT_CONFIDENCE_THRESHOLD        0.5
#define DEFAULT_NMS_THRESHOLD               0.5
#define DEFAULT_INFERENCE_SENSOR_NUM        1


/****************************************************/
/**              Default Config (VOC)              **/
/****************************************************/
#define DEFAULT_VOC_ID                      0
#define DEFAULT_VOC_FORMAT                  "YM12"
#define DEFAULT_VOC_WIDTH                   1920
#define DEFAULT_VOC_HEIGHT                  720
#define DEFAULT_VOC_FRAME_MODE              0               // VMF_VDISP_FRAME_NORMAL
#define DEFAULT_VOC_CANVAS_WIDTH            1920
#define DEFAULT_VOC_CANVAS_HEIGHT           720
#define DEFAULT_VOC_CANVAS_BACKGROUND_YUV   "16,128,128"
#define DEFAULT_VOC_PIP_ENABLE              0
#define DEFAULT_VOC_PIP_FORMAT              "AR24"
#define DEFAULT_VOC_PIP_WIDTH               1920
#define DEFAULT_VOC_PIP_HEIGHT              720
#define DEFAULT_VOC_PIP_START_X             0
#define DEFAULT_VOC_PIP_START_Y             0


/****************************************************/
/**        Default Config (Dividing Line)          **/
/****************************************************/
#define DEFAULT_DIVIDING_LINE_X             0
#define DEFAULT_DIVIDING_LINE_Y             1276
#define DEFAULT_DIVIDING_LINE_WIDTH         720
#define DEFAULT_DIVIDING_LINE_HEIGHT        10
#define DEFAULT_DIVIDING_LINE_YUV_COLOR     "195,137,89"


/****************************************************/
/**      Default Config (Vehicle Rear Line)        **/
/****************************************************/
#define DEFAULT_VEHICLE_REAR_LINE_X             0
#define DEFAULT_VEHICLE_REAR_LINE_Y             906
#define DEFAULT_VEHICLE_REAR_LINE_WIDTH         272
#define DEFAULT_VEHICLE_REAR_LINE_HEIGHT        8
#define DEFAULT_VEHICLE_REAR_LINE_YUV_COLOR     "93,75,242"


/****************************************************/
/**        Default Config (Distance Line)          **/
/****************************************************/
#define DEFAULT_DISTANCE_10M_LINE_X             0
#define DEFAULT_DISTANCE_10M_LINE_Y             596
#define DEFAULT_DISTANCE_10M_LINE_WIDTH         168
#define DEFAULT_DISTANCE_10M_LINE_HEIGHT        6
#define DEFAULT_DISTANCE_10M_LINE_YUV_COLOR     "128,55,218"
#define DEFAULT_DISTANCE_15M_LINE_X             0
#define DEFAULT_DISTANCE_15M_LINE_Y             544
#define DEFAULT_DISTANCE_15M_LINE_WIDTH         168
#define DEFAULT_DISTANCE_15M_LINE_HEIGHT        4
#define DEFAULT_DISTANCE_15M_LINE_YUV_COLOR     "163,35,193"
#define DEFAULT_DISTANCE_20M_LINE_X             0
#define DEFAULT_DISTANCE_20M_LINE_Y             500
#define DEFAULT_DISTANCE_20M_LINE_WIDTH         168
#define DEFAULT_DISTANCE_20M_LINE_HEIGHT        2
#define DEFAULT_DISTANCE_20M_LINE_YUV_COLOR     "213,7,157"



/****************************************************/
/**             Sensor Use Information             **/
/****************************************************/
typedef struct {
    int resizeWidth;
    int resizeHeight;
    int cropStartX;
    int cropStartY;
    int cropWidth;
    int cropHeight;
    int vocStartX;
    int vocStartY;
} SENSOR_USE_INFO_T;


///****************************************************/
///**               Line Information                 **/
///****************************************************/
//typedef struct {
//    void* buffer;       //! line buffer
//
//    int x;              //! line start x
//    int y;              //! line start y
//    int width;          //! line width
//    int height;         //! line height
//    unsigned char yuvColor[3];   //! line yuv color
//} LINE_INFO_T;


/****************************************************/
/**        E Mirror Model Result Information       **/
/****************************************************/
typedef struct {
    int classNumber;
    Box box;
    float source;
    WARNING_AREA_LEVEL warningAreaLevel;
} E_MIRROR_MODEL_BOX_INFO_T;


/****************************************************/
/**        E Mirror Model Result Information       **/
/****************************************************/
typedef struct {
    int classCount;
    int boxCount;
    E_MIRROR_MODEL_BOX_INFO_T boxes[MSI_MODEL_BOX_MAX];
} E_MIRROR_MODEL_RESULT_INFO_T;


/****************************************************/
/**                    Config                      **/
/****************************************************/
#define MAX_SENSOR_NUM      2
typedef struct {
    //! MSI
    E_MIRROR_SIDE mirrorSide;                           //! E mirror side
    unsigned int verbose;                               //! Logcat verbose level

    //! Speaker
    int speakerEnable;                                  //! Speaker enable
    int speakerVolumeLevel;                             //! Speaker volume level

    //! Screen
    int autoDimming;                                    //! Screen auto dimming
    int screenBrightnessLevel;                          //! Screen brightness level

    //! Sensor
    SENSOR_INFO_T sensorInfo[MAX_SENSOR_NUM];           //! Sensor information
    SENSOR_USE_INFO_T sensorUseInfo[MAX_SENSOR_NUM];    //! Sensor use information

    //! NNM Model
    NNM_MODEL_INFO_T nnmModelInfo;                      //! Model information
    unsigned int getImageBufMode;                       //! 0: block mode 1: non-block mode
    unsigned int inferenceSensorNum;                    //! Use sensor number for inference
    char* inferenceSsmName;                             //! Name of Nnm source SSM name

    //! VOC
    VOC_INFO_T vocInfo;                                 //! Video display information

    //! Dividing Line
    LINE_INFO_T dividingLine;

    //! Vehicle Rear Line
    LINE_INFO_T vehicleRearLine;

    //! Distance Line
    LINE_INFO_T distanceLine10m;
    LINE_INFO_T distanceLine15m;
    LINE_INFO_T distanceLine20m;

} CONFIG_INFO_T;


/****************************************************/
/**          MSI Record Client Context             **/
/****************************************************/
typedef struct {
    const char             *uid;
    int                     socketId;
    uint32_t                requestId;
    MSI_RECORD_SOCKET_RES_T lastRes;
} MSI_RECORD_CLIENT_CTX_T;


/**
 * Close MSI E Mirror
 * Releases all allocated resources and stops all running threads and services.
 */
void close_msi_e_mirror();


#endif //SDK_MSI_E_MIRROR_H
