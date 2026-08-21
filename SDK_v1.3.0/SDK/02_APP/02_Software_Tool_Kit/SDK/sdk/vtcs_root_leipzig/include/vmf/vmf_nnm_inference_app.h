
/*
 *******************************************************************************
 *  Copyright (c) 2010-2022 VATICS(KNERON) Inc. All rights reserved.
 *
 *  +-----------------------------------------------------------------+
 *  | THIS SOFTWARE IS FURNISHED UNDER A LICENSE AND MAY ONLY BE USED |
 *  | AND COPIED IN ACCORDANCE WITH THE TERMS AND CONDITIONS OF SUCH  |
 *  | A LICENSE AND WITH THE INCLUSION OF THE THIS COPY RIGHT NOTICE. |
 *  | THIS SOFTWARE OR ANY OTHER COPIES OF THIS SOFTWARE MAY NOT BE   |
 *  | PROVIDED OR OTHERWISE MADE AVAILABLE TO ANY OTHER PERSON. THE   |
 *  | OWNERSHIP AND TITLE OF THIS SOFTWARE IS NOT TRANSFERRED.        |
 *  |                                                                 |
 *  | THE INFORMATION IN THIS SOFTWARE IS SUBJECT TO CHANGE WITHOUT   |
 *  | ANY PRIOR NOTICE AND SHOULD NOT BE CONSTRUED AS A COMMITMENT BY |
 *  | VATICS(KNERON) INC.                                             |
 *  +-----------------------------------------------------------------+
 *
 *******************************************************************************
 */
/**
 * @file        vmf_nnm_inference_app.h
 * @brief       for kdp2 fw only - inference structures and functions
 *
 * @copyright   Copyright (c) 2022 Kneron Inc. All rights reserved.
 */

#ifndef VMF_NNM_INFERENCE_H
#define VMF_NNM_INFERENCE_H
#include "kp_struct.h"
#include "ncpu_gen_struct.h"

typedef kp_inf_crop_box_t                       VMF_NNM_INF_CROP_BOX_T;
typedef ngs_tensor_shape_info_t                 VMF_NNM_MODEL_TENSOR_INFO_T;
typedef ngs_tensor_shape_info_data_t            VMF_NNM_MODEL_TENSOR_INFO_DATA_T;
typedef ngs_tensor_shape_info_v1_t              VMF_NNM_MODEL_TENSOR_INFO_V1_T;
typedef ngs_tensor_shape_info_v2_t              VMF_NNM_MODEL_TENSOR_INFO_V2_T;
typedef ngs_quantization_parameters_t           VMF_NNM_MODEL_QUANTIZATION_PARAMETERS_T;
typedef ngs_quantization_parameters_v1_t        VMF_NNM_MODEL_QUANTIZATION_PARAMETERS_V1_T;
typedef ngs_quantized_fixed_point_descriptor_t  VMF_NNM_MODEL_QUANTIZED_FIXED_POINT_DESCRIPTOR_T;
typedef ngs_scale_t                             VMF_NNM_MODEL_SCALE_T;
typedef ngs_dtype_t                             VMF_NNM_MODEL_DTYPE_T;

/**
 * @brief prototype for inference entry callback function
 *
 * @param[in] num_input_buf number of input buffer in list
 * @param[in] inf_input_buf_list transmitted from host SW = list of (header + image, input buffer for inference)
 *
 */
typedef void (*VMF_NNM_INFERENCE_APP_CALLBACK_T)(int num_input_buf, void **inf_input_buf_list);

/**
 * @brief prototype for inference result callback function
 *
 * @param[out] status used to indicate execution status, refer to KP_API_RETURN_CODE.
 * @param[out] inf_result_buf used to carry inference result back to host SW = header + inference result (from ncpu/npu)
 * @param[out] ncpu_result_buf post-processing result buffer done by ncpu
 *
 */
typedef void (*VMF_NNM_INFERENCE_APP_RESULT_CALLBACK_T)(int status, void *inf_result_buf, int inf_result_buf_size, void *ncpu_result_buf);

/**
 * @brief prototype for pre-process function
 * @param[in] image_p KDP image structure
 * @param[in] index index of input data
 */
typedef int (*VMF_NNM_INFERENCE_PRE_PROC_FUNC_T)(struct kdp_image_s *image_p, uint32_t index);

/**
 * @brief prototype for post-process function
 * @param[in] model_id model id
 * @param[in] pKdpImage KDP image structure
 */
typedef int (*VMF_NNM_INFERENCE_POST_PROC_FUNC_T)(int model_id, kdp_image_t *pKdpImage);

typedef struct
{
    int32_t pad_top;    /**< padding pixel number at the top of image */
    int32_t pad_bottom; /**< padding pixel number at the bottom of image */
    int32_t pad_left;   /**< padding pixel number at the left of image */
    int32_t pad_right;  /**< padding pixel number at the right of image */
} VMF_NNM_PAD_VALUE_T;

/**
 * @brief structure of image and pre process info
 */
typedef struct
{
    void *image_buf;                    /**< image buffer address */
    uint32_t image_width;               /**< width in pixel */
    uint32_t image_height;              /**< height in pixel */
    uint32_t image_channel;             /**< channel count */
    uint32_t image_resize;              /**< for resize image, part of pre-process, kp_resize_mode_t */
    uint32_t image_padding;             /**< for padding image, part of pre-process, kp_padding_mode_t */
    uint32_t image_format;              /**< for color space conversion, part of pre-process, kp_image_format_t */
    uint32_t image_norm;                /**< for data normalization, part of pre-process, kp_normalize_mode_t */
    uint32_t image_rotation;            /**< for data rotation, part of pre-process, kp_rotation_mode_t */
    bool enable_crop;                   /**< if true then 'crop_area' should be set */
    VMF_NNM_INF_CROP_BOX_T crop_area;   /**< inference cropping area */
    VMF_NNM_PAD_VALUE_T *pad_value;     /**< pad_value for ncpu/npu pre-processing */

    bool bypass_pre_proc;               /**< if true, then all pre-process will be ignored */
    uint32_t image_buf_size;            /**< only used for bypass pre-process */
} VMF_NNM_IMG_PRE_PROC_T;

/**
 * @brief inference configuration
 */
typedef struct
{
    /* input */
    int num_image;                                                  /**< number of available images in image_list */
    VMF_NNM_IMG_PRE_PROC_T image_list[MAX_INPUT_NODE_COUNT];        /**< list of images and pre process info */
    int model_id;                                                   /**< target inference model ID */
    bool enable_raw_output;                                         /**< should be true if ncpu does not do post-process */

    /* parallel control */
    bool enable_parallel;                                           /**< only works for single model and post-process in ncpu */
    VMF_NNM_INFERENCE_APP_RESULT_CALLBACK_T result_callback;        /**< callback function for parallel mode */

    /* buffers */
    int inf_result_buf_size;                                        /**< size of inf_result_buf */
    void *inf_result_buf;                                           /**< works for enable_parallel=true to carry it back to user callback function */
    void *ncpu_result_buf;                                          /**< for ncpu/npu to output, if enable_parallel=true, it will be passed to 'VMF_INFERENCE_APP_RESULT_CALLBACK_T' */
    void *pre_proc_config;                                          /**< user define data for ncpu/npu pre-processing configuration */
    void *post_proc_config;                                         /**< user define data for ncpu/npu post-processing configuration */

    /* pre/post process function */
    VMF_NNM_INFERENCE_PRE_PROC_FUNC_T pre_proc_func;                /**< user define pre-processing function */
    VMF_NNM_INFERENCE_POST_PROC_FUNC_T post_proc_func;              /**< user define post-processing function, only works when enable_raw_output is false */

    /* mystery operation related */
    void *mystery_user_data;                                        /**< user define data for mystery op function */

    /* inference priority */
    uint32_t priority;                                              /**< user define inference priority (range: [0, (INT32_MAX - 1)]), and the inference task with the lowest priority value is processed first */
} VMF_NNM_INFERENCE_APP_CONFIG_T;

/**
 * @brief configuration of one time IE execution
 */
typedef struct
{
    unsigned char* src_buffer_addr;     /**< src image virtual address */
    uint32_t src_buffer_size;           /**< src image buffer size */
    uint32_t src_format;                /**< for color space conversion, part of pre-process, kp_image_format_t */
    uint32_t src_width;                 /**< src image width in pixel */
    uint32_t src_height;                /**< src image height in pixel */

    unsigned char* dst_buffer_addr;           /**< dst image virtual address */
    uint32_t dst_buffer_size;           /**< dst image buffer size */
    uint32_t dst_format;                /**< for color space conversion, part of pre-process, kp_image_format_t */
    uint32_t dst_width;                 /**< dst image width in pixel */
    uint32_t dst_height;                /**< dst image height in pixel */
    uint32_t dst_angle;                 /**< dst image angle */

    bool enable_crop;                   /**< if true then 'crop_area' should be set */
    VMF_NNM_INF_CROP_BOX_T crop_area;   /**< inference cropping area */

    uint32_t image_resize;              /**< for resize image, part of pre-process, kp_resize_mode_t */
    uint32_t image_padding;             /**< for padding image, part of pre-process, kp_padding_mode_t */
    uint32_t image_norm;                /**< for data normalization, part of pre-process, kp_normalize_mode_t */
} VMF_NNM_IE_CONFIG_T;

/**
 * @brief a basic descriptor for a input/output node in model
 */
typedef struct
{
    uint32_t                                    index;                      /**< index of node */
    uint32_t                                    data_layout;                /**< npu memory layout */
    VMF_NNM_MODEL_TENSOR_INFO_T                 tensor_shape_info;          /**< tensor shape information of node */
    VMF_NNM_MODEL_QUANTIZATION_PARAMETERS_T     quantization_parameters;    /**< quantization of node */
} VMF_NNM_MODEL_TENSOR_DESCRIPTOR_T;

/**
 * @brief Model NPU target
 */
typedef enum {
    VMF_NNM_MODEL_NPU_TARGET_KL520 = 0,     /**< This nef should run on KL520 */
    VMF_NNM_MODEL_NPU_TARGET_KL720,         /**< This nef should run on KL720 */
    VMF_NNM_MODEL_NPU_TARGET_KL530,         /**< This nef should run on KL530 */
    VMF_NNM_MODEL_NPU_TARGET_KL730,         /**< This nef should run on KL730 */
    VMF_NNM_MODEL_NPU_TARGET_KL630,         /**< This nef should run on KL630 */
    VMF_NNM_MODEL_NPU_TARGET_KL540,         /**< This nef should run on KL540 */
} VMF_NNM_MODEL_NPU_TARGET;

/**
 * @brief Model encrytion Mode
 */
typedef enum {
    VMF_NNM_MODEL_EMC_None = 0,             /**< No Encrytion */
    VMF_NNM_MODEL_EMC_CUSTOM,               /**< Encrytion with Custom Key */
    VMF_NNM_MODEL_EMC_KNNum,                /**< Encrytion with Kn Number */
} VMF_NNM_MODEL_ENC_MODE;

/**
 * @brief shape information version for tensors.
 */
typedef enum
{
    VMF_NNM_MODEL_TENSOR_SHAPE_INFO_VERSION_UNKNOWN = 0,    /**< unknow version */
    VMF_NNM_MODEL_TENSOR_SHAPE_INFO_VERSION_1,              /**< version 1 - for KL520, KL720 and KL630 */
    VMF_NNM_MODEL_TENSOR_SHAPE_INFO_VERSION_2               /**< version 2 - for KL730 */
} VMF_NNM_MODEL_TENSOR_INFO_VERSION_T;

/**
 * @brief quantization parameters version for tensors.
 */
typedef enum
{
    VMF_NNM_MODEL_QUANTIZATION_PARAMS_VERSION_UNKNOWN = 0,  /**< unknow version */
    VMF_NNM_MODEL_QUANTIZATION_PARAMS_VERSION_1             /**< version 1 - for KL520, KL720, KL630 and KL730 */
} VMF_NNM_MODEL_QUANTIZATION_PARAMETERS_VERSION_T;

/**
 * @brief Structure for model schema version
 */
typedef struct
{
    uint32_t major_num;             /**< major number of version */
    uint32_t minor_num;             /**< minor number of version */
    uint32_t revision_num;          /**< revision number of version */
} VMF_NNM_MODEL_SCHEMA_VERSION;

/**
 * @brief Structure for NEF header
 */
typedef struct
{
    char *platform;                                 /**< target platform */
    VMF_NNM_MODEL_NPU_TARGET target;                /**< model NPU target */

    uint32_t crc;                                   /**< crc of the NEF */
    uint32_t uuid;                                  /**< uuid of the NEF */
    uint32_t kn_number;                             /**< kn number of specific device */
    VMF_NNM_MODEL_ENC_MODE ency_mode;               /**< encrytion mode of this NEF */

    char *compiler_version;                         /**< compiler version */
    char *toolchain_version;                        /**< toolchain version */
    VMF_NNM_MODEL_SCHEMA_VERSION schema_version;    /**< schema version */

    char *solution_id;                              /**< solution id */
    char *solution_tag;                             /**< solution tag */
} VMF_NNM_MODEL_NEF_HEADER;

/**
 * @brief Data Type
 */
typedef enum {
    VMF_NNM_DATA_UNKNOW = 0,
    VMF_NNM_DATA_INT8,
    VMF_NNM_DATA_INT16,
    VMF_NNM_DATA_INT32,
    VMF_NNM_DATA_INT64,
    VMF_NNM_DATA_UINT8,
    VMF_NNM_DATA_UINT16,
    VMF_NNM_DATA_UINT32,
    VMF_NNM_DATA_UINT64,
    VMF_NNM_DATA_FLOAT,
    VMF_NNM_DATA_BFLOAT16,
    VMF_NNM_DATA_DOUBLE
} VMF_NNM_DATA_TYPE;

/**
 * @brief Mystery Attricute Structure
 */
typedef struct {
    char *name;                 /**< Attribue Data Name */

    size_t shape_len;           /**< Length of Shape in sizeof(int) */
    int *shape;                 /**< Shape of Data Value */

    VMF_NNM_DATA_TYPE type;     /**< Data Type of Values */
    size_t value_len;           /**< Length of Values in bytes */
    void *values;               /**< Attribute Data Values */
} VMF_NNM_MYSTERY_ATTRIBUTE_T;

/**
 * @brief Mystery Input/Output Param structure
 *
 */
typedef struct {
    char *name;                 /**< name of param */
    void *data;                 /**< ptr of data (fixed point) */

    size_t shape_len;           /**< number of shape (usaully 4, max 50) */
    int shape[50];              /**< shape of data, [batch, channel, height, width] for 4 dim */

    size_t valid_data_len;      /**< number of valid data */
    size_t aligned_data_len;    /**< number of data after aligned*/

    uint32_t format;            /**< format of data arrangement */

    size_t quant_len;           /**< number of scale and radix */
    float *scale_p;             /**< scales of data (size = number of channel) */
    int8_t *radix_p;            /**< radixes of input data (size = number of channel) */
} VMF_NNM_MYSTERY_PARAM_T;

/**
 * @brief prototype for mystery op function
 * @param[in] input_list list of input data
 * @param[in] input_len number of input data
 * @param[in] output_list list of output data
 * @param[in] output_len number of output data
 * @param[in] working_buf ptr of working buffer
 * @param[in] working_buf_size size of working buffer
 * @param[in] attribute_list list of attribute
 * @param[in] attribute_len number of attribute
 * @param[in/out] mystery_user_data user defined data
 */
typedef int (* VMF_NNM_MYSTERY_FUNC)(VMF_NNM_MYSTERY_PARAM_T *input_list, size_t input_len,
                                     VMF_NNM_MYSTERY_PARAM_T *output_list, size_t output_len,
                                     void *working_buf, size_t working_buf_size,
                                     VMF_NNM_MYSTERY_ATTRIBUTE_T *attribute_list, size_t attribute_len,
                                     void *mystery_user_data);

/**
 * @brief mystery op structure
 */
typedef struct {
    char *mystery_op_type;      /**< mystery op type */
    VMF_NNM_MYSTERY_FUNC func;  /**< mystery function ptr */
} VMF_NNM_MYSTERY_OP_T;

/**
 * @brief setting round-robin scheduling for inference threads (if not set this config, it will use time-sharing scheduling)
 *
 * @param[in] enable setting round-robin scheduling (must setting before VMF_NNM_Inference_App_Init())
 * @return int refer to KP_API_RETURN_CODE in kp_struct.h
 *
 */
int VMF_NNM_Inference_App_Pthread_Scheduler_Rr_Setting(bool enable);

/**
 * @brief initialize all components for inference
 *
 * @param[in] app_entry entry function for application
 * @return int refer to KP_API_RETURN_CODE in kp_struct.h
 *
 */
int VMF_NNM_Inference_App_Init(VMF_NNM_INFERENCE_APP_CALLBACK_T app_entry);

/**
 * @brief destroy all components for inference
 * @return int refer to KP_API_RETURN_CODE in kp_struct.h
 *
 */
int VMF_NNM_Inference_App_Destroy(void);

/**
 * @brief do one inference, result_callback works only while enable_parallel = true
 *
 * @param[in] inf_config desired inference configuration
 *
 * @return refer to KP_API_RETURN_CODE in kp_struct.h
 */
int VMF_NNM_Inference_App_Execute(VMF_NNM_INFERENCE_APP_CONFIG_T *inf_config);

/**
 * @brief Increase the number of inference task buffer to fit flexible usage of application
 *
 * @param num_of_task_buffer total number of inference task buffer
 * @return int refer to KP_API_RETURN_CODE in kp_struct.h
 */
int VMF_NNM_Inference_App_Increase_Task_Buffer(uint32_t num_of_task_buffer);

/**
 * @brief Register Customized mystery op functions
 *
 * @param mystery_func_table_size number of functions to be register
 * @param mystery_func_table table of mystery op functions
 */
void VMF_NNM_Inference_App_Register_Mystery_Func(size_t mystery_func_table_size, VMF_NNM_MYSTERY_OP_T *mystery_func_table);

/**
 * @brief Convert fixed point data to floating point data
 *
 * @param input_data input fixed point data structure
 * @param output_data output floating point data
 * @return uint32_t number of output floating point data
 */
uint32_t VMF_NNM_Mystery_Fixed_Point_to_Floating_Point(VMF_NNM_MYSTERY_PARAM_T *input_data, float *output_data);

/**
 * @brief Convert floating point data to fixed point data
 *
 * @param input_data inpt floating point data
 * @param output_data output fixed point data structure
 */
void VMF_NNM_Mystery_Floating_Point_to_Fixed_Point(float *input_data, VMF_NNM_MYSTERY_PARAM_T *output_data);

/**
 * @brief Function to set image engine timeout.
 *
 * @param[in] dwTimeout  Set the timeout seconds, 0 = disable timeout.
 *
 * @return refer to KP_API_RETURN_CODE in kp_struct.h
 */
int VMF_NNM_IE_Timeout(unsigned int dwTimeout);

/**
 * @brief do one IE execution
 *
 * @param ie_config desired IE configuration
 *
 * @return refer to KP_API_RETURN_CODE in kp_struct.h
 */
int VMF_NNM_IE_Execute(VMF_NNM_IE_CONFIG_T *ie_config);

/**
 * @brief Function to set NPU inference timeout.
 *
 * @param[in] dwTimeout  Set the timeout seconds, 0 = disable timeout.
 *
 * @return refer to KP_API_RETURN_CODE in kp_struct.h
 */
int VMF_NNM_NPU_Timeout(unsigned int dwTimeout);

/**
 * @brief Similar to VMF_NNM_Load_Model_From_File(), and it accepts NEF file path instead of a buffer
 * @param[in] nef_path: NEF model file path
 * @return 0: failes;  1: OK(means 1 model is loaded)
 */
int32_t VMF_NNM_Load_Model_From_File(const char* nef_path);

/**
 * @brief Process all kind of PLUS bulk command
 * @param cmd_buf address of command buffer
 * @return int refer to KP_API_RETURN_CODE in kp_struct.h
 */
int VMF_NNM_Handle_Plus_Command(uintptr_t cmd_buf);

/**
 * @brief Get kn number
 * @return uint32_t kn number
 */
uint32_t VMF_NNM_Get_Kn_Number();

/**
 * @brief Get NNM Version
 *
 * @param major NNM major number
 * @param minor NNM minor number
 * @param patch NNM patch number
 * @param build NNM build number
 * @return int refer to KP_API_RETURN_CODE in kp_struct.h
 */
int VMF_NNM_Get_Version(uint32_t *major, uint32_t *minor, uint32_t *patch, uint32_t *build);

/**
 * @brief get firmware boot configuration
 *
 * @param[out] usb_boot 1: usb boot mode, 0: flash boot mode, -1: error
 * @return int refer to KP_API_RETURN_CODE in kp_struct.h
 */
int VMF_NNM_Is_Usb_Boot_Mode(int *usb_boot);


void *VMF_NNM_Inference_Image_Dispatcher_Thread(void *argument);//for dual fifo

/**
 * @brief Get model input tensor/node number
 * @param[in] model_type model type
 * @return input tensor/node number, 0 means failed
 */
int VMF_NNM_MODEL_Get_Input_Tensor_Num(uint32_t model_type);

/**
 * @brief Get model input tensor/node information
 * @param[in] model_type model type
 * @param[in] tensor_idx input tensor index
 * @param[out] tensor_descriptor input tensor information
 * @return 1: success; 0: fail
 */
int VMF_NNM_MODEL_Get_Input_Tensor_Descriptor(uint32_t model_type, uint32_t tensor_idx, VMF_NNM_MODEL_TENSOR_DESCRIPTOR_T *tensor_descriptor);

/**
 * @brief Get model output tensor/node number
 * @param[in] model_type model type
 * @return output tensor/node number, 0 means failed
 */
int VMF_NNM_MODEL_Get_Output_Tensor_Num(uint32_t model_type);

/**
 * @brief Check if a model is loaded in memory
 * @param[in] model_type model type
 * @param[in] tensor_idx output tensor index
 * @param[out] tensor_descriptor output tensor information
 * @return 1: success; 0: fail
 */
int VMF_NNM_MODEL_Get_Output_Tensor_Descriptor(uint32_t model_type, uint32_t tensor_idx, VMF_NNM_MODEL_TENSOR_DESCRIPTOR_T *tensor_descriptor);

/**
 * @brief Get Nef header
 *
 * @param nef_header nef header
 * @return int refer to KP_API_RETURN_CODE in kp_struct.h
 */
int VMF_NNM_MODEL_Get_Nef_Header(VMF_NNM_MODEL_NEF_HEADER *nef_header);

/**
 * @brief Get model id from specific model index
 *
 * @param[in] model_index model index
 * @param[out] model_id model id
 * @return int refer to KP_API_RETURN_CODE in kp_struct.h
 */
int VMF_NNM_MODEL_Get_Id_From_Index(uint32_t model_index, uint32_t *model_id);

/**
 * @brief Get model version of specific model id
 *
 * @param[in] model_id model id
 * @param[out] model_version version of the model
 * @return int refer to KP_API_RETURN_CODE in kp_struct.h
 */
int VMF_NNM_MODEL_Get_Version_From_Id(uint32_t model_id, uint32_t *model_version);

/**
 * @brief Convert ONNX data to NPU data with VMF_NNM_MODEL_TENSOR_DESCRIPTOR_T information
 *
 * @param[in] tensor_descriptor tensor information
 * @param[in] onnx_data_buf tensor data in ONNX format
 * @param[in] onnx_data_element_num element number of onnx_data_buf
 * @param[out] npu_data_buf tensor data in NPU format
 * @param[out] npu_data_buf_size data size of npu_data_buf
 * @return int refer to KP_API_RETURN_CODE in kp_struct.h
 */
int VMF_NNM_MODEL_Convert_ONNX_Data_to_NPU_Data(VMF_NNM_MODEL_TENSOR_DESCRIPTOR_T *tensor_descriptor, float *onnx_data_buf, int32_t onnx_data_element_num, int8_t **npu_data_buf, int32_t *npu_data_buf_size);

#endif //VMF_NNM_INFERENCE_H
