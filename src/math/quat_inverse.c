/* QuatInverse: retail-order piece of q_math.c; q_math.c includes it in place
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
 * All six authoritative bodies negate the quaternion vector part in ascending
 * lane order and copy the scalar part as one raw binary32 word:
 *
 *   CoDUOMP.exe                 0x00433640
 *   uo_cgame_mp_x86.dll        0x3004b7a0
 *   uo_ui_mp_x86.dll           0x40003770
 *   uo_game_mp_x86.dll         0x200187f0
 *   coduo_lnxded               0x0806972e
 *   game.mp.uo.i386.so         0x0003d381
 *
 * The Linux game dynamic symbol directly preserves the name QuatInverse.
 * Base Quake 3 contains no QuatInverse or QuatConjugate routine that would
 * override that original-symbol evidence; the engine's recovered
 * QuatConjugate name was therefore normalized here.
 *
 * Windows enters the x87 domain separately for lanes 0..2 through
 * FLD/FCHS/FSTP. Linux lowers the same unary negation to integer sign-bit XOR.
 * That lowering distinction does not require separate recovered source.
 */
void QuatInverse(const vec4_t input, vec4_t output)
{
    output[0] = -input[0];
    output[1] = -input[1];
    output[2] = -input[2];
    memcpy(&output[3], &input[3], sizeof(output[3]));
}
