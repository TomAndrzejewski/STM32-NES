/*
 * Geometry.h
 *
 *  Created on: 11 paz 2026
 *      Author: tomasz
 */

#ifndef SOURCES_INC_GEOMETRY_H_
#define SOURCES_INC_GEOMETRY_H_

#include <stdbool.h>

typedef struct {
    int x;
    int y;
} Point_t;

///	pixel:    3	                  p2
///           2 [ # | # | # | # ]
///		      1 [ # | # | # | # ]
///			  0 [ p1| # | # | # ]
///               0   1   2   3   4
///
/// p1.x = 0, p2.x = 4,
/// p1.y = 0, p2.y = 3
///
typedef struct {
    Point_t p1; ///< p1: left-bottom corner, belongs to the rect (inclusive)
    Point_t p2; ///< p2: right-top corner, just outside the rect (exclusive)
} Rect_t;

int RECT_CalcArea(const Rect_t* rect);
int RECT_CalcArea2(const Rect_t* rect);
int RECT_CalcXLen(const Rect_t* rect);
int RECT_CalcYLen(const Rect_t* rect);

void RECT_GetIntersection(const Rect_t* r1, const Rect_t* r2, Rect_t* result);

// True when the rects overlap or only touch each other
bool RECT_IsTouchOrOverlap(const Rect_t* commonRect);

// True when the rects share at least one pixel
bool RECT_IsOverlap(const Rect_t* commonRect);


#endif /* SOURCES_INC_GEOMETRY_H_ */
