//
// Created by meimei on 2026/2/12.
//

#ifndef SDK_WATCHDOG_UTILS_H
#define SDK_WATCHDOG_UTILS_H

#define WATCHDOG_PATH           "/dev/watchdog"
#define WATCHDOG_0_PATH         "/dev/watchdog0"

/**
 * Initialize watchdog
 *
 * @param timeout_sec
 *
 * @return   -1: Fail
 *         >= 0: Success
 */
int watchdog_init(int timeout_sec);

/**
 * Kick watchdog
 */
void watchdog_kick(void);

/**
 * Close watchdog
 */
void watchdog_close(void);


#endif //SDK_WATCHDOG_UTILS_H