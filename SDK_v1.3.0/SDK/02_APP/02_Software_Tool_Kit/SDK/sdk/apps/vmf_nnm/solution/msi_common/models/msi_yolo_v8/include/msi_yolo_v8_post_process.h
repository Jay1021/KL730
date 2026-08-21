//
// Created by meimei on 2025/12/1.
//

#ifndef SDK_MSI_YOLO_V8_POST_PROCESS_H
#define SDK_MSI_YOLO_V8_POST_PROCESS_H

#include "user_utils.h"

/****************************************************/
/**               Local Define Values              **/
/****************************************************/
#define DEFAULT_PROBABILITY_THRESHOLD               (0.6)                       /**< default probability threshold */
#define DEFAULT_IOU_THRESHOLD                       (0.45)                      /**< default IoU threshold */
#define DEFAULT_MAX_YOLO_V8_DETECT_BOX              (500)                       /**< default maximum detection box count */
#define DEFAULT_MAX_YOLO_V8_DETECT_BOX_PER_CLASS    (500)                       /**< default maximum detection box count per class */
#define DEFAULT_NMS_MODE                            (EX_NMS_MODE_SINGLE_CLASS)  /**< default NMS mode */
#define MAX_YOLO_V8_DETECT_CANDIDATE_BOX            (500)                       /**< maximum candidate box count */
#define YOLO_V8_HEAD_NUM                            (3)                         /**< YOLOv8 detection head count */
#define YOLO_V8_DFL_BIN_NUM                         (16)                        /**< number of DFL bins */
#define UNPASS_SCORE                                (-999.0f)                   /**< score for filtering boxes */
#define MSI_YOLO_V8_HEAD_NUM                        (3)


/****************************************************/
/**            MSI YOLO v8 Post Globals            **/
/****************************************************/
struct msi_yolo_v8_post_globals_s {
    struct ex_bounding_box_s boxes[MAX_YOLO_V8_DETECT_CANDIDATE_BOX];           /**< candidate box buffer */
    struct ex_bounding_box_s result_tmp_s[MAX_YOLO_V8_DETECT_CANDIDATE_BOX];    /**< temporary buffer */
    float meshgrid[YOLO_V8_HEAD_NUM * 160 * 160 * 2];                           /**< mesh grid buffer */
    float regdfl[4];                                                            /**< DFL decoding buffer */
    float regdeq[YOLO_V8_DFL_BIN_NUM];                                          /**< DFL decoding equalization buffer */
};


/****************************************************/
/**         MSI YOLO v8 Post-Process Config        **/
/****************************************************/
typedef struct {
    float prob_thresh;
    float nms_thresh;
    uint32_t max_detection;
    uint32_t max_detection_per_class;
    ex_nms_mode_t nms_mode;
    uint16_t head_num;
    uint32_t strides[MSI_YOLO_V8_HEAD_NUM];
} msi_yolo_v8_post_process_config_t;


/****************************************************/
/**    [EX] MSI YOLO v8 Object Detection Result    **/
/****************************************************/
struct msi_yolo_v8_ex_object_detection_result_s {
    uint32_t class_count;                                                                                           /**< total class count */
    uint32_t box_count;                                                                                             /**< total box count */
    struct ex_bounding_box_s boxes[DEFAULT_MAX_YOLO_V8_DETECT_BOX];                                                               /**< found bounding boxes */
};


/****************************************************/
/**         MSI YOLO v8 Post-Process Header        **/
/****************************************************/
typedef struct {
    kp_inference_header_stamp_t header_stamp;

    uint32_t set_or_get; // get = 0, set = 1
    uint32_t model_id;
    uint32_t param_size;
    uint8_t param_data[200]; // contains kp_app_yolo_post_proc_config_*** body
} __attribute__((aligned(4))) msi_yolo_v8_post_process_header_t;


/**
 * MSI YOLO v8 int8 post process
 *
 * @param model_id
 * @param image_p
 *
 * @return [int]
 */
int msi_yolo_v8_int8_post_process(int model_id, struct kdp_image_s *image_p);

#endif //SDK_MSI_YOLO_V8_POST_PROCESS_H
