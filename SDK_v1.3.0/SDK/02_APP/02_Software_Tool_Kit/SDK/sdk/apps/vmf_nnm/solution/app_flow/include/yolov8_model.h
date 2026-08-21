//
// Created by meimei on 2025/9/3.
//

#ifndef SDK_YOLOV8_MODEL_H
#define SDK_YOLOV8_MODEL_H

#define YOLO_V8_MODEL_JOB_ID                            4000
#define YOLO_BOX_MAX                                    100     /**< maximum number of bounding boxes for Yolo models */
#define YOLO_V8_MODEL_ID                                32769

#include "kp_struct.h"

// post-proc config data struct shared for setting or getting
typedef struct
{
    /* header stamp is necessary for data transfer between host and device */
    kp_inference_header_stamp_t header_stamp;
    uint32_t set_or_get; // get = 0, set = 1
    uint32_t model_id;
    uint32_t param_size;
    uint8_t param_data[200]; // contains kp_app_yolo_post_proc_config_*** body

} __attribute__((aligned(4))) yolo_v8_post_proc_config_t;

/**
 * @brief describe a yolo output result after post-processing
 */
typedef struct
{
    uint32_t class_count;                  /**< total class count */
    uint32_t box_count;                    /**< boxes of all classes */
    kp_bounding_box_t boxes[YOLO_BOX_MAX]; /**< box information */
} __attribute__((aligned(4))) yolo_v8_result_t;

typedef struct
{
    /* header stamp is necessary for data transfer between host and device */
    kp_inference_header_stamp_t header_stamp;

    uint32_t width;
    uint32_t height;
} __attribute__((aligned(4))) yolo_v8_inf_single_model_header_t;

// result (header + data) for 'Kneron APP Yolo Inference'
typedef struct
{
    /* header stamp is necessary for data transfer between host and device */
    kp_inference_header_stamp_t header_stamp;
    yolo_v8_result_t yolo_result;
} __attribute__((aligned(4))) yolo_v8_inf_single_model_result_t;

/**
 * YOLO v8 model
 * @param job_id
 * @param num_input_buf
 * @param inf_input_buf_list
 */
void yolov8_model(int job_id, int num_input_buf, void **inf_input_buf_list);

void yolov8_destroy();

#endif //SDK_YOLOV8_MODEL_H
