/* _VectorSubtract, _VectorAdd: retail-order piece of q_math.c; q_math.c includes it in place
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
 * The retained original bodies agree on lane order and operation width:
 *
 *   CoDUOMP.exe                 0x00431300, 0x00431320, 0x00431340
 *   uo_cgame_mp_x86.dll        0x30049460, 0x30049480, 0x300494a0
 *   uo_ui_mp_x86.dll           0x40001430, 0x40001450, 0x40001470
 *   uo_game_mp_x86.dll         0x200164b0, 0x200164d0, 0x200164f0
 *   coduo_lnxded               0x08066366, 0x080663aa, 0x080663ee
 *   game.mp.uo.i386.so         0x00039d97, 0x00039ddb, 0x00039e1f
 *
 * Add and subtract load two binary32 operands, perform one operation, then
 * immediately store binary32 for each lane.  The copy bodies move three raw
 * 32-bit words, in ascending lane order; the separately compiled _VectorCopy
 * retains those moves and the original behavior when vectors alias by a lane.
 */
void _VectorSubtract(const vec3_t first, const vec3_t second, vec3_t result)
{
    result[0] = first[0] - second[0];
    result[1] = first[1] - second[1];
    result[2] = first[2] - second[2];
}

void _VectorAdd(const vec3_t first, const vec3_t second, vec3_t result)
{
    result[0] = first[0] + second[0];
    result[1] = first[1] + second[1];
    result[2] = first[2] + second[2];
}
