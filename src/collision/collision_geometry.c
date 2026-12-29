#include "collision_geometry.h"


#include <math.h>
#include <stdint.h>
#include <string.h>


enum {
    CM_VECTOR_AXIS_COUNT = 3
};

#define CM_FAST_INV_SQRT_MAGIC 0x5f3759df

/*
 * Complete collision projection/distance cluster:
 *
 *   CoDUOMP.exe   0x00425e20..0x00425ff8
 *   coduo_lnxded  0x08057c66..0x08057fe2
 *
 * The signatures and geometric decisions agree.  The whole-function bodies
 * below preserve genuine compiler/platform differences in x87 operation
 * order and binary32 spill points.
 */

void CM_ProjectPointOntoLine(const vec3_t point, const vec3_t linePoint,
                             const vec3_t lineDirection, vec3_t projected)
{
    float deltaX;
    float deltaY;
    float deltaZ;

    deltaX = point[0] - linePoint[0];
    deltaY = point[1] - linePoint[1];
    deltaZ = point[2] - linePoint[2];
    projected[0] = (deltaZ * lineDirection[2] + deltaY * lineDirection[1] + deltaX * lineDirection[0]) *
                       lineDirection[0] + linePoint[0];
    projected[1] = (deltaZ * lineDirection[2] + deltaY * lineDirection[1] + deltaX * lineDirection[0]) *
                       lineDirection[1] + linePoint[1];
    projected[2] = (deltaZ * lineDirection[2] + deltaY * lineDirection[1] + deltaX * lineDirection[0]) *
                       lineDirection[2] + linePoint[2];
}

float CM_DistanceSquaredPointToSegment(const vec3_t point, const vec3_t start, const vec3_t end,
                                       const vec3_t direction)
{
    vec3_t projected;
    int32_t axis;

    CM_ProjectPointOntoLine(point, start, direction, projected);

    for (axis = 0; axis < CM_VECTOR_AXIS_COUNT; axis++) {
        if (projected[axis] > start[axis] && projected[axis] > end[axis])
            break;
        if (projected[axis] < start[axis] && projected[axis] < end[axis])
            break;
    }

    /* Retail 0x425efd: the in-range tail follows the loop exit directly. */
    if (axis < CM_VECTOR_AXIS_COUNT) {
        if (fabs(projected[axis] - start[axis]) < fabs(projected[axis] - end[axis]))
            return CM_DistanceSquared(start, point);
        return CM_DistanceSquared(end, point);
    }
    return CM_DistanceSquared(projected, point);
}

long double CM_DistanceSquared(const vec3_t start, const vec3_t end)
{
    const long double deltaX =
        (long double)end[0] - (long double)start[0];
    const long double deltaY =
        (long double)end[1] - (long double)start[1];
    const long double deltaZ =
        (long double)end[2] - (long double)start[2];
    return (deltaZ * deltaZ + deltaY * deltaY) + deltaX * deltaX;
}

/* The Quake 3 Q_rsqrt seed with a second Newton step, times the input. */
float CM_FastSqrt(float number)
{
    long i;
    float x2;
    float y;

    x2 = number * 0.5f;
    y = number;
    i = *(long *)&y;
    i = CM_FAST_INV_SQRT_MAGIC - (i >> 1);
    y = *(float *)&i;
    y = y * (1.5f - y * y * x2);
    y = y * (1.5f - y * y * x2);
    return number * y;
}

#undef CM_FAST_INV_SQRT_MAGIC
