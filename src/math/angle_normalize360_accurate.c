/* AngleNormalize360Accurate, AngleNormalize180Accurate: retail-order piece of angle_normalization.c; angle_normalization.c includes it in place
 * unless Q_UNIT_PIECES is defined. */
#include "q_math.h"

#include <stdint.h>

#define ANGLE_SHORT_SCALE 182.04445f
#define ANGLE_SHORT_TO_DEGREES 0.0054931640625f
#define ANGLE_HALF_CIRCLE 180.0f
#define ANGLE_FULL_CIRCLE 360.0f

#ifndef ANGLE_NORMALIZATION_C_DECLS
#define ANGLE_NORMALIZATION_C_DECLS

enum {
    ANGLE_SHORT_MASK = 65535
};
#endif

/*
 * The loop-based Accurate pair likewise agrees behaviorally. Every add or
 * subtract is stored back to binary32 before the next comparison. Supporting
 * Mac client/game symbols use these canonical Quake3 names as well. The
 * Windows cgame bodies are 0x3004bec0 and 0x3004bf40; the Windows UI bodies
 * are 0x40003e90 and 0x40003f10.
 */
float AngleNormalize360Accurate(float angle)
{
    /* The reference retains the original loop without the seed's progress guard. */
    if (angle < 0.0f) {
        /* Each update is stored to binary32 before the next comparison. */
        do {
            angle += ANGLE_FULL_CIRCLE;
        } while (angle < 0.0f);
        return angle;
    }

    if (angle >= ANGLE_FULL_CIRCLE) {
        do {
            angle -= ANGLE_FULL_CIRCLE;
        } while (angle >= ANGLE_FULL_CIRCLE);
    }
    return angle;
}

float AngleNormalize180Accurate(float angle)
{
    /* The reference retains the original loop without the seed's progress guard. */
    if (angle <= -ANGLE_HALF_CIRCLE) {
        do {
            angle += ANGLE_FULL_CIRCLE;
        } while (angle <= -ANGLE_HALF_CIRCLE);
    } else if (angle > ANGLE_HALF_CIRCLE) {
        do {
            angle -= ANGLE_FULL_CIRCLE;
        } while (angle > ANGLE_HALF_CIRCLE);
    }
    return angle;
}
