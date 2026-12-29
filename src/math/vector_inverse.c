/* VectorInverse, Vector4Scale: retail-order piece of q_math.c; q_math.c includes it in place
 * unless Q_UNIT_PIECES is defined. */
#include "q_math.h"

#include <math.h>
#include <stdint.h>
#include <string.h>

#pragma intrinsic(acos, sqrt)

#ifndef Q_MATH_C_DECLS
#define Q_MATH_C_DECLS

/* Canonical Quake all-zero vector.  The original images retain identical
 * three-binary32 storage at CoDUOMP.exe 0x0058ec58,
 * uo_cgame_mp_x86.dll 0x30071f58, coduo_lnxded 0x080dd708, and in both game
 * modules.  Consumers take its address as a const vec3_t. */
const vec3_t vec3_origin = {0.0f, 0.0f, 0.0f};
#endif

/*
 * The original Windows bodies enter the x87 domain for each lane:
 *
 *   CoDUOMP.exe                 0x00431850
 *   uo_cgame_mp_x86.dll        0x300499b0
 *   uo_ui_mp_x86.dll           0x40001980
 *   uo_game_mp_x86.dll         0x20016a00
 *
 * Each lane is loaded with FLD, negated with FCHS, and stored with FSTP.  The
 * supporting Mac engine and game-module bodies likewise use LFS/FNEG/STFS.
 * Linux lowers the same unary negation to an integer sign-bit XOR.  This is a
 * compiler-lowering distinction, not a different source computation.
 */
void VectorInverse(vec3_t vector)
{
    vector[0] = -vector[0];
    vector[1] = -vector[1];
    vector[2] = -vector[2];
}

/*
 * All six authoritative bodies perform four separate binary32 multiplies and
 * stores in ascending lane order.  Windows loads scale first while Linux loads
 * the input lane first; that commutation of a single product does not change
 * the recovered computation.
 */
void Vector4Scale(const vec4_t input, float scale, vec4_t output)
{
    output[0] = input[0] * scale;
    output[1] = input[1] * scale;
    output[2] = input[2] * scale;
    output[3] = input[3] * scale;
}
