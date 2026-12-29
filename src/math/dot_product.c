/* _DotProduct: retail-order piece of q_math.c; q_math.c includes it in place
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
 * The original out-of-line Quake helper is `_DotProduct`; `DotProduct` was
 * recovered as a function name in two trees even though the authoritative
 * game-module symbol and same-family naming retain the leading underscore.
 * All four Windows bodies below are instruction-identical and accumulate
 * Z, then Y, then X, leaving the result live in ST0:
 *
 *   CoDUOMP.exe                 0x004312e0
 *   uo_cgame_mp_x86.dll        0x30049440
 *   uo_ui_mp_x86.dll           0x40001410
 *   uo_game_mp_x86.dll         0x20016490
 *
 * Both Linux bodies instead accumulate X, then Y, then Z: coduo_lnxded
 * 0x08066333 and game.mp.uo.i386.so RVA 0x00039d64.  The source interface is
 * binary32 even though native i386 returns the unspilled x87 value in ST0.
 * None of the supporting PowerPC images retains a standalone traceback body.
 */
float _DotProduct(const vec3_t left, const vec3_t right)
{
    return left[0] * right[0] + left[1] * right[1] + left[2] * right[2];
}
