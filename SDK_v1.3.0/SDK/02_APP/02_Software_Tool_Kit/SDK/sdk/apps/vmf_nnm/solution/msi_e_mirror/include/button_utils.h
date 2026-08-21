//
// Created by meimei on 2025/12/10.
//

#ifndef SDK_BUTTON_UTILS_H
#define SDK_BUTTON_UTILS_H


/****************************************************/
/**                   Button Event                 **/
/****************************************************/
#define BUTTON_EVENT_FILE_PATH          "/dev/input/event1"
#define BUTTON_1_CODE                   4
#define BUTTON_2_CODE                   3
#define BUTTON_3_CODE                   6
#define BUTTON_4_CODE                   5
#define BUTTON_5_CODE                   2
#define BUTTON_EVENT_VALUE_PRESS        1
#define BUTTON_EVENT_VALUE_RELEASE      0

#define BUTTON_NUM                      5
#define LONG_PRESS_TIME_THRESHOLD       2000


/****************************************************/
/**                   Button Type                  **/
/****************************************************/
typedef enum {
    BUTTON_TYPE_NONE,
    BUTTON_TYPE_BUTTON_1,
    BUTTON_TYPE_BUTTON_2,
    BUTTON_TYPE_BUTTON_3,
    BUTTON_TYPE_BUTTON_4,
    BUTTON_TYPE_BUTTON_5,
} BUTTON_TYPE;

/**
 * Button type to string
 *
 * @param type
 *
 * @return [const char*]
 */
const char* button_type_to_string(BUTTON_TYPE type);


/****************************************************/
/**               Button Event Value               **/
/****************************************************/
typedef enum {
    BUTTON_EVENT_VALUE_TYPE_NONE,
    BUTTON_EVENT_VALUE_TYPE_PRESS,
    BUTTON_EVENT_VALUE_TYPE_SHORT_PRESS_RELEASE,
    BUTTON_EVENT_VALUE_TYPE_LONG_PRESS_RELEASE,
} BUTTON_EVENT_VALUE_TYPE;

/**
 * Button event value type to string
 *
 * @param type
 *
 * @return [const char*]
 */
const char* button_event_value_type_to_string(BUTTON_EVENT_VALUE_TYPE type);


/****************************************************/
/**              Button Information                **/
/****************************************************/
typedef struct {
    BUTTON_TYPE type;
    BUTTON_EVENT_VALUE_TYPE value;
    int isUsed;
} BUTTON_INFO_T;


/**
 * Initialize button utils
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int init_button_utils();

/**
 * Release button utils
 */
void release_button_utils();

/**
 * Get button event
 *
 * @return [BUTTON_INFO_T]
 */
BUTTON_INFO_T get_button_event();

/**
 * Check is used button type or not
 *
 * @param buttonInfo
 *
 * @return 1: Yes
 *         0: No
 */
int is_use_button_type(BUTTON_INFO_T buttonInfo);

#endif //SDK_BUTTON_UTILS_H
