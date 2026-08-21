//
// Created by meimei on 2026/4/13.
//

#include "include/mcu_utils.h"
#include "log/include/log.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>


static FILE *mcuFp = NULL;


/**
 * Open MCU device
 *
 * @param devicePath  e.g. MCU_DEVICE_PATH ("/dev/ttyS2")
 *
 * @return [int]  0: Success, -1: Fail
 */
int mcu_open(const char *devicePath) {
    mcuFp = fopen(devicePath, "r");
    return mcuFp ? 0 : -1;
}

/**
 * Close MCU device
 */
void mcu_close() {
    if (mcuFp) {
        fclose(mcuFp);
        mcuFp = NULL;
    }
}

/**
 * Read one line from MCU device
 *
 * @param buf   output buffer
 * @param size  buffer size
 *
 * @return [int]  1: line read, 0: no data / EOF
 */
int mcu_read_line(char *buf, int size) {
    if (!mcuFp) return 0;
    if (!fgets(buf, size, mcuFp)) return 0;
    buf[strcspn(buf, "\r\n")] = '\0';
    return 1;
}

/**
 * Parse one line and dispatch to the corresponding callback in handler
 *
 * @param line     input line string
 * @param handler  callback struct
 */
void mcu_process_line(const char *line, MCU_MSG_HANDLER_T *handler) {
    if (!line || !handler) return;
    if (strcmp(line, "") == 0) return;

    int  adc = 0;
    char di1[8], di2[8], di3[8], acc[8];
    char fwVersion[64];

    if (sscanf(line, "#ADC=%d", &adc) == 1) {
        if (handler->onAdc) handler->onAdc(adc);
    } else if (sscanf(line, "#DI1_DET=%7s", di1) == 1) {
        if (handler->onDi1) handler->onDi1(di1);
    } else if (sscanf(line, "#DI2_DET=%7s", di2) == 1) {
        if (handler->onDi2) handler->onDi2(di2);
    } else if (sscanf(line, "#DI3_DET=%7s", di3) == 1) {
        if (handler->onDi3) handler->onDi3(di3);
    } else if (sscanf(line, "#SYSTEM ACC SET=%7s", acc) == 1) {
        if (handler->onAcc) handler->onAcc(acc);
    } else if (sscanf(line, "#MCU FW=%63s", fwVersion) == 1) {
        if (handler->onFwVersion) handler->onFwVersion(fwVersion);
    }
}

/**
 * Request MCU firmware version
 * Sends "#MCU FW=?" to the MCU device.
 * The response "MCU FW=<version>" will be dispatched via onFwVersion callback
 * on the next mcu_process_line() call.
 */
void mcu_request_fw_version() {
    system("echo -e \"#MCU FW=?\\r\\n\" > " MCU_DEVICE_PATH);
}

/**
 * Send shutdown command to MCU
 * Sends "#SYSTEM SHUTDOWN=ON" to the MCU device.
 */
void mcu_shutdown() {
    system("echo -e \"#SYSTEM SHUTDOWN=ON\\r\\n\" > " MCU_DEVICE_PATH);
}