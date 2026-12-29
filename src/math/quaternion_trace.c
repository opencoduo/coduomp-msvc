#include "q_math.h"


#include <math.h>

#pragma intrinsic(atan2, sin)

/*
 * The complete quaternion trace/yaw cluster is shared by the Windows engine,
 * cgame, UI, and game module.  The four Windows copies are instruction-
 * identical apart from relocated constants and calls:
 *
 *                         engine      cgame       UI          game
 * QuatEigenTrace          0x4337f0    0x3004b950  0x40003920  0x200189a0
 * AngleEigenTrace         0x4338a0    0x3004ba00  0x400039d0  0x20018a50
 * QuatRatioEigenTrace     0x4338d0    0x3004ba30  0x40003a00  0x20018a80
 * RotationToYaw           0x433910    0x3004ba70  0x40003a40  0x20018ac0
 *
 * Linux retains the same public cluster in the dedicated engine at
 * 0x0806998f..0x08069b14 and in game.mp.uo.i386.so at RVAs
 * 0x0003d602..0x0003d7d6.  The Linux game symbols establish the canonical
 * names, including AngleEigenTrace; SinSquaredDegrees was only a descriptive
 * reconstruction name.
 */

/*
 * Windows folds the denominator w,z,y,x and returns the z,y,x numerator sum
 * live under PC=53.  Linux folds x,y,z,w, then explicitly stores the final
 * x,y,z sum to binary32 before reloading it.  The original MSVC compiler
 * retains the float return expression in ST0 after the local binary32 stores.
 */
float QuatEigenTrace(const vec4_t quaternion)
{
    float x = quaternion[0];
    float y = quaternion[1];
    float z = quaternion[2];
    float w = quaternion[3];

    x *= x;
    y *= y;
    z *= z;
    w = w * w + z + y + x;

    if (w != 0.0f) {
        w = 1.0f / w;
        x *= w;
        y *= w;
        z *= w;
        return z + y + x;
    }

    return 0.0f;
}

/*
 * Windows supplies a binary32 pi/180 operand directly to the x87 sine
 * intrinsic.  Linux multiplies by the exact binary64 pi/180 constant and
 * stores the product to binary64 for its system sin call.  Both square a
 * binary64 sine result and narrow the public result to binary32.
 */
float AngleEigenTrace(float degrees)
{
    const double sine = sin((double)(degrees * 0.01745329238474369f));

    return (float)(sine * sine);
}

/*
 * All six authoritative bodies conjugate the right operand, then evaluate
 * inverse(right) * left through the original second-times-first QuatMultiply
 * convention.  The Windows compiler inlines QuatInverse; Linux calls it.
 */
float QuatRatioEigenTrace(const vec4_t left, const vec4_t right)
{
    vec4_t inverse;
    vec4_t product;

    QuatInverse(right, inverse);
    QuatMultiply(left, inverse, product);
    return QuatEigenTrace(product);
}

/*
 * Both platforms explicitly store x*x, x*x+y*y, and 2/length to binary32.
 * Windows passes live x87 values to its atan2 intrinsic; Linux stores the
 * arguments to binary64 for the library call. Windows uses a float-derived
 * 180/pi value (57.2957763671875); Linux uses the exact binary64 value
 * 57.29577951308232.  The final result is binary32 on both platforms.
 */
float RotationToYaw(const vec2_t rotation)
{
    float x = rotation[0];
    float xSquared = x * x;
    float y = rotation[1];
    float lengthSquared = y * y + xSquared;
    lengthSquared = 2.0f / lengthSquared;

    return (float)(atan2((double)(rotation[0] * rotation[1] * lengthSquared),
                        (double)(1.0f - lengthSquared * xSquared)) * 57.2957763671875);
}
