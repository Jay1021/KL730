//
// Created by meimei on 2025/12/23.
//

#include "include/settings_view_adjust_utils.h"
#include "include/button_utils.h"
#include "config/include/msi_e_mirror_config_utils.h"

#include "../msi_common/log/include/log.h"

/**
 * Set tele view
 *
 * @param msiEMirrorConfig
 * @param buttonInfo
 * @param verbose
 */
void set_tele_view(MSI_E_MIRROR_CONFIG_INFO_T* msiEMirrorConfig,
                   BUTTON_INFO_T buttonInfo,
                   int verbose) {
    switch (buttonInfo.type) {
        // Up
        case BUTTON_TYPE_BUTTON_2:
            if (msiEMirrorConfig->sensorShowInfo[0].cropStartY + msiEMirrorConfig->sensorShowInfo[0].cropHeight + SET_VIEW_DISTANCE
                    <= msiEMirrorConfig->sensorShowInfo[0].resizeHeight) {
                msiEMirrorConfig->sensorShowInfo[0].cropStartY += SET_VIEW_DISTANCE;
                set_sensor_show_info_crop_start_y_to_config(0, msiEMirrorConfig->sensorShowInfo[0].cropStartY);
            }
            if (verbose) print_logs(LL_DEBUG, true, "Set tele view start y: %d\n", msiEMirrorConfig->sensorShowInfo[0].cropStartY);
            break;

        // Down
        case BUTTON_TYPE_BUTTON_3:
            if (msiEMirrorConfig->sensorShowInfo[0].cropStartY - SET_VIEW_DISTANCE >= 0) {
                msiEMirrorConfig->sensorShowInfo[0].cropStartY -= SET_VIEW_DISTANCE;
                set_sensor_show_info_crop_start_y_to_config(0, msiEMirrorConfig->sensorShowInfo[0].cropStartY);
            }
            if (verbose) print_logs(LL_DEBUG, true, "Set tele view start y: %d\n", msiEMirrorConfig->sensorShowInfo[0].cropStartY);
            break;

        // Left
        case BUTTON_TYPE_BUTTON_4:
            if (msiEMirrorConfig->sensorShowInfo[0].cropStartX + msiEMirrorConfig->sensorShowInfo[0].cropWidth + SET_VIEW_DISTANCE
                    <= msiEMirrorConfig->sensorShowInfo[0].resizeWidth) {
                msiEMirrorConfig->sensorShowInfo[0].cropStartX += SET_VIEW_DISTANCE;
                set_sensor_show_info_crop_start_x_to_config(0, msiEMirrorConfig->sensorShowInfo[0].cropStartX);
            }
            if (verbose) print_logs(LL_DEBUG, true, "Set tele view start x: %d\n", msiEMirrorConfig->sensorShowInfo[0].cropStartX);
            break;

        // Right
        case BUTTON_TYPE_BUTTON_5:
            if (msiEMirrorConfig->sensorShowInfo[0].cropStartX - SET_VIEW_DISTANCE >= 0) {
                msiEMirrorConfig->sensorShowInfo[0].cropStartX -= SET_VIEW_DISTANCE;
                set_sensor_show_info_crop_start_x_to_config(0, msiEMirrorConfig->sensorShowInfo[0].cropStartX);
            }
            if (verbose) print_logs(LL_DEBUG, true, "Set tele view start x: %d\n", msiEMirrorConfig->sensorShowInfo[0].cropStartX);
            break;

        default:
            break;
    }
}

/**
 * Set wide view
 *
 * @param msiEMirrorConfig
 * @param buttonInfo
 * @param verbose
 */
void set_wide_view(MSI_E_MIRROR_CONFIG_INFO_T* msiEMirrorConfig,
                   BUTTON_INFO_T buttonInfo,
                   int verbose) {
    switch (buttonInfo.type) {
        // Up
        case BUTTON_TYPE_BUTTON_2:
            if (msiEMirrorConfig->sensorShowInfo[1].cropStartY + msiEMirrorConfig->sensorShowInfo[1].cropHeight + SET_VIEW_DISTANCE
                <= msiEMirrorConfig->sensorShowInfo[1].resizeHeight) {
                msiEMirrorConfig->sensorShowInfo[1].cropStartY += SET_VIEW_DISTANCE;
                set_sensor_show_info_crop_start_y_to_config(1, msiEMirrorConfig->sensorShowInfo[1].cropStartY);
            }
            if (verbose) print_logs(LL_DEBUG, true, "Set tele view start y: %d\n", msiEMirrorConfig->sensorShowInfo[1].cropStartY);
            break;

            // Down
        case BUTTON_TYPE_BUTTON_3:
            if (msiEMirrorConfig->sensorShowInfo[1].cropStartY - SET_VIEW_DISTANCE >= 0) {
                msiEMirrorConfig->sensorShowInfo[1].cropStartY -= SET_VIEW_DISTANCE;
                set_sensor_show_info_crop_start_y_to_config(1, msiEMirrorConfig->sensorShowInfo[1].cropStartY);
            }
            if (verbose) print_logs(LL_DEBUG, true, "Set tele view start y: %d\n", msiEMirrorConfig->sensorShowInfo[1].cropStartY);
            break;

            // Left
        case BUTTON_TYPE_BUTTON_4:
            if (msiEMirrorConfig->sensorShowInfo[1].cropStartX + msiEMirrorConfig->sensorShowInfo[1].cropWidth + SET_VIEW_DISTANCE
                <= msiEMirrorConfig->sensorShowInfo[1].resizeWidth) {
                msiEMirrorConfig->sensorShowInfo[1].cropStartX += SET_VIEW_DISTANCE;
                set_sensor_show_info_crop_start_x_to_config(1, msiEMirrorConfig->sensorShowInfo[1].cropStartX);
            }
            if (verbose) print_logs(LL_DEBUG, true, "Set tele view start x: %d\n", msiEMirrorConfig->sensorShowInfo[1].cropStartX);
            break;

            // Right
        case BUTTON_TYPE_BUTTON_5:
            if (msiEMirrorConfig->sensorShowInfo[1].cropStartX - SET_VIEW_DISTANCE >= 0) {
                msiEMirrorConfig->sensorShowInfo[1].cropStartX -= SET_VIEW_DISTANCE;
                set_sensor_show_info_crop_start_x_to_config(1, msiEMirrorConfig->sensorShowInfo[1].cropStartX);
            }
            if (verbose) print_logs(LL_DEBUG, true, "Set tele view start x: %d\n", msiEMirrorConfig->sensorShowInfo[1].cropStartX);
            break;

        default:
            break;
    }
}