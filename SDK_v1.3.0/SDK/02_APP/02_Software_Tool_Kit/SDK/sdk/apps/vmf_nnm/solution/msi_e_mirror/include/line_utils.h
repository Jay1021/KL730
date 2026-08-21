//
// Created by meimei on 2025/12/31.
//

#ifndef SDK_LINE_UTILS_H
#define SDK_LINE_UTILS_H


/****************************************************/
/**               Line Information                 **/
/****************************************************/
typedef struct {
    void* buffer;       //! line buffer

    int x;              //! line start x
    int y;              //! line start y
    int width;          //! line width
    int height;         //! line height
    unsigned char yuvColor[3];   //! line yuv color
} LINE_INFO_T;


#endif //SDK_LINE_UTILS_H
