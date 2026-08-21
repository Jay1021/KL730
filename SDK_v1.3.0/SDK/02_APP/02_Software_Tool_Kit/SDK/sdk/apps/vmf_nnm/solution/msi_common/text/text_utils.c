//
// Created by meimei on 2025/12/29.
//

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "include/stb_truetype.h"
#include "include/text_utils.h"

#include "../include/file_utils.h"
#include "../log/include/log.h"

/**
 * Release font
 *
 * @param textFontInfo
 */
/**
 * Check whether a font has been successfully initialized.
 *
 * @param textFontInfo
 *
 * @return  1: Ready
 *          0: Not initialized or initialization failed
 */
int is_font_ready(const TEXT_FONT_INFO_T* textFontInfo) {
    return textFontInfo != NULL
        && textFontInfo->fontBuffer != NULL
        && textFontInfo->fontInfo.data != NULL;
}

/**
 * Release font
 *
 * @param textFontInfo
 */
void release_font(TEXT_FONT_INFO_T* textFontInfo) {
    if (textFontInfo != NULL && textFontInfo->fontBuffer != NULL) {
        free(textFontInfo->fontBuffer);
    }
}

/**
 * Initialize font
 *
 * @param fontFilePath
 * @param textFontInfo
 *
 * @return [int]             0: Success
 *               Other Integer: Fail
 */
int init_font(const char* fontFilePath, TEXT_FONT_INFO_T* textFontInfo) {
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "=====>   Initialize Font   <=====\n");
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "Font path: %s\n", fontFilePath);
    int ret = -1;

    // load font file
    if (file_exists(fontFilePath)) {
        FILE* f = fopen(fontFilePath, "rb");
        if (f) {
            fseek(f, 0, SEEK_END);
            size_t size = ftell(f);
            fseek(f, 0, SEEK_SET);

            textFontInfo->fontBuffer = malloc(size);
            fread(textFontInfo->fontBuffer, 1, size, f);
            fclose(f);
            print_logs_and_name(LL_SUCCESS, __FILE__, __FUNCTION__, "Load font succeeded.\n");
        }

    } else {
        print_logs_and_name(LL_ERROR, __FILE__, __FUNCTION__, "Load font failed. Font path (%s) is not exist.\n", fontFilePath);
        goto RETURN;
    }

    // get font offset
    int offset = stbtt_GetFontOffsetForIndex(textFontInfo->fontBuffer, 0);
    if (offset >= 0) {
        print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "Offset: %d\n", offset);

    } else {
        print_logs_and_name(LL_ERROR, __FILE__, __FUNCTION__, "Offset: %d (< 0).\n", offset);
        release_font(textFontInfo);
        goto RETURN;
    }

    // init font
    ret = stbtt_InitFont(&textFontInfo->fontInfo, textFontInfo->fontBuffer, offset);
    if (ret == 1) {
        print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "Initialize font succeeded.\n");
        ret = 0;

    } else {
        print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "Initialize font failed (ret: %d).\n", ret);
    }

    RETURN:
    print_logs_and_name(LL_INFO, __FILE__, __FUNCTION__, "=================================\n");
    return ret;
}

/**
 * Draw bitmap to YUV420 buffer
 *
 * @param yuv
 * @param width
 * @param height
 * @param x0
 * @param y0
 * @param bitmap
 * @param bw
 * @param bh
 */
void draw_bitmap_to_yuv420_masked(unsigned char* yuv, int width, int height,
                                  int x0, int y0,
                                  unsigned char* bitmap, int bw, int bh) {
    unsigned char* Y = yuv;

    for (int y = 0; y < bh; y++) {
        for (int x = 0; x < bw; x++) {
            int px = x0 + x;
            int py = y0 + y;
            if (px < width && py < height) {
                unsigned char val = bitmap[y*bw + x];
                if (val > 0) {
                    Y[py*width + px] = val;
                }
            }
        }
    }
}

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
                          int fontSize, int x, int bottomY) {
    if (!is_font_ready(textFontInfo)) return;

    float scale = stbtt_ScaleForPixelHeight(&textFontInfo->fontInfo, fontSize);
    int cursorX = x;

    for (size_t i = 0; i < strlen(text); i++) {
        int x0c, y0c, x1c, y1c;
        stbtt_GetCodepointBitmapBox(&textFontInfo->fontInfo, text[i], scale, scale, &x0c, &y0c, &x1c, &y1c);

        int bw = x1c - x0c;
        int bh = y1c - y0c;

        unsigned char* bitmap = malloc(bw * bh);
        stbtt_MakeCodepointBitmap(&textFontInfo->fontInfo, bitmap, bw, bh, bw, scale, scale, text[i]);

        // baseline alignment (correct)
        int drawY = bottomY + y0c;

        draw_bitmap_to_yuv420_masked(yuvBuffer, width, height, cursorX, drawY, bitmap, bw, bh);

        int advance, lsb;
        stbtt_GetCodepointHMetrics(&textFontInfo->fontInfo, text[i], &advance, &lsb);
        cursorX += (int)(advance * scale);

        free(bitmap);
    }
}


void draw_bitmap_to_bgra8888(unsigned char* bgraBuffer, int width, int height,
                             int x, int y, unsigned char* bitmap, int bw, int bh,
                             unsigned int color) {
    // color: 0xAARRGGBB
    unsigned char a = (color >> 24) & 0xFF;
    unsigned char r = (color >> 16) & 0xFF;
    unsigned char g = (color >> 8) & 0xFF;
    unsigned char b = color & 0xFF;

    for (int j = 0; j < bh; j++) {
        int dstY = y + j;
        if (dstY < 0 || dstY >= height) continue;

        for (int i = 0; i < bw; i++) {
            int dstX = x + i;
            if (dstX < 0 || dstX >= width) continue;

            unsigned char alpha = bitmap[j * bw + i]; // 字灰階作 alpha
            float alphaF = (alpha / 255.0f) * (a / 255.0f); // 考慮 color alpharecordIconGray
            int idx = (dstY * width + dstX) * 4;

            bgraBuffer[idx + 0] = (unsigned char)(b * alphaF + bgraBuffer[idx + 0] * (1 - alphaF));
            bgraBuffer[idx + 1] = (unsigned char)(g * alphaF + bgraBuffer[idx + 1] * (1 - alphaF));
            bgraBuffer[idx + 2] = (unsigned char)(r * alphaF + bgraBuffer[idx + 2] * (1 - alphaF));
            bgraBuffer[idx + 3] = 255;
        }
    }
}

void write_text_to_bgra8888(unsigned char* bgraBuffer, int width, int height,
                            TEXT_FONT_INFO_T* textFontInfo, const char* text,
                            int fontSize, int x, int bottomY, unsigned int color) {
    if (!is_font_ready(textFontInfo)) return;

    float scale = stbtt_ScaleForPixelHeight(&textFontInfo->fontInfo, fontSize);
    int cursorX = x;

    for (size_t i = 0; i < strlen(text); i++) {
        int x0c, y0c, x1c, y1c;
        stbtt_GetCodepointBitmapBox(&textFontInfo->fontInfo, text[i], scale, scale, &x0c, &y0c, &x1c, &y1c);

        int bw = x1c - x0c;
        int bh = y1c - y0c;

        unsigned char* bitmap = malloc(bw * bh);
        stbtt_MakeCodepointBitmap(&textFontInfo->fontInfo, bitmap, bw, bh, bw, scale, scale, text[i]);

        int drawY = bottomY + y0c;
        draw_bitmap_to_bgra8888(bgraBuffer, width, height, cursorX, drawY, bitmap, bw, bh, color);
//        draw_bitmap_to_bgra8888_rot90(bgraBuffer, width, height, cursorX, drawY, bitmap, bw, bh, color);

        int advance, lsb;
        stbtt_GetCodepointHMetrics(&textFontInfo->fontInfo, text[i], &advance, &lsb);
        cursorX += (int)(advance * scale);

        free(bitmap);
    }
}