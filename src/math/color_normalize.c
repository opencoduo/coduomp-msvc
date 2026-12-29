/* ColorNormalize: retail-order piece of color_math.c; color_math.c includes it in place
 * unless Q_UNIT_PIECES is defined. */
#include "q_math.h"

#include <limits.h>
#include <stdint.h>
#include <string.h>

#ifndef COLOR_MATH_C_DECLS
#define COLOR_MATH_C_DECLS

enum {
    COLOR_BYTE_SCALE = 255,
    COLOR_GREEN_SHIFT = 8,
    COLOR_BLUE_SHIFT = 16,
    COLOR_ALPHA_SHIFT = 24,
    COLOR_FISTP_I16_MINIMUM_EXCLUSIVE = -32769,
    COLOR_FISTP_I16_MAXIMUM_EXCLUSIVE = 32768
};
#endif

/*
 * ColorNormalize is likewise instruction-identical within the four Windows
 * images at 0x00434ba0, 0x3004cd00, 0x40004d10, and 0x20019d50.  The Linux
 * bodies at coduo_lnxded 0x0806ae56 and game RVA 0x0003ed26 agree on the same
 * behavior: zero produces white and returns +0.0f; otherwise a 1/max
 * reciprocal is narrowed once to binary32 and reused for three products.
 * Windows evaluates the reciprocal/products under PC=53 and loads scale first
 * for each multiply; Linux uses PC=64 and loads the input lane first.  The
 * load-order commutation of each single product is not a distinct computation.
 */
float ColorNormalize(const vec3_t input, vec3_t output)
{
    float maximum = input[0];

    if (input[1] > maximum) {
        maximum = input[1];
    }
    if (input[2] > maximum) {
        maximum = input[2];
    }

    if (maximum == 0.0f) {
        output[2] = 1.0f;
        output[1] = 1.0f;
        output[0] = 1.0f;
        return 0.0f;
    }

    {
        const float scale = 1.0f / maximum;
        output[0] = scale * input[0];
        output[1] = scale * input[1];
        output[2] = scale * input[2];
    }
    return maximum;
}
