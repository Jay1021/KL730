//
// Created by meimei on 2025/12/1.
//

#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <float.h>
#include <sys/time.h>

#include "include/msi_yolo_v8_post_process.h"
#include "../../log/include/log.h"

#include "base.h"
#include "ipc.h"
#include "kdpio.h"
#include "user_post_mem_manager.h"


/****************************************************/
/**            MSI YOLO v8 Local Values            **/
/****************************************************/
struct msi_yolo_v8_post_globals_s* msi_yolo_v8_gp       = NULL;
static float prob_threshold                             = DEFAULT_PROBABILITY_THRESHOLD;
static float iou_threshold                              = DEFAULT_IOU_THRESHOLD;
static uint32_t max_detection_box                       = DEFAULT_MAX_YOLO_V8_DETECT_BOX;
static uint32_t max_detection_box_per_class             = DEFAULT_MAX_YOLO_V8_DETECT_BOX_PER_CLASS;
static ex_nms_mode_t nms_mode                           = DEFAULT_NMS_MODE;
static uint32_t default_strides[MSI_YOLO_V8_HEAD_NUM]   = {8, 16, 32};
static uint32_t strides[MSI_YOLO_V8_HEAD_NUM]           = {0};


/**
 * @param x
 * @return
 */
float fast_exp(float x) {
    union {
        uint32_t i;
        float f;
    } v;
    v.i = (12102203.1616540672 * x + 1064807160.56887296);
    return v.f;
}

/**
 * Fast sigmoid
 *
 * @param x
 *
 * @return [float]
 */
float fast_sigmoid(float x) {
    return 1.0f / (1.0f + fast_exp(-x));
}

/**
 * MSI YOLO v8 int8 post process
 *
 * @param model_id
 * @param image_p
 *
 * @return [int]
 */
int msi_yolo_v8_int8_post_process(int model_id, struct kdp_image_s *image_p) {
    (void)model_id;

    /* get pre-processing configuration */
    msi_yolo_v8_post_process_config_t *yolo_pre_post_proc_config = (msi_yolo_v8_post_process_config_t *)POSTPROC_PARAMS_P(image_p);

    /* set post-processing parameters */
    if (yolo_pre_post_proc_config->prob_thresh > 0)
        prob_threshold = yolo_pre_post_proc_config->prob_thresh;
    else
        prob_threshold = DEFAULT_PROBABILITY_THRESHOLD;

    if (yolo_pre_post_proc_config->nms_thresh > 0)
        iou_threshold = yolo_pre_post_proc_config->nms_thresh;
    else
        iou_threshold = DEFAULT_IOU_THRESHOLD;

    if (yolo_pre_post_proc_config->max_detection > 0)
    {
        max_detection_box = yolo_pre_post_proc_config->max_detection;
        if (max_detection_box > MAX_YOLO_V8_DETECT_CANDIDATE_BOX)
            max_detection_box = MAX_YOLO_V8_DETECT_CANDIDATE_BOX;
    }
    else
        max_detection_box = DEFAULT_MAX_YOLO_V8_DETECT_BOX;

    if (yolo_pre_post_proc_config->max_detection_per_class > 0)
    {
        max_detection_box_per_class = yolo_pre_post_proc_config->max_detection_per_class;
        if (max_detection_box_per_class > DEFAULT_MAX_YOLO_V8_DETECT_BOX_PER_CLASS)
            max_detection_box_per_class = DEFAULT_MAX_YOLO_V8_DETECT_BOX_PER_CLASS;
    }
    else
        max_detection_box_per_class = DEFAULT_MAX_YOLO_V8_DETECT_BOX_PER_CLASS;

    if (EX_NMS_MODE_END > yolo_pre_post_proc_config->nms_mode)
        nms_mode = yolo_pre_post_proc_config->nms_mode;
    else
        nms_mode = DEFAULT_NMS_MODE;

    if (yolo_pre_post_proc_config->head_num > 0 && yolo_pre_post_proc_config->head_num <= MSI_YOLO_V8_HEAD_NUM)
    {
        memcpy(strides, yolo_pre_post_proc_config->strides, sizeof(uint32_t) * yolo_pre_post_proc_config->head_num);
    }
    else
    {
        memcpy(strides, default_strides, sizeof(default_strides));
    }

    /* get result buffer */
    struct msi_yolo_v8_ex_object_detection_result_s *result = (struct msi_yolo_v8_ex_object_detection_result_s *)(POSTPROC_RESULT_MEM_ADDR(image_p));

    /* initialize working buffer */
    msi_yolo_v8_gp = (struct msi_yolo_v8_post_globals_s*)ex_get_gp((void**)&msi_yolo_v8_gp, sizeof(struct msi_yolo_v8_post_globals_s));

    /* initialize variables */
    int inputW = DIM_INPUT_COL(image_p, 0);
    int inputH = DIM_INPUT_ROW(image_p, 0);
    int mapSize[YOLO_V8_HEAD_NUM][2] = {
            {inputH / strides[0], inputW / strides[0]},
            {inputH / strides[1], inputW / strides[1]},
            {inputH / strides[2], inputW / strides[2]}
    };

    /* generate mesh grid coordinates */
    int gridIndex = 0;
    for (int index = 0; index < YOLO_V8_HEAD_NUM; ++index) {
        int mapH = mapSize[index][0];
        int mapW = mapSize[index][1];
        for (int i = 0; i < mapH; ++i) {
            for (int j = 0; j < mapW; ++j) {
                msi_yolo_v8_gp->meshgrid[gridIndex++] = (float)j + 0.5f;
                msi_yolo_v8_gp->meshgrid[gridIndex++] = (float)i + 0.5f;
            }
        }
    }

    /* process output nodes */
    ngs_tensor_t *tensor_reg = NULL;
    ngs_tensor_t *tensor_cls = NULL;
    ngs_quantization_parameters_v1_t *reg_quantization_parameters = NULL;
    ngs_quantization_parameters_v1_t *cls_quantization_parameters = NULL;
    float reg_scale = 0, cls_scale = 0;
    uint32_t scalar_index_list[4];
    uint32_t scalar_index_list_len = 4;

    gridIndex = 0;
    int good_box_count = 0;
    int class_num = 0;

    /* declare timing variables */
    // static uint64_t total_time_us = 0;
    // static uint32_t time_count = 0;
    // struct timeval start_time, end_time;

    for (int idx = 0; idx < YOLO_V8_HEAD_NUM; idx++) {

        /* 獲取回歸和分類輸出 */
        if ((int)POSTPROC_OUTPUT_NUM(image_p) < (idx * 2 + 2)) {
            print_logs(LL_ERROR, true, "[%s] Not enough output nodes for MSI YOLOv8\n", __FUNCTION__);
            goto FUNC_OUT;
        }

        if (ex_get_output_tensor(image_p, idx * 2, &tensor_reg) ||
            ex_get_output_tensor(image_p, idx * 2 + 1, &tensor_cls)) {
            print_logs(LL_ERROR, true, "[%s] Failed to get output tensor\n", __FUNCTION__);
            goto FUNC_OUT;
        }

        /* 獲取量化參數 */
        reg_quantization_parameters = ex_get_tensor_quantization_parameters_v1(tensor_reg);
        cls_quantization_parameters = ex_get_tensor_quantization_parameters_v1(tensor_cls);

        if ((NULL == reg_quantization_parameters) || (NULL == cls_quantization_parameters)) {
            print_logs(LL_ERROR, true, "[%s] Failed to get quantization parameters\n", __FUNCTION__);
            goto FUNC_OUT;
        }

        /* 確保量化類型是浮點型標度量化 */
        if ((NGS_DTYPE_FLOAT32 != reg_quantization_parameters->quantized_fixed_point_descriptor[0].scale_dtype) ||
            (NGS_DTYPE_FLOAT32 != cls_quantization_parameters->quantized_fixed_point_descriptor[0].scale_dtype)) {
            print_logs(LL_ERROR, true, "[%d] Error: only support float32 scale quantization params\n", __FUNCTION__);
            goto FUNC_OUT;
        }

        float reg_div = ex_pow2(reg_quantization_parameters->quantized_fixed_point_descriptor[0].radix);
        float cls_div = ex_pow2(cls_quantization_parameters->quantized_fixed_point_descriptor[0].radix);

        reg_scale = 1.0f / (reg_div * reg_quantization_parameters->quantized_fixed_point_descriptor[0].scale.scale_float32);
        cls_scale = 1.0f / (cls_div * cls_quantization_parameters->quantized_fixed_point_descriptor[0].scale.scale_float32);

        /* 獲取類別數 */
        int *cls_shape = ex_get_tensor_shape(tensor_cls);
        if (NULL == cls_shape) {
            print_logs(LL_ERROR, true, "[%s] Failed to get cls tensor shape\n", __FUNCTION__);
            goto FUNC_OUT;
        }
        class_num = cls_shape[1];

        /* 計算快速過濾的閾值 */
        float prob_threshold_int8 = prob_threshold / cls_scale;

        /* 獲取特徵圖尺寸 */
        int mapH = mapSize[idx][0];
        int mapW = mapSize[idx][1];

        /* 遍歷特徵圖的每個點 */
        for (int h = 0; h < mapH; h++) {
            for (int w = 0; w < mapW; w++) {
                int8_t max_cls_int8 = -128;
                int max_score_class = 0;

                /* 計算基礎偏移量 - 這是h和w固定時的起始位置 */
                int32_t base_offset = 0;
                ngs_tensor_shape_info_v2_t *shape_info = &(tensor_cls->tensor_shape_info.tensor_shape_info_data.v2);

                /* 設置h和w的索引 */
                scalar_index_list[0] = 0;  // batch索引固定為0
                scalar_index_list[1] = 0;  // 先把類別設為0，後面會更新
                scalar_index_list[2] = h;
                scalar_index_list[3] = w;

                /* 計算h和w對應的基礎偏移量 */
                base_offset += scalar_index_list[0] * shape_info->stride_npu[0];
                base_offset += scalar_index_list[2] * shape_info->stride_npu[2];
                base_offset += scalar_index_list[3] * shape_info->stride_npu[3];

                /* 根據不同的記憶體佈局調整計算方式 */
                if (DRAM_FMT_1W16C8B == tensor_cls->data_layout) {
                    int8_t *base_ptr = (int8_t *)tensor_cls->base_pointer;

                    /* 批量處理16類為一組 */
                    for (int cl_base = 0; cl_base < class_num; cl_base += 16) {
                        int group_offset = base_offset + (cl_base >> 4) *
                                                         (shape_info->stride_npu[0] * shape_info->shape[0] - 16);

                        /* 處理這個組中的所有類別 */
                        int limit = (cl_base + 16 <= class_num) ? 16 : (class_num - cl_base);
                        for (int i = 0; i < limit; i++) {
                            int cl = cl_base + i;
                            int8_t val = base_ptr[group_offset + i];

                            if (val > max_cls_int8) {
                                max_cls_int8 = val;
                                max_score_class = cl;
                            }
                        }
                    }
                }
                else if (DRAM_FMT_16W1C8B == tensor_cls->data_layout) {
                    /* 16W1C8B布局直接記憶體訪問實現 */
                    int8_t *base_ptr = (int8_t *)tensor_cls->base_pointer;

                    for (int cl = 0; cl < class_num; cl++) {
                        int offset = base_offset + cl * shape_info->stride_npu[1];
                        int8_t val = base_ptr[offset];

                        if (val > max_cls_int8) {
                            max_cls_int8 = val;
                            max_score_class = cl;
                        }
                    }
                }
                else if (DRAM_FMT_RAW8B == tensor_cls->data_layout) {
                    /* RAW8B布局直接記憶體訪問實現 */
                    int8_t *base_ptr = (int8_t *)tensor_cls->base_pointer;

                    for (int cl = 0; cl < class_num; cl++) {
                        int offset = base_offset + cl * shape_info->stride_npu[1];
                        int8_t val = base_ptr[offset];

                        if (val > max_cls_int8) {
                            max_cls_int8 = val;
                            max_score_class = cl;
                        }
                    }
                }
                else if (DRAM_FMT_1W16C8B_CH_COMPACT == tensor_cls->data_layout) {
                    /* 1W16C8B_CH_COMPACT布局直接記憶體訪問實現 */
                    int8_t *base_ptr = (int8_t *)tensor_cls->base_pointer;

                    for (int cl = 0; cl < class_num; cl++) {
                        int ch_group = cl >> 4;         // 除以16，獲取通道組
                        int ch_offset = cl & 0xF;       // 模16，獲取組內偏移
                        int group_stride = shape_info->stride_npu[1] * 16;
                        int offset = base_offset + ch_group * group_stride + ch_offset;

                        int8_t val = base_ptr[offset];

                        if (val > max_cls_int8) {
                            max_cls_int8 = val;
                            max_score_class = cl;
                        }
                    }
                }
                else {
                    /* 對於未知布局，保留原始函數調用作為備用方案 */
                    for (int cl = 0; cl < class_num; cl++) {
                        scalar_index_list[1] = cl;
                        int8_t *val_ptr = ex_get_scalar_int8(tensor_cls, scalar_index_list, scalar_index_list_len);
                        if (val_ptr && (*val_ptr > max_cls_int8)) {
                            max_cls_int8 = *val_ptr;
                            max_score_class = cl;
                        }
                    }
                }

                /* 快速過濾：檢查最大值是否超過閾值 */
                if (max_cls_int8 <= prob_threshold_int8) {
                    gridIndex += 2;
                    continue;
                }

                /* 只對最大值執行浮點轉換和sigmoid */
                float cls_max = ex_do_div_scale_optim((float)max_cls_int8, cls_scale);

                /* 使用快速sigmoid近似替代標準sigmoid */
                cls_max = fast_sigmoid(cls_max);

                /* 如果得分高于閾值，處理邊界框 */
                if (cls_max > prob_threshold) {
                    /* DFL解碼 - 使用直接記憶體訪問 */
                    ngs_tensor_shape_info_v2_t *reg_shape_info = &(tensor_reg->tensor_shape_info.tensor_shape_info_data.v2);
                    int8_t *reg_base_ptr = (int8_t *)tensor_reg->base_pointer;

                    /* 計算回歸張量的基礎偏移量 */
                    int32_t reg_base_offset = 0;
                    reg_base_offset += 0 * reg_shape_info->stride_npu[0]; // batch=0
                    reg_base_offset += h * reg_shape_info->stride_npu[2];
                    reg_base_offset += w * reg_shape_info->stride_npu[3];

                    for (int lc = 0; lc < 4; lc++) {
                        float sfsum = 0.0f;
                        float locval = 0.0f;

                        /* 預先計算每個坐標的DFL bin偏移量 */
                        int lc_base_offset = lc * YOLO_V8_DFL_BIN_NUM;

                        /* 獲取此坐標所有DFL bin的值並計算總和 */
                        for (int df = 0; df < YOLO_V8_DFL_BIN_NUM; df++) {
                            int bin_idx = lc_base_offset + df;
                            int8_t reg_val_int8;

                            /* 根據不同的記憶體布局計算偏移量 */
                            if (DRAM_FMT_1W16C8B == tensor_reg->data_layout) {
                                /* 1W16C8B布局特定的計算 */
                                int group_offset = reg_base_offset + (bin_idx >> 4) *
                                                                     (reg_shape_info->stride_npu[0] * reg_shape_info->shape[0] - 16);
                                reg_val_int8 = reg_base_ptr[group_offset + (bin_idx & 0xF)];
                            }
                            else if (DRAM_FMT_16W1C8B == tensor_reg->data_layout) {
                                /* 16W1C8B布局特定的計算 */
                                reg_val_int8 = reg_base_ptr[reg_base_offset + bin_idx * reg_shape_info->stride_npu[1]];
                            }
                            else if (DRAM_FMT_RAW8B == tensor_reg->data_layout) {
                                /* RAW8B布局的計算 */
                                reg_val_int8 = reg_base_ptr[reg_base_offset + bin_idx * reg_shape_info->stride_npu[1]];
                            }
                            else if (DRAM_FMT_1W16C8B_CH_COMPACT == tensor_reg->data_layout) {
                                /* 1W16C8B_CH_COMPACT布局的計算 */
                                int ch_group = bin_idx >> 4;  // 除以16，獲取通道組
                                int ch_offset = bin_idx & 0xF; // 模16，獲取組內偏移
                                int group_stride = reg_shape_info->stride_npu[1] * 16;
                                reg_val_int8 = reg_base_ptr[reg_base_offset + ch_group * group_stride + ch_offset];
                            }
                            else {
                                /* 對於未知布局，回退到原始方法 */
                                scalar_index_list[0] = 0;
                                scalar_index_list[1] = bin_idx;
                                scalar_index_list[2] = h;
                                scalar_index_list[3] = w;
                                int8_t *val_ptr = ex_get_scalar_int8(tensor_reg, scalar_index_list, scalar_index_list_len);
                                reg_val_int8 = val_ptr ? *val_ptr : 0;
                            }

                            /* 反量化和指數計算 */
                            float reg_val = ex_do_div_scale_optim((float)reg_val_int8, reg_scale);
                            float locvaltemp = expf(reg_val);
                            msi_yolo_v8_gp->regdeq[df] = locvaltemp;
                            sfsum += locvaltemp;
                        }

                        /* 計算加權平均 */
                        for (int df = 0; df < YOLO_V8_DFL_BIN_NUM; df++) {
                            float locvaltemp = msi_yolo_v8_gp->regdeq[df] / sfsum;
                            locval += locvaltemp * df;
                        }

                        msi_yolo_v8_gp->regdfl[lc] = locval;
                    }

                    /* 計算邊界框坐標 */
                    float x_center = msi_yolo_v8_gp->meshgrid[gridIndex];
                    float y_center = msi_yolo_v8_gp->meshgrid[gridIndex + 1];

                    float x1 = (x_center - msi_yolo_v8_gp->regdfl[0]) * strides[idx];
                    float y1 = (y_center - msi_yolo_v8_gp->regdfl[1]) * strides[idx];
                    float x2 = (x_center + msi_yolo_v8_gp->regdfl[2]) * strides[idx];
                    float y2 = (y_center + msi_yolo_v8_gp->regdfl[3]) * strides[idx];

                    /* 限制坐標範圍 */
                    x1 = (x1 < 0) ? 0 : x1;
                    y1 = (y1 < 0) ? 0 : y1;
                    x2 = (x2 > inputW) ? inputW : x2;
                    y2 = (y2 > inputH) ? inputH : y2;

                    /* 添加到候選框列表 */
                    if (x1 < x2 && y1 < y2 && good_box_count < MAX_YOLO_V8_DETECT_CANDIDATE_BOX) {
                        msi_yolo_v8_gp->boxes[good_box_count].x1 = x1;
                        msi_yolo_v8_gp->boxes[good_box_count].y1 = y1;
                        msi_yolo_v8_gp->boxes[good_box_count].x2 = x2;
                        msi_yolo_v8_gp->boxes[good_box_count].y2 = y2;
                        msi_yolo_v8_gp->boxes[good_box_count].score = cls_max;
                        msi_yolo_v8_gp->boxes[good_box_count].class_num = max_score_class;
                        good_box_count++;
                    }
                }

                gridIndex += 2;
            }
        }
    }

    /* 執行NMS */
    result->box_count = ex_nms_bbox(msi_yolo_v8_gp->boxes,
                                    msi_yolo_v8_gp->result_tmp_s,
                                    class_num,
                                    good_box_count,
                                    max_detection_box,
                                    max_detection_box_per_class,
                                    result->boxes,
                                    prob_threshold,
                                    iou_threshold,
                                    nms_mode);


    /* 將檢測框坐標映射回原始圖像 */
    for (int i = 0; i < (int)result->box_count; i++)
        ex_remap_bbox(image_p, &result->boxes[i], 0);

    FUNC_OUT:
    ex_free_gp((void**) &msi_yolo_v8_gp);

    /* 輸出後處理完成日誌 */
    // printf("[YOLOv8] post process done, return %d detection results\n", result->box_count);

    return result->box_count * sizeof(struct ex_bounding_box_s);
}
