/*
 * User Post Processing function for YOLOv8
 *
 * Copyright (C) 2023 Kneron, Inc. All rights reserved.
 *
 */
#ifndef USER_POST_PROCESS_YOLOV8_H
#define USER_POST_PROCESS_YOLOV8_H

#include "ncpu_gen_struct.h"
#include "user_utils.h"
#include "user_post_process_yolov5.h"

#define EX_MAX_YOLO_V8_HEAD_NUM                 (3)                                                                 /**< 最大特征图层数 */
#define EX_MAX_YOLO_V8_DFL_BIN_NUM              (16)                                                                /**< DFL分布编码的bin数量 */                                                           /**< 最大边界框数量 */

/**
 * @brief 定义YOLOv8后处理配置
 */
typedef struct {
    float                           prob_thresh;                                                                    /**< 概率阈值 */
    float                           nms_thresh;                                                                     /**< NMS阈值 */
    uint32_t                        max_detection;                                                                  /**< 最大检测框数量 */
    uint32_t                        max_detection_per_class;                                                        /**< 每类最大检测框数量 */
    ex_nms_mode_t                   nms_mode;                                                                       /**< NMS模式, 请参考ex_nms_mode_t */
    uint16_t                        head_num;                                                                       /**< 特征图层数量; 0 < head_num <= 3 */
    uint32_t                        strides[EX_MAX_YOLO_V8_HEAD_NUM];                                               /**< 特征图步长数组 */
} ex_yolo_v8_post_proc_config_t;

/**
 * @brief YOLOv8 INT8量化模型后处理函数
 */
int user_post_yolov8_int8(int model_id, struct kdp_image_s *image_p);

#endif