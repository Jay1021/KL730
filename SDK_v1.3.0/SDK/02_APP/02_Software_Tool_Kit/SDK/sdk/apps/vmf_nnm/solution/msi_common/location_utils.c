//
// Created by meimei on 2025/12/8.
//

#include <stdlib.h>
#include <string.h>

#include "include/location_utils.h"
#include "log/include/log.h"

/**
 * Point scale convert
 *
 * @param inputPoint
 * @param originalWidth
 * @param originalHeight
 * @param resizeWidth
 * @param resizeHeight
 * @param xShift
 * @param yShift
 *
 * @return [Point]
 */
Point point_convert(Point inputPoint,
                    int originalWidth, int originalHeight,
                    int resizeWidth, int resizeHeight,
                    int xShift, int yShift) {
    float scaleX = (float)resizeWidth / (float)originalWidth;
    float scaleY = (float)resizeHeight / (float)originalHeight;
    Point outputPoint = {
            (int)(inputPoint.x * scaleX) + xShift,
            (int)(inputPoint.y * scaleY) + yShift
    };
    return outputPoint;
}

/**
 * Box scale convert
 *
 * @param inputBox
 * @param originalWidth
 * @param originalHeight
 * @param resizeWidth
 * @param resizeHeight
 * @param xShift
 * @param yShift
 *
 * @return [Box]
 */
Box box_convert(Box inputBox,
                int originalWidth, int originalHeight,
                int resizeWidth, int resizeHeight,
                int xShift, int yShift) {
    Box outputBox = {
            point_convert(inputBox.upperLeftPoint, originalWidth, originalHeight, resizeWidth, resizeHeight, xShift, yShift),
            point_convert(inputBox.lowerRightPoint, originalWidth, originalHeight, resizeWidth, resizeHeight, xShift, yShift)
    };
    return outputBox;
}

/**
 * Check point is in the rectangle or not
 *
 * @param point
 * @param rectPoint
 *
 * @return  0: Not in the rectangle
 *          1: In the rectangle
 */
int check_point_in_rect(Point point, Point rectPoint[4]) {
    int inside = 0;
    for (int i = 0, j = 3; i < 4; j = i++) {
        int intersect = ((rectPoint[i].y > point.y) != (rectPoint[j].y > point.y)) &&
                        (point.x < (rectPoint[j].x - rectPoint[i].x) *
                                   (point.y - rectPoint[i].y) / (rectPoint[j].y - rectPoint[i].y) + rectPoint[i].x);
        if (intersect) inside = !inside;
    }
    return inside ? 1 : 0;
}

/**
 * Check box intersect rectangle or not
 *
 * @param box
 * @param rectPoint
 *
 * @return  0: No intersection
 *          1: Have intersection
 */
int check_box_intersect_rect(Box box, Point rectPoint[4]) {
    Point boxPoint[4] = {
            box.upperLeftPoint,
            {box.upperLeftPoint.x, box.lowerRightPoint.y},
            box.lowerRightPoint,
            {box.lowerRightPoint.x, box.upperLeftPoint.y}
    };
    for (int i = 0; i < 4; ++i) {
        if (check_point_in_rect(boxPoint[i], rectPoint) == 1) return 1;
    }
    for (int i = 0; i < 4; ++i) {
        if (check_point_in_rect(rectPoint[i], boxPoint) == 1) return 1;
    }
    return 0;
}


/**
 * String to point
 *
 * @param str
 *
 * @return [Point]
 */
Point string_to_point(const char* str) {
    Point point = {0, 0};
    char* commaLocation = strchr(str, ',');

    if (commaLocation != NULL) {
        point.x = atoi(str);
        point.y = atoi(commaLocation + 1);
    }

    return point;
}

/**
 * Point convert to screen rotate point
 *
 * @param point
 * @param realScreenWidth
 * @param realScreenHeight
 *
 * @return [Point]
 */
Point point_rotate_convert(Point point,
                           int realScreenWidth,
                           int realScreenHeight) {
    Point outputPoint = {realScreenWidth - point.y,
                         point.x};
    return outputPoint;
}


/**
 * Location X convert
 *
 *     A          B
 *     +----------+             C                   A
 *     | X        |             +-------------------+
 *     |          |             |                 X |
 *     |          |     ==>     |                   |
 *     |          |             |                   |
 *     |          |             +-------------------+
 *     +----------+             D                   B
 *     C          D
 *
 *
 * @param height
 * @param startY
 * @param backgroundWidth
 *
 * @return [int]
 */
int location_x_convert_rotate_270(int height, int startY, int backgroundWidth) {
    return backgroundWidth - startY - height;
}


/**
 * Location Y convert
 *
 *     A          B
 *     +----------+             C                   A
 *     | Y        |             +-------------------+
 *     |          |             |                 Y |
 *     |          |     ==>     |                   |
 *     |          |             |                   |
 *     |          |             +-------------------+
 *     +----------+             D                   B
 *     C          D
 *
 *
 * @param startX
 *
 * @return [int]
 */
int location_y_convert_rotate_270(int startX) {
    return startX;
}