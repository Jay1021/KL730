////
//// Created by meimei on 2025/9/3.
////
//
//#ifndef SDK_USER_POST_PROCESS_YOLOV8_H
//#define SDK_USER_POST_PROCESS_YOLOV8_H
//
//#include "ncpu_gen_struct.h"
//#include "user_utils.h"
//
//#define EX_MAX_YOLO_V8_HEAD_NUM                 (3)                                                                 /**< 最大特征图层数 */
//#define EX_MAX_YOLO_V8_DFL_BIN_NUM              (16)                                                                /**< DFL分布编码的bin数量 */                                                           /**< 最大边界框数量 */
//#define EX_BOXES_MAX_NUM                        (500)
//
///**
// * @brief 定义YOLOv8后处理配置
// */
//typedef struct {
//    float                           prob_thresh;                                                                    /**< 概率阈值 */
//    float                           nms_thresh;                                                                     /**< NMS阈值 */
//    uint32_t                        max_detection;                                                                  /**< 最大检测框数量 */
//    uint32_t                        max_detection_per_class;                                                        /**< 每类最大检测框数量 */
//    ex_nms_mode_t                   nms_mode;                                                                       /**< NMS模式, 请参考ex_nms_mode_t */
//    uint16_t                        head_num;                                                                       /**< 特征图层数量; 0 < head_num <= 3 */
//    uint32_t                        strides[EX_MAX_YOLO_V8_HEAD_NUM];                                               /**< 特征图步长数组 */
//} ex_yolo_v8_post_proc_config_t;
//
///**
// * @brief describe a object detection result information
// */
//struct ex_object_detection_result_s {
//    uint32_t class_count;                                                                                           /**< total class count */
//    uint32_t box_count;                                                                                             /**< total box count */
//    struct ex_bounding_box_s boxes[EX_BOXES_MAX_NUM];                                                               /**< found bounding boxes */
//};
//
///**
// * @brief YOLOv8 INT8量化模型后处理函数
// */
//int user_post_yolov8_int8(int model_id, struct kdp_image_s *image_p);
//
//
//
//#endif //SDK_USER_POST_PROCESS_YOLOV8_H
