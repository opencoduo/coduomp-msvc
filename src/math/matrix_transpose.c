/* MatrixTranspose: retail-order piece of q_math.c; q_math.c includes it in place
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
 * All six authoritative bodies transpose the same nine raw 32-bit words in
 * output row-major order:
 *
 *   CoDUOMP.exe                 0x00432b20
 *   uo_cgame_mp_x86.dll        0x3004ac80
 *   uo_ui_mp_x86.dll           0x40002c50
 *   uo_game_mp_x86.dll         0x20017cd0
 *   coduo_lnxded               0x0806881d
 *   game.mp.uo.i386.so         0x0003c429
 *
 * Each source word is loaded immediately before its destination store.  Keep
 * that progressive order: it preserves the original bit transport, including
 * NaN payloads, and the original overwrite behavior when the matrices alias.
 * The Linux game symbol and the supporting Mac module symbols retain the name
 * MatrixTranspose.
 */
void MatrixTranspose(const axis_t input, axis_t output)
{
    output[0][0] = input[0][0];
    output[0][1] = input[1][0];
    output[0][2] = input[2][0];
    output[1][0] = input[0][1];
    output[1][1] = input[1][1];
    output[1][2] = input[2][1];
    output[2][0] = input[0][2];
    output[2][1] = input[1][2];
    output[2][2] = input[2][2];
}
