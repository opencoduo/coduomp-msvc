/* VectorNormalize4D, VectorNormalizeFast, VectorNormalize2: retail-order piece of vector_normalization_geometry.c; vector_normalization_geometry.c includes it in place
 * unless Q_UNIT_PIECES is defined. */
#include "q_math.h"

#include <math.h>
#include <stdint.h>

#pragma intrinsic(sqrt, fabs)

float VectorNormalize4D(vec4_t vector)
{
    float length;

    length = vector[0] * vector[0] + vector[1] * vector[1] + vector[2] * vector[2] + vector[3] * vector[3];
    length = (float)sqrt((double)length);
    if (length != 0.0f) {
        const float inverseLength = 1.0f / length;

        vector[0] = vector[0] * inverseLength;
        vector[1] = vector[1] * inverseLength;
        vector[2] = vector[2] * inverseLength;
        vector[3] = vector[3] * inverseLength;
    }
    return length;
}

void VectorNormalizeFast(vec3_t vector)
{
    float inverseLength;

    inverseLength = Q_rsqrt(vector[0] * vector[0] + vector[1] * vector[1] + vector[2] * vector[2]);
    vector[0] = vector[0] * inverseLength;
    vector[1] = vector[1] * inverseLength;
    vector[2] = vector[2] * inverseLength;
}

float VectorNormalize2(const vec3_t input, vec3_t output)
{
    float length;

    /* Match VectorNormalize's single squared-length rounding boundary. */
    length = input[0] * input[0] + input[1] * input[1] + input[2] * input[2];
    length = (float)sqrt((double)length);
    if (length != 0.0f) {
        const float inverseLength = 1.0f / length;

        output[0] = input[0] * inverseLength;
        output[1] = input[1] * inverseLength;
        output[2] = input[2] * inverseLength;
    } else {
        output[2] = 0.0f;
        output[1] = 0.0f;
        output[0] = 0.0f;
    }
    return length;
}
