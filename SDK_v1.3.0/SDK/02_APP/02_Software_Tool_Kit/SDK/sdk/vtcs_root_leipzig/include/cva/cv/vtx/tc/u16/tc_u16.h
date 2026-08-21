#ifndef TC_U16
#define TC_U16

#include <stdint.h>

#define TC_U16_SRC_BYTE (2)

#define TC_U16_DST_BYTE (2)

#define TC_U16_OUT_CNT (1)

#define TC_U16_NCU_SIZE_CNT (1) 

#define TC_U16_ENC_CHANNEL (3) //! the number of yuv channels (3)

#define TC_U16_RES_CNT (TC_U16_OUT_CNT + TC_U16_NCU_SIZE_CNT + TC_U16_ENC_CHANNEL)

#define VTEMP_SHIFT_VAL (10) //! this shuft value is recommend by PQ team. 

#define RAW_MAX (16384)

#define TABLE_SIZE (256)
/**
 *
 * A enumeration of thermal correction mode.
 */
typedef enum {
	GOC_MODE = 0, //! gain correction 
	SHUTTER_MODE = 1, //! shutter correction
	VC_MODE = 2, //! vtemp correction
	MAX_NUC_MODE
} TC_NUC_MODE;

/**
 * A enumeration of thermal correction output cmd.
 */
typedef enum {
	NUC_CMD = 0,
	ENC_CMD = 1,
	MAX_OUTPUT_CMD 
} TC_OUTPUT_CMD;

/**
 * A enumeration of thermal correction output color fmt.
 */
typedef enum {
	TC_MONO_8BIT_FMT = 0,
	TC_MONO_12BIT_FMT = 1,
	TC_YM12_FMT = 2,
	TC_UNSUPPORT_COLOR_FMT 
} TC_COLOR_FMT;

/**
 * A enumeration of defect pixel location 
 */
typedef enum {
	BP_INSIDES= 0,	
	BP_UPPER_LINE= 1,
	BP_LEFT_LINE = 2,
	BP_RIGHT_LINE = 3,
	BP_BUTTON_LINE = 4,
	BP_FOUR_CORNER = 5,
	BP_LOCATION_ERR = 6
} BP_LOCATION;

/**
 * A structure of defect pixel 
 */
typedef struct { 
	//! A point x of defect pixel width
	uint32_t dwPx; 
	//! A point y of defect pixel height
	uint32_t dwPy; 
	//! A data of new median value
	uint32_t dwUpdateValue;
	//! A data of bad pixel loaction
	BP_LOCATION eBpLocat;
}POINT_T;

/**
 * A structure for bad pixel node. 
 */
typedef struct NODE_T {
	//! A point of defect pixel
	POINT_T tPoint;
	//! A pointer to next defect pixel node
	struct NODE_T *pNext;
}NODE_T;

/**
 * A structure for thermal correctioin Goc calibration data.
 */
typedef struct {
	//! A data of gain buffer
	uint8_t *pbyGain;
	//! A data of offset buffer
	uint8_t *pbyOffset;
	//! A data of slope buffer
	uint8_t *pbySlope;
	//! A data of vtemp buffer
	uint8_t *pbyVtemp;
	//! A data of reference vtemp 
	int16_t sRefVtemp;
} TC_GOC_CALI_DATA_T;

/*
 * A structure for thermal correction Goc data.
 */
typedef struct {
	//! Goc calibration data 
	TC_GOC_CALI_DATA_T *ptCaliData;
	//! bp node 
	NODE_T *ptBpNode;
} TC_GOC_DATA_T;

/**
 * A structure for thermal correctioin Shutter calibration data.
 */
typedef struct {
	//! A data of gain buffer
	uint8_t *pbyGain;
	//! A data of shutter buffer
	uint8_t *pbyShutter;
	//! A data of shutter average
	uint32_t dwShutterAvg;
} TC_ST_CALI_DATA_T;

/*
 * A structure for thermal correction Shutter data.
 */
typedef struct {
	//! Shutter calibration data 
	TC_ST_CALI_DATA_T *ptCaliData;
	//! bp node 
	NODE_T *ptBpNode;
} TC_SHUTTER_DATA_T;

/*
 * A structure for thermal correction Nuc state.
 */
typedef struct {	
	//! Thermal correction process data
	void *pvNucData;
} TC_NUC_STATE_T;

/*
 * A structure for auto gain correction data.
 */
typedef struct {
	//! A data of maximum raw data (0~16384)
	uint16_t sMax;
	//! A data of minimum raw data (0~16384)
	uint16_t sMin;
	//! A data of gain data
	int32_t dwGain;	
	//! A data of shift data 
	uint32_t dwShift; 
} TC_AGC_DATA_T;

/*
 * A structure for color data.
 */
typedef struct {
	//! A data of color mode
	TC_COLOR_FMT eColorMode;
	//! A data of color y buffer
	uint8_t *pbyColorY;
	//! A data of color u buffer
	uint8_t *pbyColorU;
	//! A data of color v buffer
	uint8_t *pbyColorV;
} TC_COLOR_DATA_T;

/*
 * A structure for thermal correction enc state.
 */
typedef struct {
	TC_AGC_DATA_T tAgcData;	
	TC_COLOR_DATA_T tColorData;
} TC_ENC_STATE_T;

/*
 * A structure for thermal correction data.
 */
typedef struct tc_u16_data_t {
	//! Thermal NUC state
	TC_NUC_STATE_T tTcNucState;
	//! Thermal ENC state
	TC_ENC_STATE_T tTcEncState;
	//! Thermal correction mode
	TC_NUC_MODE eTcMode;
	//! Thermal correction command
	TC_OUTPUT_CMD eTcCmd;
	//! Thermal width
	uint32_t dwImgW;
	//! Thermal height
	uint32_t dwImgH;	
	//! Thermal stride
	uint32_t dwInStride;
	//! Input buffer 
	uint8_t *pbyInBuf;
	//! Output Nuc Stride 
	uint32_t dwOutNucStride;
	//! Output NUC buffer
	uint8_t *pbyNucBuf;
	//! Output Nuc Size 
	uint32_t dwNucSize;
	//! Output Stride
	uint32_t adwOutEncStride[3];
	//! Output Enc buffer
	uint8_t *apbyEncBuf[TC_U16_ENC_CHANNEL + 1];
	//! Output Enc Size
	uint32_t adwEncSize[TC_U16_ENC_CHANNEL + 1];
} TC_U16_DATA_T;

#endif
