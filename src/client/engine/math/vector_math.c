#ifndef VECTOR_MATH_C_DECLS
#define VECTOR_MATH_C_DECLS
#include "vector_math.h"

#include "../platform/crt_boundary.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

#define FAST_FLOOR_BIAS 0.499999999068677425384521484375 /* 0.5 - 2^-30, 0x3fdfffffff000000 */
#endif /* VECTOR_MATH_C_DECLS */

#if !defined(VECTOR_MATH_C_PIECE) || VECTOR_MATH_C_PIECE == 1
/* Source: CoDUOMP.exe 0x00431110..0x004311ae.
 * Name: same-module Mac symbol gunrandom. Both random integers are stored to
 * float before scaling; Windows evaluates sine and cosine together with one
 * FSINCOS instruction. */
/* Retail stores each int-to-float conversion and divides by 32768 instead of
 * multiplying by its reciprocal: the body is compiled with /Op. */
#pragma optimize("p", on)
void gunrandom(float *x, float *y)
{
    float theta, r, s, c;

    theta = (float)coduo_crt_rand() / 32768.0f * 360.0f;
    r = (float)coduo_crt_rand() / 32768.0f;
    BG_SinCos(theta * 3.1415927410125732f / 180.0f, &s, &c);
    *x = c * r;
    *y = s * r;
}

#pragma optimize("", on)
#endif

#if !defined(VECTOR_MATH_C_PIECE) || VECTOR_MATH_C_PIECE == 3
/* Source: CoDUOMP.exe 0x004c5560..0x004c5580.
 * The exact double at 0x005b9bd0 is 0x3fdfffffff000000, or
 * 0.5 - 2^-30. The Windows x87 sequence subtracts it from the float input and
 * converts with FISTP under the active floating-point rounding mode. With the
 * engine's default round-to-nearest mode this is the source-level FastFloor
 * operation. The role-based name complements same-module Mac FastRound; that
 * platform emits no separate FastFloor symbol. */
int32_t FastFloor(float value)
{
    double bias = FAST_FLOOR_BIAS;
    int32_t result;

    __asm fld value
    __asm fsub bias
    __asm fistp result

    return result;
}
#endif
