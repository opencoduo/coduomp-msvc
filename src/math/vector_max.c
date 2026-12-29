/* VectorMax: retail-order piece of q_math.c; q_math.c includes it in place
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
 * The four Windows bodies are instruction-identical: CoDUOMP.exe 0x004318a0,
 * cgame 0x30049a00, UI 0x400019d0, and game 0x20016a50.  Linux
 * coduo_lnxded 0x08066ae7 and game module RVA 0x0003a5c3 retain the same two
 * comparisons and binary32 return.  The Linux and Mac symbols establish
 * VectorMax as the canonical name; VectorMaxComponent and
 * VectorMaxComponent3 were reconstruction-local spellings.
 *
 * Each comparison selects the right operand when unordered.  The
 * greater-than-or-equal condition preserves that NaN behavior and the left-operand
 * choice for equal finite values and signed zero.
 */
float VectorMax(const vec3_t vector)
{
    const float maximum =
        vector[0] >= vector[1] ? vector[0] : vector[1];

    return maximum >= vector[2] ? maximum : vector[2];
}
