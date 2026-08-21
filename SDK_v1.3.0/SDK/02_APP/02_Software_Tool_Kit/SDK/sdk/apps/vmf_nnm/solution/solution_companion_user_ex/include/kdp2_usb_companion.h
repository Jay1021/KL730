
/**
 * @file        kdp2_usb_companion.h
 * @brief       for kdp2 fw only - usb companion mode for data send and receive
 *
 * @copyright   Copyright (c) 2022 Kneron Inc. All rights reserved.
 */
#ifndef KDP2_USB_COMPANION_H
#define KDP2_USB_COMPANION_H

#pragma once
#include <stdint.h>

/**
 * @brief init usb companion
 *
 * @return int refer to KP_API_RETURN_CODE in kp_struct.h
 */
int kdp2_usb_companion_init(void);

void kdp2_usb_companion_usb_wakeup();
#endif // KDP2_USB_COMPANION_H
