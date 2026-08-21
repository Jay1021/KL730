//
// Created by meimei on 2025/12/8.
//

#ifndef SDK_LOCATION_UTILS_H
#define SDK_LOCATION_UTILS_H

/******************************/
/**           Point          **/
/******************************/
typedef struct {
    int x;
    int y;
} Point;


/******************************/
/**           Box            **/
/******************************/
typedef struct {
    Point upperLeftPoint;
    Point lowerRightPoint;
} Box;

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
                    int xShift, int yShift);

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
                int xShift, int yShift);

/**
 * Check point is in the rectangle or not
 *
 * @param point
 * @param rectPoint
 *
 * @return  0: Not in the rectangle
 *          1: In the rectangle
 */
int check_point_in_rect(Point point,
                        Point rectPoint[4]);

/**
 * Check box intersect rectangle or not
 *
 * @param box
 * @param rectPoint
 *
 * @return  0: No intersection
 *          1: Have intersection
 */
int check_box_intersect_rect(Box box,
                             Point rectPoint[4]);

/**
 * String to point
 *
 * @param str
 *
 * @return [Point]
 */
Point string_to_point(const char* str);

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
                           int realScreenHeight);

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
int location_x_convert_rotate_270(int height, int startY, int backgroundWidth);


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
int location_y_convert_rotate_270(int startX);

#endif //SDK_LOCATION_UTILS_H
