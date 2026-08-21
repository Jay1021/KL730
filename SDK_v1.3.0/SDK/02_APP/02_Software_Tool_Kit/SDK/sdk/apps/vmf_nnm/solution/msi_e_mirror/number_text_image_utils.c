//
// Created by meimei on 2026/1/13.
//

#include "include/number_text_image_utils.h"
#include "include/icon_utils.h"
#include "config/include/number_text_image_config_utils.h"

#include "../msi_common/log/include/log.h"
#include "../msi_common/include/location_utils.h"
#include "../msi_common/include/bgra8888_utils.h"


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
                                    char* numberText, int startX, int startY) {
//    print_logs_and_name(LL_ERROR, __FILE__, __FUNCTION__, "Draw number text [%s] to bgra-8888 image\n", numberText);
    if (!dstBuffer) return;

    int x = 0;
    int y = location_y_convert_rotate_270(startX);
    int value;
    for (int i = 0; numberText[i] != '\0'; ++i) {
        char c = numberText[i];

        if (c >= '0' && c <= '9') {
            value = c - '0';
            x = location_x_convert_rotate_270(numberTextImageConfig[value].icon.height, startY, dstWidth);
            blend_bgra8888(numberTextImageConfig[value].icon.buffer,
                           numberTextImageConfig[value].icon.height,
                           numberTextImageConfig[value].icon.width,
                           dstBuffer,
                           dstWidth,
                           dstHeight,
                           x,
                           y,
                           0);
            y += numberTextImageConfig[value].icon.width + 2;

//            print_logs_and_name(LL_ERROR, __FILE__, __FUNCTION__, "Digit character: '%d'\n", value);
        } else if (c == '.') {
            x = location_x_convert_rotate_270(numberTextImageConfig[10].icon.height, startY, dstWidth);
            blend_bgra8888(numberTextImageConfig[10].icon.buffer,
                           numberTextImageConfig[10].icon.height,
                           numberTextImageConfig[10].icon.width,
                           dstBuffer,
                           dstWidth,
                           dstHeight,
                           x,
                           y,
                           0);
            y += numberTextImageConfig[10].icon.width + 2;
//            print_logs_and_name(LL_ERROR, __FILE__, __FUNCTION__, "Non-digit character: '%c'\n", c);
        }
    }
}