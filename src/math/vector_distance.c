/* VectorDistance .. VectorDistanceSquared2D: retail-order piece of q_math.c; q_math.c includes it in place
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
 * The four authoritative Windows vector-distance clusters are instruction-
 * identical after normalizing their local square-root target:
 *
 *                              3D       3D squared  2D       2D squared
 *   CoDUOMP.exe                0x431450 0x4314a0    0x4314e0 0x431520
 *   uo_cgame_mp_x86.dll       0x300495b0 0x30049600 0x30049640 0x30049680
 *   uo_ui_mp_x86.dll          0x40001580 0x400015d0 0x40001610 0x40001650
 *   uo_game_mp_x86.dll        0x20016600 0x20016650 0x20016690 0x200166d0
 *
 * Windows computes and stores the deltas, then folds Z,Y,X or Y,X
 * under PC=53 (every Windows module compiles this unit /Op).  The square-root variants feed the live sum to _CIsqrt and
 * narrow its result to binary32.  The squared variants return the live ST0
 * value through the source-level binary32 interface.
 *
 * Linux computes and stores second-first deltas, then folds X,Y,Z or X,Y
 * under PC=64.  Its square-root variants store the complete sum directly to
 * binary64 for sqrt(double), then narrow the result to binary32.  The engine
 * bodies are at 0x0806657b, 0x080665e0, 0x08066631, and 0x0806667b; the game
 * module bodies are at RVAs 0x00039fc9, 0x0003a03e, 0x0003a08f, and
 * 0x0003a0e9.  Only the three-term 3D folds require distinct source bodies;
 * the two-term 2D forms are normalized below.
 * GetFreeCueSpot's Linux call and Windows inlined body establish second-first
 * argument order for VectorDistanceSquared.
 */
float VectorDistance(const vec3_t first, const vec3_t second)
{
    vec3_t difference;

    difference[0] = second[0] - first[0];
    difference[1] = second[1] - first[1];
    difference[2] = second[2] - first[2];
    return (float)sqrt((double)(difference[0] * difference[0] + difference[1] * difference[1] + difference[2] * difference[2]));
}

float VectorDistanceSquared(const vec3_t first, const vec3_t second)
{
    vec3_t difference;

    difference[0] = second[0] - first[0];
    difference[1] = second[1] - first[1];
    difference[2] = second[2] - first[2];
    return difference[0] * difference[0] + difference[1] * difference[1] + difference[2] * difference[2];
}

/*
 * The 2D pair has the same computation on both platforms. Windows reverses
 * each stored delta and commutes the two squared terms; negation disappears on
 * squaring and a two-term addition has no reassociation. The selected x87
 * backend still supplies PC=53 or PC=64 before the common return boundary.
 */
float VectorDistance2D(const vec3_t first, const vec3_t second)
{
    vec2_t difference;

    difference[0] = second[0] - first[0];
    difference[1] = second[1] - first[1];
    return (float)sqrt((double)(difference[0] * difference[0] + difference[1] * difference[1]));
}

float VectorDistanceSquared2D(const vec3_t first, const vec3_t second)
{
    vec2_t difference;

    difference[0] = second[0] - first[0];
    difference[1] = second[1] - first[1];
    return difference[0] * difference[0] + difference[1] * difference[1];
}
