//
// Created by meimei on 2025/12/24.
//

#ifndef SDK_LED_UTILS_H
#define SDK_LED_UTILS_H

#define LED_PATH         "/sys/class/leds/light/brightness"

/**
 * Set LED brightness
 *
 * @param value
 *
 * @return  0: Success
 *          Other integers: Fail
 */
int set_led_brightness(int value);

/**
 * Get LED brightness
 *
 * @return [int]
 */
int get_led_brightness();

#endif //SDK_LED_UTILS_H
