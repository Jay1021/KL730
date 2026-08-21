//
// Created by meimei on 2025/12/22.
//

#ifndef SDK_E_MIRROR_UTILS_H
#define SDK_E_MIRROR_UTILS_H


/****************************************************/
/**                   Default                      **/
/****************************************************/
#define DEFAULT_E_MIRROR_SIDE               0


/****************************************************/
/**                  E Mirror Mode                 **/
/****************************************************/
typedef enum {
    E_MIRROR_MODE_NORMAL,
    E_MIRROR_MODE_SETTINGS,
    E_MIRROR_MODE_DEBUG,
    E_MIRROR_MODE_SHUTDOWN,
    E_MIRROR_MODE_POWEROFF,
} E_MIRROR_MODE;


/****************************************************/
/**                  E Mirror Side                 **/
/****************************************************/
typedef enum {
    E_MIRROR_SIDE_LEFT = 0,
    E_MIRROR_SIDE_RIGHT,
} E_MIRROR_SIDE;


/**
 * E Mirror mode to string
 *
 * @param mode
 *
 * @return [const char*]
 */
const char* e_mirror_mode_to_string(E_MIRROR_MODE mode);

/**
 * E Mirror side to string
 *
 * @param side
 *
 * @return [const char*]
 */
const char* e_mirror_side_to_string(E_MIRROR_SIDE side);

#endif //SDK_E_MIRROR_UTILS_H
