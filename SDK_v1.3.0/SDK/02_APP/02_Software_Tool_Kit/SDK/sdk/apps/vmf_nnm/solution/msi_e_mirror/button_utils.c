//
// Created by meimei on 2025/12/10.
//

#include <linux/input.h>
#include <fcntl.h>
#include <unistd.h>

#include "../msi_common/log/include/log.h"
#include "../msi_common/include/time_utils.h"

#include "include/button_utils.h"

static int buttonEventFile = -1;
static long pressTime = 0;


/****************************************************/
/**              Button Type [String]              **/
/****************************************************/
const char* BUTTON_TYPE_STRING[] = {
        "NONE",
        "BUTTON_1",
        "BUTTON_2",
        "BUTTON_3",
        "BUTTON_4",
        "BUTTON_5",
};

/**
 * Button type to string
 *
 * @param type
 *
 * @return [const char*]
 */
const char* button_type_to_string(BUTTON_TYPE type) {
    if (type >= sizeof(BUTTON_TYPE_STRING) / sizeof(char*)) {
        return "UNKNOWN_BUTTON_TYPE";
    }
    return BUTTON_TYPE_STRING[type];
}


/****************************************************/
/**          Button Event Value [String]           **/
/****************************************************/
const char* BUTTON_EVENT_VALUE_TYPE_STRING[] = {
        "NONE",
        "PRESS",
        "SHORT_PRESS_RELEASE",
        "LONG_PRESS_RELEASE"
};

/**
 * Button event value type to string
 *
 * @param type
 *
 * @return [const char*]
 */
const char* button_event_value_type_to_string(BUTTON_EVENT_VALUE_TYPE type) {
    if (type >= sizeof(BUTTON_EVENT_VALUE_TYPE_STRING) / sizeof(char*)) {
        return "UNKNOWN_BUTTON_EVENT_VALUE_TYPE";
    }
    return BUTTON_EVENT_VALUE_TYPE_STRING[type];
}



/**
 * Initialize button utils
 *
 * @return [int]  0: Success
 *               -1: Fail
 */
int init_button_utils() {
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "[%s] =====>          Initialize button utils          <=====\n", __FUNCTION__);
    print_logs(LL_INFO, true, "[%s] Button event file path: %s\n", BUTTON_EVENT_FILE_PATH);
    int ret = -1;

    print_logs(LL_INFO, true, "[%s] Open button event file...\n", __FUNCTION__);
    buttonEventFile = open(BUTTON_EVENT_FILE_PATH, O_RDONLY | O_NONBLOCK);
    if (buttonEventFile < 0) {
        print_logs(LL_ERROR, true, "[%s] Open button event file failed!!!\n", __FUNCTION__);
        goto RETURN;
    }
    ret = 0;

    RETURN:
    print_logs(LL_INFO, true, "[%s] =======================================================\n", __FUNCTION__);
    return ret;
}


/**
 * Release button utils
 */
void release_button_utils() {
    print_logs(LL_INFO, true, "\n");
    print_logs(LL_INFO, true, "[%s] =====>          Release button utils          <=====\n", __FUNCTION__);

    close(buttonEventFile);

    print_logs(LL_INFO, true, "[%s] ====================================================\n", __FUNCTION__);
}


/**
 * Get button event
 *
 * @return [BUTTON_INFO_T]
 */
BUTTON_INFO_T get_button_event() {
    BUTTON_INFO_T buttonInfo = {BUTTON_TYPE_NONE, BUTTON_EVENT_VALUE_TYPE_NONE, 0};
    if (buttonEventFile < 0) goto RETURN;

    struct input_event ev;
    ssize_t n = read(buttonEventFile, &ev, sizeof(ev));

    if (n == -1 || n != (ssize_t)sizeof(ev) || ev.type != EV_KEY) {
        goto RETURN;

    } else {
        switch (ev.code) {
            case BUTTON_1_CODE:
                buttonInfo.type = BUTTON_TYPE_BUTTON_1;
                break;

            case BUTTON_2_CODE:
                buttonInfo.type = BUTTON_TYPE_BUTTON_2;
                break;

            case BUTTON_3_CODE:
                buttonInfo.type = BUTTON_TYPE_BUTTON_3;
                break;

            case BUTTON_4_CODE:
                buttonInfo.type = BUTTON_TYPE_BUTTON_4;
                break;

            case BUTTON_5_CODE:
                buttonInfo.type = BUTTON_TYPE_BUTTON_5;
                break;
        }

        switch (ev.value) {
            case BUTTON_EVENT_VALUE_PRESS:
                buttonInfo.value = BUTTON_EVENT_VALUE_TYPE_PRESS;
                pressTime = getTimeMillisecond();
                break;

            case BUTTON_EVENT_VALUE_RELEASE:
                long durationTime = getTimeMillisecond() - pressTime;
                if (durationTime < LONG_PRESS_TIME_THRESHOLD)
                    buttonInfo.value = BUTTON_EVENT_VALUE_TYPE_SHORT_PRESS_RELEASE;
                else
                    buttonInfo.value = BUTTON_EVENT_VALUE_TYPE_LONG_PRESS_RELEASE;
                break;
        }
    }

    RETURN:
    return buttonInfo;
}

/**
 * Check is used button type or not
 *
 * @param buttonInfo
 *
 * @return 1: Yes
 *         0: No
 */
int is_use_button_type(BUTTON_INFO_T buttonInfo) {
    if (buttonInfo.type == BUTTON_TYPE_BUTTON_1
        || buttonInfo.type == BUTTON_TYPE_BUTTON_2
        || buttonInfo.type == BUTTON_TYPE_BUTTON_3
        || buttonInfo.type == BUTTON_TYPE_BUTTON_4
        || buttonInfo.type == BUTTON_TYPE_BUTTON_5) {
        return 1;
    } else {
        return 0;
    }
}