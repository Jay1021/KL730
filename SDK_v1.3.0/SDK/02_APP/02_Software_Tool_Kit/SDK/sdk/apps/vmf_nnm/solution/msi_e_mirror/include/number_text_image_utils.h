//
// Created by meimei on 2026/1/13.
//

#ifndef SDK_NUMBER_TEXT_IMAGE_UTILS_H
#define SDK_NUMBER_TEXT_IMAGE_UTILS_H

#include "../config/include/number_text_image_config_utils.h"

/**
 * Draw number text to bgra-8888 image buffer
 *
 * @param numberTextImageConfig
 * @param dstBuffer
 * @param dstWidth
 * @param dstHeight
 * @param numberText
 * @param startX
 * @param startY
 */
void draw_number_text_to_bgra8888_image(NUMBER_TEXT_IMAGE_CONFIG_INFO_T numberTextImageConfig[NUMBER_TEXT_IMAGE_NUM],
                                        char* dstBuffer, int dstWidth, int dstHeight,
                                        char* numberText, int startX, int startY);

#endif //SDK_NUMBER_TEXT_IMAGE_UTILS_H
