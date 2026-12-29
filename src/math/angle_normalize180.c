#include "q_math.h"

#define ANGLE_HALF_CIRCLE 180.0f
#define ANGLE_FULL_CIRCLE 360.0f

/* Windows game RVA 0x18eb0; the BAMS pair is described in angle_normalization.c. */
float AngleNormalize180(float angle)
{
    float normalized = AngleNormalize360(angle);

    if (normalized > ANGLE_HALF_CIRCLE) {
        normalized -= ANGLE_FULL_CIRCLE;
    }
    return normalized;
}
