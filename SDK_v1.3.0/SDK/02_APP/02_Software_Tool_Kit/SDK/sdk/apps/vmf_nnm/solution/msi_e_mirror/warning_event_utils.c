//
// Created by meimei on 2025/12/18.
//

#include "include/warning_event_utils.h"
#include "include/warning_icon_utils.h"
#include "include/warning_area_utils.h"
#include "include/msi_e_mirror.h"
#include "config/include/warning_area_config_utils.h"

#include "../msi_common/include/location_utils.h"
#include "../msi_common/include/dataset_coco80.h"


/****************************************************/
/**          Warning Event Type [String]           **/
/****************************************************/
const char* WARNING_EVENT_TYPE_STRING[] = {
        "WARNING_EVENT_TYPE_NONE",
        "WARNING_EVENT_TYPE_PEOPLE",
        "WARNING_EVENT_TYPE_CAR",
        "WARNING_EVENT_TYPE_SCOOTER",
        "WARNING_EVENT_TYPE_BIKE"
};

/**
 * Warning event type to string
 *
 * @param type
 *
 * @return [const char*]
 */
const char* warning_event_type_to_string(WARNING_EVENT_TYPE type) {
    if (type >= sizeof(WARNING_EVENT_TYPE_STRING) / sizeof(char*)) {
        return "UNKNOWN_WARNING_EVENT_TYPE";
    }
    return WARNING_EVENT_TYPE_STRING[type];
}


/**
 * Get warning event type
 *
 * @param classNumber
 *
 * @return [WARNING_EVENT_TYPE]
 */
WARNING_EVENT_TYPE coco80_convert_to_warning_event_type(int classNumber) {
    WARNING_EVENT_TYPE eventType = WARNING_EVENT_TYPE_NONE;
    switch (classNumber) {
        case COCO80_PERSON:
            eventType = WARNING_EVENT_TYPE_PEOPLE;
            break;

        case COCO80_CAR:
        case COCO80_BUS:
        case COCO80_TRUCK:
            eventType = WARNING_EVENT_TYPE_CAR;
            break;

        case COCO80_MOTORCYCLE:
            eventType = WARNING_EVENT_TYPE_SCOOTER;
            break;

        case COCO80_BICYCLE:
            eventType = WARNING_EVENT_TYPE_BIKE;
            break;
    }

    return eventType;
}

/**
 * Get warning event icon
 *
 * @param warningIconConfig
 * @param eventLevel
 * @param eventType
 * @param eMirrorSide
 *
 * @return [ICON_CONFIG_INFO_T*]
 */
WARNING_ICON_CONFIG_INFO_T* get_warning_event_icon(WARNING_ICON_CONFIG_INFO_T warningIconConfig[],
                                                   WARNING_AREA_LEVEL areaLevel,
                                                   WARNING_EVENT_TYPE eventType,
                                                   E_MIRROR_SIDE eMirrorSide) {
    WARNING_ICON_TYPE iconType = WARNING_ICON_TYPE_NONE;

    switch (eventType) {
        /** People **/
        case WARNING_EVENT_TYPE_PEOPLE:
            if (areaLevel == WARNING_AREA_LEVEL_CAUTION) {
                if (eMirrorSide == E_MIRROR_SIDE_LEFT) iconType = WARNING_ICON_TYPE_PEOPLE_YELLOW_LEFT;
                else if (eMirrorSide == E_MIRROR_SIDE_RIGHT) iconType = WARNING_ICON_TYPE_PEOPLE_YELLOW_RIGHT;

            } else if (areaLevel == WARNING_AREA_LEVEL_DANGER) {
                if (eMirrorSide == E_MIRROR_SIDE_LEFT) iconType = WARNING_ICON_TYPE_PEOPLE_RED_LEFT;
                else if (eMirrorSide == E_MIRROR_SIDE_RIGHT) iconType = WARNING_ICON_TYPE_PEOPLE_RED_RIGHT;
            }
            break;

        /** Car **/
        case WARNING_EVENT_TYPE_CAR:
            if (areaLevel == WARNING_AREA_LEVEL_CAUTION) {
                if (eMirrorSide == E_MIRROR_SIDE_LEFT) iconType = WARNING_ICON_TYPE_CAR_YELLOW_LEFT;
                else if (eMirrorSide == E_MIRROR_SIDE_RIGHT) iconType = WARNING_ICON_TYPE_CAR_YELLOW_RIGHT;

            } else if (areaLevel == WARNING_AREA_LEVEL_DANGER) {
                if (eMirrorSide == E_MIRROR_SIDE_LEFT) iconType = WARNING_ICON_TYPE_CAR_RED_LEFT;
                else if (eMirrorSide == E_MIRROR_SIDE_RIGHT) iconType = WARNING_ICON_TYPE_CAR_RED_RIGHT;
            }
            break;

        /** Scooter **/
        case WARNING_EVENT_TYPE_SCOOTER:
            if (areaLevel == WARNING_AREA_LEVEL_CAUTION) {
                if (eMirrorSide == E_MIRROR_SIDE_LEFT) iconType = WARNING_ICON_TYPE_SCOOTER_YELLOW_LEFT;
                else if (eMirrorSide == E_MIRROR_SIDE_RIGHT) iconType = WARNING_ICON_TYPE_SCOOTER_YELLOW_RIGHT;

            } else if (areaLevel == WARNING_AREA_LEVEL_DANGER) {
                if (eMirrorSide == E_MIRROR_SIDE_LEFT) iconType = WARNING_ICON_TYPE_SCOOTER_RED_LEFT;
                else if (eMirrorSide == E_MIRROR_SIDE_RIGHT) iconType = WARNING_ICON_TYPE_SCOOTER_RED_RIGHT;
            }
            break;

        /** Bike **/
        case WARNING_EVENT_TYPE_BIKE:
            if (areaLevel == WARNING_AREA_LEVEL_CAUTION) {
                if (eMirrorSide == E_MIRROR_SIDE_LEFT) iconType = WARNING_ICON_TYPE_BIKE_YELLOW_LEFT;
                else if (eMirrorSide == E_MIRROR_SIDE_RIGHT) iconType = WARNING_ICON_TYPE_BIKE_YELLOW_RIGHT;

            } else if (areaLevel == WARNING_AREA_LEVEL_DANGER) {
                if (eMirrorSide == E_MIRROR_SIDE_LEFT) iconType = WARNING_ICON_TYPE_BIKE_RED_LEFT;
                else if (eMirrorSide == E_MIRROR_SIDE_RIGHT) iconType = WARNING_ICON_TYPE_BIKE_RED_RIGHT;
            }
            break;

        case WARNING_EVENT_TYPE_NONE:
            break;
    }

    return get_warning_icon(warningIconConfig,
                            iconType);
}

/**
 * Get warning side icon
 *
 * @param warningIconConfig
 * @param eventLevel
 * @param eMirrorSide
 *
 * @return [WARNING_ICON_CONFIG_INFO_T*]
 */
WARNING_ICON_CONFIG_INFO_T* get_warning_side_icon(WARNING_ICON_CONFIG_INFO_T warningIconConfig[],
                                                  WARNING_AREA_LEVEL areaLevel,
                                                  E_MIRROR_SIDE eMirrorSide) {
    WARNING_ICON_TYPE iconType = WARNING_ICON_TYPE_NONE;

    switch (areaLevel) {
        case WARNING_AREA_LEVEL_CAUTION:
            if (eMirrorSide == E_MIRROR_SIDE_LEFT) iconType = WARNING_ICON_TYPE_WARNING_YELLOW_LEFT;
            else if (eMirrorSide == E_MIRROR_SIDE_RIGHT) iconType = WARNING_ICON_TYPE_WARNING_YELLOW_RIGHT;
            break;

        case WARNING_AREA_LEVEL_DANGER:
            if (eMirrorSide == E_MIRROR_SIDE_LEFT) iconType = WARNING_ICON_TYPE_WARNING_RED_LEFT;
            else if (eMirrorSide == E_MIRROR_SIDE_RIGHT) iconType = WARNING_ICON_TYPE_WARNING_RED_RIGHT;
            break;

        case WARNING_AREA_LEVEL_NONE:
            break;
    }

    return get_warning_icon(warningIconConfig,
                            iconType);
}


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
                                       E_MIRROR_SIDE eMirrorSide) {
    WARNING_EVENT_INFO_T warningEvent = {WARNING_AREA_LEVEL_NONE,
                                         WARNING_EVENT_TYPE_NONE,
                                         NULL,
                                         NULL};

    for (int boxIndex = 0; boxIndex < modelResult->boxCount; ++boxIndex) {
        modelResult->boxes[boxIndex].warningAreaLevel = WARNING_AREA_LEVEL_NONE;
        for (int areaIndex = WARNING_AREA_NUM - 1; areaIndex >= 0; --areaIndex) {
            if (check_box_intersect_rect(modelResult->boxes[boxIndex].box,
                                         warningAreaConfig[areaIndex].areaPoint)) {
                modelResult->boxes[boxIndex].warningAreaLevel = warningAreaConfig[areaIndex].level;
                break;
            }
        }

        if (modelResult->boxes[boxIndex].warningAreaLevel > warningEvent.warningAreaLevel) {
            warningEvent.warningAreaLevel = modelResult->boxes[boxIndex].warningAreaLevel;
            warningEvent.warningEventType = coco80_convert_to_warning_event_type(modelResult->boxes[boxIndex].classNumber);
            warningEvent.warningEventIcon = get_warning_event_icon(warningIconConfig,
                                                                   warningEvent.warningAreaLevel,
                                                                   warningEvent.warningEventType,
                                                                   eMirrorSide);
            warningEvent.warningSideIcon = get_warning_side_icon(warningIconConfig,
                                                                 warningEvent.warningAreaLevel,
                                                                 eMirrorSide);
        }
    }

    return warningEvent;
}

/**
 * Warning event to string
 *
 * @param warningEvent
 *
 * @return [char*]
 */
char* warning_event_to_string(WARNING_EVENT_INFO_T warningEvent) {
    static char stringBuffer[256];
    const char* warningEventIconString = warningEvent.warningEventIcon ? warning_icon_type_to_string(warningEvent.warningEventIcon->type) : "NULL";
    const char* warningSideIconString = warningEvent.warningSideIcon ? warning_icon_type_to_string(warningEvent.warningSideIcon->type) : "NULL";
    snprintf(stringBuffer, sizeof(stringBuffer),
             "Warning area level: %s, event type: %s, event icon: %p [%s], side icon: %p [%s]",
             warning_area_level_to_string(warningEvent.warningAreaLevel),
             warning_event_type_to_string(warningEvent.warningEventType),
             warningEvent.warningEventIcon, warningEventIconString,
             warningEvent.warningSideIcon, warningSideIconString);
    return stringBuffer;
}