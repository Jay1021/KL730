//
// Created by meimei on 2026/1/21.
//

#ifndef SDK_LIGHT_SENSOR_UTILS_H
#define SDK_LIGHT_SENSOR_UTILS_H

#define LIGHT_SENSOR_PATH   "/sys/bus/iio/devices/iio:device1/in_illuminance_raw"

/**
 * Get light sensor value
 *
 * @param path
 * @return
 */
int get_light_value(const char* path);

#endif //SDK_LIGHT_SENSOR_UTILS_H
