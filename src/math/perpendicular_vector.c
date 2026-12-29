/* PerpendicularVector: retail-order piece of vector_normalization_geometry.c; vector_normalization_geometry.c includes it in place
 * unless Q_UNIT_PIECES is defined. */
#include "q_math.h"

#include <math.h>
#include <stdint.h>

#pragma intrinsic(sqrt, fabs)

/*
 * PerpendicularVector is byte-identical within the four Windows targets at
 * 0x00432270/0x3004a3d0/0x400023a0/0x20017420.  Those bodies unroll the scan
 * and widen exact binary32 absolute values into binary64 scratch slots.  Linux
 * scans the same three lanes in a loop at engine 0x080676b4 and game RVA
 * 0x0003b28f.  Both choose only a strict decrease, then call the shared
 * projection and normalization functions; neither detail changes the result.
 */
void PerpendicularVector(vec3_t output, const vec3_t source)
{
    float minimum = 1.0f;
    int32_t position = 0;
    vec3_t axis;

    {
        int32_t lane = 0;
        for (; lane < 3; ++lane) {
            if (fabs((double)source[lane]) < minimum) {
                minimum = fabs((double)source[lane]);
                position = lane;
            }
        }
    }
    axis[0] = axis[1] = axis[2] = 0.0f;
    axis[position] = 1.0f;
    ProjectPointOnPlane(output, axis, source);
    (void)VectorNormalize(output);
}
