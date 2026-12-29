/* _VectorScale, _VectorMA: retail-order piece of q_math.c; q_math.c includes it in place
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
 * The retained original bodies perform three independent binary32 products
 * and stores in ascending lane order:
 *
 *   CoDUOMP.exe                 0x00431360
 *   uo_cgame_mp_x86.dll        0x300494c0
 *   uo_ui_mp_x86.dll           0x40001490
 *   uo_game_mp_x86.dll         0x20016510
 *   coduo_lnxded               0x0806641d
 *   game.mp.uo.i386.so         0x00039e4e
 *
 * Windows loads scale first while Linux loads the vector lane first.  That is
 * only a commutation of each single multiplication; the operation and its
 * binary32 store boundary are identical.  The selected x87 backend supplies
 * the platform precision policy without duplicating this source function.
 */
void _VectorScale(const vec3_t vector, float scale, vec3_t result)
{
    result[0] = vector[0] * scale;
    result[1] = vector[1] * scale;
    result[2] = vector[2] * scale;
}

/*
 * The corresponding multiply-add bodies use one unspilled multiply/add chain
 * per lane.  Windows emits FADD from memory while Linux loads start and uses
 * FADDP, but both retain the product live and store only the completed sum to
 * binary32.  The addresses are the `_VectorScale` addresses above plus 0x20
 * on Windows, and 0x38 in both Linux binaries (0x08066455 and RVA 0x00039e86).
 * The x87 backend, not a second function body, selects PC=53 or PC=64.
 */
void _VectorMA(const vec3_t start, float scale, const vec3_t direction,
               vec3_t result)
{
    result[0] = start[0] + scale * direction[0];
    result[1] = start[1] + scale * direction[1];
    result[2] = start[2] + scale * direction[2];
}
