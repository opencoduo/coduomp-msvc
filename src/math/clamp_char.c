/* ClampChar, ClampShort: retail-order piece of q_math.c; q_math.c includes it in place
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
 * The clamp thresholds and lower-before-upper branch order agree in all six
 * authoritative bodies.  The four Windows bodies return ClampChar through AL
 * and ClampShort through AX.  Both Linux bodies happen to sign-extend the
 * result across EAX, but the i386 System V ABI leaves the upper EAX bits
 * unspecified for signed-char and signed-short returns; this is compiler
 * output variation, not a different source signature:
 *
 *   CoDUOMP.exe                 0x00431200, 0x00431210
 *   uo_cgame_mp_x86.dll        0x30049360, 0x30049370
 *   uo_ui_mp_x86.dll           0x40001330, 0x40001340
 *   uo_game_mp_x86.dll         0x200163b0, 0x200163c0
 *   coduo_lnxded               0x0806618e, 0x080661be
 *   game.mp.uo.i386.so         0x00039b6e, 0x00039b9e
 *
 * The supporting Mac client ClampChar at PEF file offset 0x000dd450 performs
 * the same comparisons and signed-byte in-range conversion.
 */
int8_t ClampChar(int32_t value)
{
    if (value < INT8_MIN) {
        return INT8_MIN;
    }
    if (value > INT8_MAX) {
        return INT8_MAX;
    }
    return (int8_t)value;
}

int16_t ClampShort(int32_t value)
{
    if (value < INT16_MIN) {
        return INT16_MIN;
    }
    if (value > INT16_MAX) {
        return INT16_MAX;
    }
    return (int16_t)value;
}
