//
// Created by meimei on 2025/12/23.
//

#include "include/settings_rear_distance_guide_utils.h"
#include "include/button_utils.h"
#include "config/include/msi_e_mirror_config_utils.h"

#include "../msi_common/log/include/log.h"

/**
 * Set rear distance guide
 *
 * @param msiEMirrorConfig
 * @param buttonInfo
 * @param verbose
 */
void set_rear_distance_guide(MSI_E_MIRROR_CONFIG_INFO_T* msiEMirrorConfig,
                             BUTTON_INFO_T buttonInfo,
                             int verbose) {
    switch (buttonInfo.type) {
        // Up
        case BUTTON_TYPE_BUTTON_2:
            if (msiEMirrorConfig->vehicleRearLine.y - SET_REAR_DISTANCE_GUIDE_DISTANCE >= 0) {
                msiEMirrorConfig->vehicleRearLine.y -= SET_REAR_DISTANCE_GUIDE_DISTANCE;
                set_vehicle_rear_line_y_to_config(msiEMirrorConfig->vehicleRearLine.y);
            }
            if (verbose) print_logs(LL_DEBUG, true, "Set rear distance guide y: %d\n", msiEMirrorConfig->vehicleRearLine.y);
            break;

        // Down
        case BUTTON_TYPE_BUTTON_3:
            if (msiEMirrorConfig->vehicleRearLine.y + SET_REAR_DISTANCE_GUIDE_DISTANCE <= msiEMirrorConfig->sensorShowInfo[1].showVocStartY) {
                msiEMirrorConfig->vehicleRearLine.y += SET_REAR_DISTANCE_GUIDE_DISTANCE;
            }
            if (verbose) print_logs(LL_DEBUG, true, "Set rear distance guide y: %d\n", msiEMirrorConfig->vehicleRearLine.y);
            break;

        default:
            break;
    }
}

/**
 * Set 10 meter line
 *
 * @param msiEMirrorConfig
 * @param buttonInfo
 * @param verbose
 */
void set_10_meter_line(MSI_E_MIRROR_CONFIG_INFO_T* msiEMirrorConfig,
                       BUTTON_INFO_T buttonInfo,
                       int verbose) {
    int setY;
    switch (buttonInfo.type) {
        // Up
        case BUTTON_TYPE_BUTTON_2:
            setY = msiEMirrorConfig->distanceLine10m.y - SET_REAR_DISTANCE_GUIDE_DISTANCE;
            if (setY >= msiEMirrorConfig->distanceLine15m.y) {
                msiEMirrorConfig->distanceLine10m.y = setY;
                set_distance_10_m_line_y_to_config(msiEMirrorConfig->distanceLine10m.y);
            }
            if (verbose) print_logs(LL_DEBUG, true, "Set 10 meter line y: %d\n", msiEMirrorConfig->distanceLine10m.y);
            break;

        // Down
        case BUTTON_TYPE_BUTTON_3:
            setY = msiEMirrorConfig->distanceLine10m.y + SET_REAR_DISTANCE_GUIDE_DISTANCE;
            if (setY <= msiEMirrorConfig->sensorShowInfo[1].showVocStartY) {
                msiEMirrorConfig->distanceLine10m.y = setY;
                set_distance_10_m_line_y_to_config(msiEMirrorConfig->distanceLine10m.y);
            }
            if (verbose) print_logs(LL_DEBUG, true, "Set 10 meter line y: %d\n", msiEMirrorConfig->distanceLine10m.y);
            break;

        default:
            break;
    }
}

/**
 * Set 15 meter line
 *
 * @param msiEMirrorConfig
 * @param buttonInfo
 * @param verbose
 */
void set_15_meter_line(MSI_E_MIRROR_CONFIG_INFO_T* msiEMirrorConfig,
                       BUTTON_INFO_T buttonInfo,
                       int verbose) {
    int setY;
    switch (buttonInfo.type) {
        // Up
        case BUTTON_TYPE_BUTTON_2:
            setY = msiEMirrorConfig->distanceLine15m.y - SET_REAR_DISTANCE_GUIDE_DISTANCE;
            if (setY >= msiEMirrorConfig->distanceLine20m.y) {
                msiEMirrorConfig->distanceLine15m.y = setY;
                set_distance_15_m_line_y_to_config(msiEMirrorConfig->distanceLine15m.y);
            }
            if (verbose) print_logs(LL_DEBUG, true, "Set 15 meter line y: %d\n", msiEMirrorConfig->distanceLine15m.y);
            break;

        // Down
        case BUTTON_TYPE_BUTTON_3:
            setY = msiEMirrorConfig->distanceLine15m.y + SET_REAR_DISTANCE_GUIDE_DISTANCE;
            if (setY <= msiEMirrorConfig->distanceLine10m.y) {
                msiEMirrorConfig->distanceLine15m.y = setY;
                set_distance_15_m_line_y_to_config(msiEMirrorConfig->distanceLine15m.y);
            }
            if (verbose) print_logs(LL_DEBUG, true, "Set 15 meter line y: %d\n", msiEMirrorConfig->distanceLine15m.y);
            break;

        default:
            break;
    }
}

/**
 * Set 20 meter line
 *
 * @param msiEMirrorConfig
 * @param buttonInfo
 * @param verbose
 */
void set_20_meter_line(MSI_E_MIRROR_CONFIG_INFO_T* msiEMirrorConfig,
                       BUTTON_INFO_T buttonInfo,
                       int verbose) {
    int setY;
    switch (buttonInfo.type) {
        // Up
        case BUTTON_TYPE_BUTTON_2:
            setY = msiEMirrorConfig->distanceLine20m.y - SET_REAR_DISTANCE_GUIDE_DISTANCE;
            if (setY >= 0) {
                msiEMirrorConfig->distanceLine20m.y = setY;
                set_distance_20_m_line_y_to_config(msiEMirrorConfig->distanceLine20m.y);
            }
            if (verbose) print_logs(LL_DEBUG, true, "Set 20 meter line y: %d\n", msiEMirrorConfig->distanceLine20m.y);
            break;

        // Down
        case BUTTON_TYPE_BUTTON_3:
            setY = msiEMirrorConfig->distanceLine20m.y + SET_REAR_DISTANCE_GUIDE_DISTANCE;
            if (setY <= msiEMirrorConfig->distanceLine15m.y) {
                msiEMirrorConfig->distanceLine20m.y = setY;
                set_distance_20_m_line_y_to_config(msiEMirrorConfig->distanceLine20m.y);
            }
            if (verbose) print_logs(LL_DEBUG, true, "Set 20 meter line y: %d\n", msiEMirrorConfig->distanceLine20m.y);
            break;

        default:
            break;
    }
}