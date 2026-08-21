//
// Created by meimei on 2026/4/13.
//

#ifndef SDK_MCU_UTILS_H
#define SDK_MCU_UTILS_H

#define MCU_DEVICE_PATH     "/dev/ttyS2"
#define MCU_LINE_BUF_SIZE   256


/****************************************************/
/**               MCU Message Callbacks            **/
/****************************************************/
typedef void (*MCU_ADC_CALLBACK)(int adc);
typedef void (*MCU_DI_CALLBACK)(const char *value);
typedef void (*MCU_ACC_CALLBACK)(const char *status);    // "ON" or "OFF"
typedef void (*MCU_FW_VERSION_CALLBACK)(const char *version);  // e.g. "MS5T091_20260409_V0.03"

typedef struct {
    MCU_ADC_CALLBACK        onAdc;
    MCU_DI_CALLBACK         onDi1;
    MCU_DI_CALLBACK         onDi2;
    MCU_DI_CALLBACK         onDi3;
    MCU_ACC_CALLBACK        onAcc;
    MCU_FW_VERSION_CALLBACK onFwVersion;
} MCU_MSG_HANDLER_T;


/**
 * Open MCU device
 *
 * @param devicePath  e.g. MCU_DEVICE_PATH ("/dev/ttyS2")
 *
 * @return [int]  0: Success, -1: Fail
 */
int mcu_open(const char *devicePath);

/**
 * Close MCU device
 */
void mcu_close();

/**
 * Read one line from MCU device (blocking)
 *
 * @param buf   output buffer
 * @param size  buffer size
 *
 * @return [int]  1: line read, 0: no data / EOF
 */
int mcu_read_line(char *buf, int size);

/**
 * Read one line from MCU device with timeout (non-blocking)
 *
 * @param buf        output buffer
 * @param size       buffer size
 * @param timeoutMs  max wait time in milliseconds
 *
 * @return [int]  1: line read, 0: timeout / no data
 */
int mcu_read_line_timeout(char *buf, int size, int timeoutMs);

/**
 * Parse one line and dispatch to the corresponding callback in handler
 *
 * @param line     input line string
 * @param handler  callback struct
 */
void mcu_process_line(const char *line, MCU_MSG_HANDLER_T *handler);

/**
 * Request MCU firmware version
 * Sends "#MCU FW=?" to the MCU device.
 * The response "MCU FW=<version>" will be dispatched via onFwVersion callback
 * on the next mcu_process_line() call.
 */
void mcu_request_fw_version();

/**
 * Send shutdown command to MCU
 * Sends "#SYSTEM SHUTDOWN=ON" to the MCU device.
 */
void mcu_shutdown();

#endif //SDK_MCU_UTILS_H