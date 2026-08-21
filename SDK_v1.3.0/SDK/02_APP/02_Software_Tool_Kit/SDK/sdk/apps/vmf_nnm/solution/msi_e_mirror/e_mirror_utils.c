//
// Created by meimei on 2025/12/22.
//

#include "include/e_mirror_utils.h"


/****************************************************/
/**                  E Mirror Mode                 **/
/****************************************************/
static const char* E_MIRROR_MODE_STRING[] = {
        "NORMAL",
        "SETTINGS",
        "DEBUG",
        "SHUTDOWN",
        "POWEROFF",
};

/**
 * E Mirror mode to string
 *
 * @param mode
 *
 * @return [const char*]
 */
const char* e_mirror_mode_to_string(E_MIRROR_MODE mode) {
    if (mode >= sizeof(E_MIRROR_MODE_STRING) / sizeof(char*)) {
        return "UNKNOWN_E_MIRROR_MODE";
    }
    return E_MIRROR_MODE_STRING[mode];
}


/****************************************************/
/**                  E Mirror Side                 **/
/****************************************************/
static const char* E_MIRROR_SIDE_STRING[] = {
        "LEFT",
        "RIGHT",
};

/**
 * E Mirror side to string
 *
 * @param side
 *
 * @return [const char*]
 */
const char* e_mirror_side_to_string(E_MIRROR_SIDE side) {
    if (side >= sizeof(E_MIRROR_SIDE_STRING) / sizeof(char*)) {
        return "UNKNOWN_E_MIRROR_SIDE";
    }
    return E_MIRROR_SIDE_STRING[side];
}