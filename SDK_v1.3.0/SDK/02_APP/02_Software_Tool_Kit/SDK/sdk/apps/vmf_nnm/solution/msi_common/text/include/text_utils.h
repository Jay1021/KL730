//
// Created by meimei on 2025/12/29.
//

#ifndef SDK_TEXT_UTILS_H
#define SDK_TEXT_UTILS_H

#include "stb_truetype.h"

/****************************************************/
/**             Text Font Information              **/
/****************************************************/
typedef struct {
    unsigned char* fontBuffer;
    stbtt_fontinfo fontInfo;
} TEXT_FONT_INFO_T;


/**
 * Check whether a font has been successfully initialized.
 *
 * @param textFontInfo
 *
 * @return  1: Ready
 *          0: Not initialized or initialization failed
 */
int is_font_ready(const TEXT_FONT_INFO_T* textFontInfo);

/**
 * Release font
 *
 * @param textFontInfo
 */
void release_font(TEXT_FONT_INFO_T* textFontInfo);

/**
 * Initialize font
 *
 * @param fontFilePath
 * @param textFontInfo
 *
 * @return [int]             0: Success
 *               Other Integer: Fail
 */
int init_font(const char* fontFilePath, TEXT_FONT_INFO_T* textFontInfo);

/**
 * Write text to YUV420 buffer image
 *
 * @param yuvBuffer
 * @param width
 * @param height
 * @param textFontInfo
 * @param text
 * @param fontSize
 * @param x
 * @param bottomY
 */
void write_text_to_yuv420(unsigned char* yuvBuffer, int width, int height,
                          TEXT_FONT_INFO_T* textFontInfo, const char* text,
                          int fontSize, int x, int bottomY);

void write_text_to_bgra8888(unsigned char* bgraBuffer, int width, int height,
                            TEXT_FONT_INFO_T* textFontInfo, const char* text,
                            int fontSize, int x, int bottomY, unsigned int color);

#endif //SDK_TEXT_UTILS_H
