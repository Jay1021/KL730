/**
 * @file        vmf_kcva.h
 * @brief       kneron cva module structures
 *
 * @copyright   Copyright (c) 2022 Kneron Inc. All rights reserved.
 */

#ifndef _VMF_KCVA_H
#define _VMF_KCVA_H

//data type
typedef enum {
    VMF_KCVA_FLOAT64 = 0,
    VMF_KCVA_FLOAT32,
    VMF_KCVA_FLOAT16,
    VMF_KCVA_INT64,
    VMF_KCVA_UINT64,
    VMF_KCVA_INT32,
    VMF_KCVA_UINT32,
    VMF_KCVA_INT16,
    VMF_KCVA_UINT16,
    VMF_KCVA_INT8,
    VMF_KCVA_UINT8,
    VMF_KCVA_INT4,
    VMF_KCVA_UINT4,
} VMF_KCVA_DATA_TYPE;

//task id
typedef enum {
    VMF_KCVA_TASK_DSP_RESET = 0,
    VMF_KCVA_TASK_DOGLEG_COMPUTE,
    VMF_KCVA_TASK_MARGIN_UPDATE,
    VMF_KCVA_TASK_DEPTH_RESIZE,
    VMF_KCVA_TASK_CA,
} VMF_KCVA_TASK_ID;

typedef enum {
    VMF_KCVA_TASK_SYSTEM_RESET = 0,
    VMF_KCVA_TASK_BA_RESET,
}VMF_KCVA_TASK_RESET_MODE;

typedef enum {
    VMF_KCVA_TASK_RUN_BLOCK = 0,
    VMF_KCVA_TASK_RUN_NOBLOCK,
}VMF_KCVA_TASK_RUN_MODE;

//return value
typedef enum {
    VMF_KCVA_HOST_TASK_NOT_RUN = 3,
    VMF_KCVA_HOST_TASK_RUN_NOT_FINISH = 2,
    VMF_KCVA_HOST_RUN_WAIT = 1,
    VMF_KCVA_OK = 0,
    VMF_KCVA_HOST_PARAMETER_ERROR = -1,
    VMF_KCVA_HOST_ALLOC_BUFFER_ERROR = -2,
    VMF_KCVA_HOST_RUN_ERROR = -3,
    VMF_KCVA_CLIENT_TASK_ID_ERROR = -500,
    VMF_KCVA_CLIENT_PARAMETER_ERROR = -501,
}VMF_KCVA_TASK_RETURN_VALUE;


//the communication structure between dsp and arm
#define VMF_KCVA_MAX_INPUT_NUM          16
#define VMF_KCVA_MAX_OUTPUT_NUM         16
#define VMF_KCVA_MAX_TASK_PARAMETER_NUM 32
typedef struct _VMF_KCVA_DATA_PARAMETER_ST {
    uint32_t addr;
    uint32_t length;
} VMF_KCVA_DATA_PARAMETER;

typedef struct _VMF_KCVA_PARAMETER_ST {
    uint32_t task_id;
    uint32_t input_num;                                             //input data number
    VMF_KCVA_DATA_PARAMETER input_data[VMF_KCVA_MAX_INPUT_NUM];     //input data
    uint32_t output_num;                                            //output data number
    VMF_KCVA_DATA_PARAMETER output_data[VMF_KCVA_MAX_OUTPUT_NUM];   //output data
    uint32_t parameter_num;                                         //task parameter number
    uint32_t parameter_value[VMF_KCVA_MAX_TASK_PARAMETER_NUM];      //task parameter
    VMF_KCVA_DATA_PARAMETER context_data;                           //task context hw address
    int      return_value;                                          //task executing return value
    uint32_t task_identifier;                                       //task unique identifier
} VMF_KCVA_PARAMETER;
#endif