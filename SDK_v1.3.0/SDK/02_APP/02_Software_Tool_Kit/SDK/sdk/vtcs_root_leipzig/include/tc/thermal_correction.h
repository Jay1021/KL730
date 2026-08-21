#ifndef THERMAL_CORRECTION_H
#define THERMAL_CORRECTION_H
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define NUC_TABLE_LENGTH (8)

typedef struct vmf_thermal_correction_handle_t VMF_TC_HANDLE_T;

/**
 * A enumeration for thermal correction option flag.
 */
typedef enum {
	//! tc option: change table index (support set)
	VMF_TC_OPTION_TABLE_INDEX_CONTROL,
	//! tc option: update vtemp data (support set)
	VMF_TC_OPTION_VTEMP_DATA_CONTROL,
	//! tc option: update shutter data (support set)
	VMF_TC_OPTION_SHUTTER_DATA_CONTROL,
	//! tc option: roi temperature (support get)
	VMF_TC_OPTION_ROI_TEMPERATURE_CONTROL,
	
	//! AGC option
	VMF_TC_OPTION_AGC_MODE_CONTROL,
	VMF_TC_OPTION_AGC_CLIP_CONTROL,
	VMF_TC_OPTION_AGC_WINDOW_CONTROL,
	VMF_TC_OPTION_AGC_STATISTIC_CONTROL,
	VMF_TC_OPTION_AGC_DYNAMICRANGE_CONTROL,
	VMF_TC_OPTION_AGC_SPEED_CONTROL, 
	//! tc option: reserved max 
	VMF_TC_OPTION_RESERVED_MAX
} VMF_TC_OPTION_FLAG;

/**
 * A enumeration for thermal AGC mode.
 */
typedef enum {
	//! A data of auto agc mode
	VMF_TC_AGC_AUTO = 0,
	//! A data of simple agc mode
	VMF_TC_AGC_SIMPLE = 1,
	//! A data of manual agc mode
	VMF_TC_AGC_MANUAL = 2,
} VMF_TC_AGC_MODE;

/**
 * A enumeration for thermal AGC mode option.
 */
typedef struct {
	//! A data of agc mode
	VMF_TC_AGC_MODE eAgcMode;
} VMF_TC_AGC_MODE_OPTION_T;

/**
 * A struct of AGC clip option.
 */
typedef struct {
	//! A data of clip minimum value for AGC input data(0~ 16383)
	uint16_t usClipMin;
	//! A data of clip maximum value for AGC input data (0~ 16383)
	uint16_t usClipMax;	
} VMF_TC_AGC_CLIP_OPTION_T;

/**
 * A struct of AGC window option.
 */
typedef struct {
	//! A data of start x of window(0~ width - 1)
	uint32_t dwWinStartX;
	//! A data of end x of window(0~ width - 1)
	uint32_t dwWinEndX;
	//! A data of start y of window(0~ height - 1)
	uint32_t dwWinStartY;
	//! A data of end y of window(0~ height - 1)
	uint32_t dwWinEndY;
} VMF_TC_AGC_WINDOW_OPTION_T;

/**
 * A enumeration of smaple block size in AGC auto mode.
 */
typedef enum {
	VMF_TC_AGC_SAMPLE_BLOCK_SIZE_4x4   = 2,
	VMF_TC_AGC_SAMPLE_BLOCK_SIZE_8x8   = 3,
	VMF_TC_AGC_SAMPLE_BLOCK_SIZE_16x16 = 4,
	VMF_TC_AGC_SAMPLE_BLOCK_SIZE_MAX
} VMF_TC_AGC_SAMPLE_BLOCK_SIZE;

/**
 * A enumeration of histogram bin width in AGC auto mode.
 */
typedef enum {
	VMF_TC_AGC_HIST_BIN_WIDTH_1   = 0,
	VMF_TC_AGC_HIST_BIN_WIDTH_2   = 1, 
	VMF_TC_AGC_HIST_BIN_WIDTH_4   = 2,
	VMF_TC_AGC_HIST_BIN_WIDTH_8   = 3,
	VMF_TC_AGC_HIST_BIN_WIDTH_16  = 4,
	VMF_TC_AGC_HIST_BIN_WIDTH_32  = 5,
	VMF_TC_AGC_HIST_BIN_WIDTH_64  = 6,
	VMF_TC_AGC_HIST_BIN_WIDTH_128 = 7,
	VMF_TC_AGC_HIST_BIN_WIDTH_MAX
} VMF_TC_AGC_HIST_BIN_WIDTH;

/**
 * A struct of AGC statistic option.
 */
typedef struct {
	//! A data of sample bloc size
	VMF_TC_AGC_SAMPLE_BLOCK_SIZE eAgcBlkSize;
	//! A data of histogram bin width
	VMF_TC_AGC_HIST_BIN_WIDTH eAgcBinWidth;
	//! A data of start ratio for statistic information (0% ~ 100%)
	float fStartRatio;
	//! A data of end ratio for statistic information (0% ~ 100%)
	float fEndRatio;
} VMF_TC_AGC_STATISTIC_OPTION_T;

/**
 * A struct of speed of AGC convergence 
 */
typedef struct {
	//! A data of speed of AGC convergence (range: 0 ~ 16)
	//! 0: stop AGC and fix the current dynamic range
	//! 1: slowest
	//! ...
	//! ...
	//! 16: fastest
	uint32_t dwSpeed;
} VMF_TC_AGC_SPEED_OPTION_T;

/**
 * A struct of minimum size of dynamic range 
 */
typedef struct {
	//! A data of minimum size of dynamic range
	uint16_t usMinSize;
	//! A data of percentage of min size offset (range -100 ~ 100)
	float fMinSizeOffset;
	//! A data of max size of dynamic range
	uint16_t usMaxsize;
	//! A data of percentage of max size offset (range -100 ~ 100)
	float fMaxSizeOffset;
} VMF_TC_AGC_DYNAMIC_RANGE_OPTION_T;

/**
 * A struct of thermal correction option 
 */
typedef struct {
	//! A data for thermal correction index
	unsigned int dwIndex;
	//! A data of thermal correction option flag
	VMF_TC_OPTION_FLAG eOptFlag;
	//! A user data array of thermal correction
	void *pvData;
} VMF_TC_OPTION_T;

/**
 * A enumeration for thermal correction mode.
 */
typedef enum {	
	//! Thermal Correction Mode: gain offset correction mode
	VMF_TC_GOC_MODE = 0,
	//! Thermal Correction Mode: shutter correction mode
	VMF_TC_SC_MODE = 1,
	//! Thermal Correction Mode: vtemp correction mode
	VMF_TC_VC_MODE = 2,
	//! Thermal Correction Mode: unsupport mode
	VMF_TC_UNSUPPORT_NUC_MODE,
} VMF_TC_NUC_MODE;

/**
 * A enumeration for thermal correction mode.
 */
typedef enum {	
	//! Output NUC command
	VMF_TC_NUC_CMD = 0,
	//! Output ENC command
	VMF_TC_ENC_CMD = 1,
	//! unsupport output command
	VMF_TC_UNSUPPORT_OUTPUT_CMD
} VMF_TC_OUTPUT_CMD;

/**
 * A structure for thermal sensor nuc data.
 */
typedef struct {
	//! A data of Enable Nuc flag
	uint32_t bEnableNuc;
	//! A data of Nuc table
	const char *paszNucTable[NUC_TABLE_LENGTH];
	//! NUC Table length
	uint32_t dwTableLen;
	//! NUC Table index (0, 1.. , dwNUCTableLen - 1)
	uint32_t dwTableIndex;
} VMF_TC_NUC_DATA_T;

/**
 * A structure for thermal sensor bpc data.
 */
typedef struct {
	//! A flag of Bpc enable
	uint32_t bEnableBpc;
	//! A file of bad pixel table
	const char *pszBadPixelTable;
} VMF_TC_BPC_DATA_T;

/**
 * A structure for thermal sensor agc data.
 */
typedef struct {
	//! A flag of Agc enable
	uint32_t bEnableAgc;
	//! A data of AGC update frame number 
	uint32_t dwAgcUpdateFrame;
	//! A data of AGC initial file
	char *pszAgcInitFile;
	//! A data of vtemp enalbe flag in AGC
	uint32_t bVtempEnable;
	//! A data of AGC output bit: 0: 8bit, 1: 12bit
	uint32_t bAgcOutput12Bit;
} VMF_TC_AGC_DATA_T;

/**
 * A structure for thermal correction init option.
 */
typedef struct {
	//! Thermal Correction NUC Mode
	VMF_TC_NUC_MODE eNucMode;
	//! Thermal sensor width
	uint32_t dwWidth; 
	//! Thermal sensor height
	uint32_t dwHeight; 
	//! Thermal Correction Bpc data
	VMF_TC_BPC_DATA_T tBpcData;
	//! Thermal correction Nuc data
	VMF_TC_NUC_DATA_T tNucData;
	//! Thermal Correction Agc data
	VMF_TC_AGC_DATA_T tAgcData;
} VMF_TC_INITOPT_T;

/**
 * A structure of Auto Gain Correction data for themral sensor.
 */
typedef struct {
	//! A data of minimum raw data.
	int32_t sdwMin;
	//! A data of maximum raw data.
	int32_t sdwMax;
	//! A data of Auto Gain data. 
	int32_t sdwAgcGain;
	//! A data of Shift data.
	int32_t sdwShift;
} VMF_TC_AGC_OUTPUT_DATA_T;

/**
 * A structure of Bad pixel data for themral sensor.
 */
typedef struct {
	//! A data of thermal width
	uint32_t dwWidth;
	//! A data of thermal height
	uint32_t dwHeight;
	//! A data of thermal stride
	uint32_t dwStride;
	//! A data of buffer
	uint8_t *pbyBuf;
} VMF_TC_BPC_OUTPUT_DATA_T;

/**
 * A structure of Auto Gain Correction data for Agc one frame .
 */
typedef struct {
	//! A data of Nuc buf
	short *psNucBuf;
	//! A data of vtemp of AGC input
	int32_t dwVtemp;	
} VMF_TC_AGC_STATE_T;

/**
 * A structure of ROI temperature data.
 */
typedef struct {
	//! A data of Nuc stride 
	uint32_t dwStride;
	//! A pointer to NUC data
	short *psNucOutData;
	//! A array of coefficient data
	float afCoef[3];
	//! A data of horizontal start X
	uint32_t dwStartX;
	//! A data of horizontal length X
	uint32_t dwLenX;
	//! A data of vertical start Y
	uint32_t dwStartY;
	//! A data of vertical length Y
	uint32_t dwLenY;
	//! A data of temperature data
	float fTemperature;
} VMF_TC_ROI_TEMPERATURE_CONFIG_T;

/**
 * @brief Function to initialize thermal correction handle.
 *
 * @param[in] ptInitOpt A pointer to the VMF_TC_INITOPT_T structure.
 * @return The handle of VMF Thermal Correction handle.
 */
VMF_TC_HANDLE_T *VMF_TC_Init(const VMF_TC_INITOPT_T* ptInitOpt);

/**
 * @brief Function to release thermal sensor.
 *
 * @param[in] ptTcHandle The handle of VMF Thermal Correction handle.
 * @return Success: 0, Fail: negative integer.
 */
int VMF_TC_Release(VMF_TC_HANDLE_T *ptHandle);

/**
 * @brief Function to get lib info to dsp.
 *
 * @param[in] ptHandle The handle of VMF Thermal Correction handle.
 * @return Success: dps info, Fail: NULL.
 */
void *VMF_TC_Get_Dsp_info(VMF_TC_HANDLE_T *ptHandle);

/**
 * @brief Function to do agc one frame.
 *
 * @param[in] ptHandle The handle of VMF Thermal Correction handle.
 * @param[in] ptAgcStata The agc state of nuc output.
 * @param[out] ptOutData The agc output data.
 * @return Success: dps info, Fail: NULL.
 */
int VMF_TC_Agc_OneFrame(VMF_TC_HANDLE_T *ptHandle, VMF_TC_AGC_STATE_T *ptAgcState,
	 VMF_TC_AGC_OUTPUT_DATA_T *ptOutData);

/**
 * @brief Function to do bpc one frame.
 *
 * @param[in] ptHandle The handle of VMF Thermal Correction handle.
 * @param[out] ptOutData The agc output data.
 * @return Success: dps info, Fail: NULL.
 */
int VMF_TC_Bpc_OneFrame(VMF_TC_HANDLE_T *ptHandle, VMF_TC_BPC_OUTPUT_DATA_T *ptOutData);

/**
 * @brief Function to set option in thermal correction 
 *
 * @param[in] ptHandle The handle of Thermal Correction handle.
 * @param[in] ptOpt The pointer of VMF_TC_OPTION_T.
 * @return Success: 0, Fail: negative integer.
 */
int VMF_TC_SetOptions(VMF_TC_HANDLE_T *ptHandle, const VMF_TC_OPTION_T *ptOpt);

/**
 * @brief Function to get option in thermal correction  
 *
 * @param[in] ptHandle The handle of Thermal Correction handle.
 * @param[in] ptOpt The pointer of VMF_TC_OPTION_T.
 * @return Success: 0, Fail: negative integer.
 */
int VMF_TC_GetOptions(VMF_TC_HANDLE_T *ptHandle, const VMF_TC_OPTION_T *ptOpt);

#ifdef __cplusplus
}
#endif

#endif
