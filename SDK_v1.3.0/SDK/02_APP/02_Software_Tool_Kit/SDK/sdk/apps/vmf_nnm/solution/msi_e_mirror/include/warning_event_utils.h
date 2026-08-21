//
// Created by meimei on 2025/12/18.
//

#ifndef SDK_WARNING_EVENT_UTILS_H
#define SDK_WARNING_EVENT_UTILS_H

#include "warning_area_utils.h"
#include "warning_icon_utils.h"
#include "icon_utils.h"
#include "msi_e_mirror.h"
#include "../config/include/warning_area_config_utils.h"

#include "../../msi_common/include/location_utils.h"


/****************************************************/
/**               Warning Event Type               **/
/****************************************************/
typedef enum {
    WARNING_EVENT_TYPE_NONE,
    WARNING_EVENT_TYPE_PEOPLE,
    WARNING_EVENT_TYPE_CAR,
    WARNING_EVENT_TYPE_SCOOTER,
    WARNING_EVENT_TYPE_BIKE
} WARNING_EVENT_TYPE;


/****************************************************/
/**            Warning Event Information           **/
/****************************************************/
typedef struct {
    WARNING_AREA_LEVEL warningAreaLevel;
    WARNING_EVENT_TYPE warningEventType;
    WARNING_ICON_CONFIG_INFO_T* warningEventIcon;
    WARNING_ICON_CONFIG_INFO_T* warningSideIcon;
} WARNING_EVENT_INFO_T;


/**
 * Get warning event
 *
 * @param modelResult
 * @param warningAreaConfig
 * @param warningIconConfig
 * @param eMirrorSide
 *
 * @return [WARNING_EVENT_INFO_T]
 */
WARNING_EVENT_INFO_T get_warning_event(E_MIRROR_MODEL_RESULT_INFO_T* modelResult,
                                       WARNING_AREA_CONFIG_INFO_T warningAreaConfig[],
                                       WARNING_ICON_CONFIG_INFO_T warningIconConfig[],
                                       E_MIRROR_SIDE eMirrorSide);


/**
 * Warning event to string
 *
 * @param warningEvent
 *
 * @return [char*]
 */
char* warning_event_to_string(WARNING_EVENT_INFO_T warningEvent);

#endif //SDK_WARNING_EVENT_UTILS_H
