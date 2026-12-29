/* VectorNormalize: retail-order piece of vector_normalization_geometry.c; vector_normalization_geometry.c includes it in place
 * unless Q_UNIT_PIECES is defined. */
#include "q_math.h"

#include <math.h>
#include <stdint.h>

#pragma intrinsic(sqrt, fabs)

float VectorNormalize(vec3_t vector)
{
    float length;

    /* The original binary32 squared-length store follows the complete sum;
     * the period compiler's evaluation settings must reproduce that boundary. */
    length = vector[0] * vector[0] + vector[1] * vector[1] + vector[2] * vector[2];
    length = (float)sqrt((double)length);
    if (length != 0.0f) {
        const float inverseLength = 1.0f / length;

        vector[0] = vector[0] * inverseLength;
        vector[1] = vector[1] * inverseLength;
        vector[2] = vector[2] * inverseLength;
    }
    return length;
}
