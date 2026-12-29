/* CG_CubicInterpolate: retail cgame cg_shellshock (split from recovered_math_transform_leaves.c). */

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

// Source RVA: 0x3003b4d0
float CG_CubicInterpolate(float t, float p0, float p1, float p2, float p3)
{
    float a;

    /* 0x3003b4d0..0x3003b4ea: a stays in an st register before both uses. */
    a = p3 - p2 + p1 - p0;
    return ((p0 - p1 - a + a * t) * t + (p2 - p0)) * t + p1;
}
