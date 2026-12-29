/* _VectorLength: retail-order piece of q_math.c; q_math.c includes it in place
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
 * The four authoritative Windows _VectorLength bodies are instruction-
 * identical apart from the image-local square-root target.  They accumulate
 * X^2 + Y^2 + Z^2 under the Windows PC=53 policy, pass the live ST0 value to
 * the CRT square root, and explicitly narrow its result to binary32:
 *
 *   CoDUOMP.exe                 0x00431400
 *   uo_cgame_mp_x86.dll        0x30049560
 *   uo_ui_mp_x86.dll           0x40001530
 *   uo_game_mp_x86.dll         0x200165b0
 *
 * The Linux bodies at coduo_lnxded 0x08066531 and game.mp.uo.i386.so RVA
 * 0x00039f6f use the same X,Y,Z fold under PC=64, store that sum to binary64,
 * call the platform double square root, and narrow to binary32.  A PC=53 x87
 * sum is exactly representable by the same binary64 carrier, so this boundary
 * does not create a distinct Windows computation.
 * None of the supporting PowerPC images retains a standalone traceback body.
 */
float _VectorLength(const vec3_t vector)
{
    float z = vector[2];
    float y = vector[1];
    float x = vector[0];

    return (float)sqrt((double)(x * x + y * y + z * z));
}
