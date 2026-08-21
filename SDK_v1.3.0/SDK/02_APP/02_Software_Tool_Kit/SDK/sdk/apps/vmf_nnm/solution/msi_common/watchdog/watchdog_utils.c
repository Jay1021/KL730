//
// Created by meimei on 2026/2/12.
//

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <linux/watchdog.h>

#include "include/watchdog_utils.h"
#include "../log/include/log.h"

static int wdt_fd = -1;

/**
 * Initialize watchdog
 *
 * @param timeout_sec
 *
 * @return   -1: Fail
 *         >= 0: Success
 */
int watchdog_init(int timeout_sec) {
    // 1. 打開 Watchdog 設備
    // 大多數嵌入式系統的路徑是 /dev/watchdog 或 /dev/watchdog0
    int ret = -1;
    wdt_fd = open(WATCHDOG_PATH, O_RDWR);
    if (wdt_fd < 0) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Fail to open watchdog %s\n", WATCHDOG_PATH);
        goto RETURN;
    }

    // 2. 設定超時時間 (Timeout)
    // 注意：有些硬體有最大/最小限制，如果設定失敗會保持預設值
    ret = ioctl(wdt_fd, WDIOC_SETTIMEOUT, &timeout_sec);
    if (ret < 0) {
        print_msi_logs(LL_ERROR, __FILE__, __LINE__, "Fail to set timeout to %d seconds.\n", timeout_sec);
    } else {
        print_msi_logs(LL_SUCCESS, __FILE__, __LINE__, "Set timeout to %d seconds succeeded.\n", timeout_sec);
    }

    // 3. 立即餵一次，確保計時器重新開始
    ioctl(wdt_fd, WDIOC_KEEPALIVE, 0);

    RETURN:
    return ret;
}

/**
 * Kick watchdog
 */
void watchdog_kick(void) {
    if (wdt_fd >= 0) {
        // 傳送 ioctl 指令告訴驅動重置計時器
        ioctl(wdt_fd, WDIOC_KEEPALIVE, 0);
    }
}

/**
 * Close watchdog
 */
void watchdog_close(void) {
    if (wdt_fd >= 0) {
        // 【Magic Close 機制】
        // 寫入字元 'V' 是 Linux Watchdog 的特殊訊號。
        // 告訴驅動：「我是正常關閉，請停止計時，不要重開機」。
        // 如果沒有寫入 'V' 直接 close，視 Kernel 設定，系統可能會重啟。
        write(wdt_fd, "V", 1);

        close(wdt_fd);
        wdt_fd = -1;
        print_msi_logs(LL_INFO, __FILE__, __LINE__, "Closed watchdog safely.\n");
    }
}