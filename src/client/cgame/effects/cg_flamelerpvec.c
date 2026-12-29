/* CG_FlameLerpVec: retail cgame cg_flamethrower (split from cg_emitplayerflamechunks.c). */

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"
#include "math/vector_macros.h"

#include <math.h>
#include <stdlib.h>

#define VectorClear(a) ((a)[0] = (a)[1] = (a)[2] = 0)
#define VectorSubtract(a, b, c) ((c)[0] = (a)[0] - (b)[0], (c)[1] = (a)[1] - (b)[1], (c)[2] = (a)[2] - (b)[2])
#define VectorAdd(a, b, c) ((c)[0] = (a)[0] + (b)[0], (c)[1] = (a)[1] + (b)[1], (c)[2] = (a)[2] + (b)[2])
#define VectorScale(v, s, o) ((o)[0] = (v)[0] * (s), (o)[1] = (v)[1] * (s), (o)[2] = (v)[2] * (s))
#define VectorMA(v, s, b, o) ((o)[0] = (v)[0] + (b)[0] * (s), (o)[1] = (v)[1] + (b)[1] * (s), (o)[2] = (v)[2] + (b)[2] * (s))
#define random() (rand() / 32768.0f)
#define FLAME_CLAMP(x, lo, hi) ((x) < (lo) ? (lo) : (x) > (hi) ? (hi) : (x))
#define CG_FLAME_SIZE_MAX(f) (*(float *)&(f)->startSpeedBits)

#define FLAME_LIFETIME 1666.0f
#define FLAME_CHUNK_KIND_STREAM 0
#define FLAME_CHUNK_KIND_FIRST 1

/* Quake 3 VectorLength as the macro the unit's later pieces use
 * (cg_moveflamechunk.c); retail keeps no VectorLength body. */
#define DotProduct(x, y) ((x)[0] * (y)[0] + (x)[1] * (y)[1] + (x)[2] * (y)[2])
#define VectorLength(v) ((float)sqrt(DotProduct(v, v)))

/* The complement is a named local. The standalone body is unchanged, but
 * in CG_FireFlameChunks' inlined copies the factor ranks as a local instead of a
 * CSE tuple, so the thisRight lerp multiplies from[1]/from[2] first as retail
 * (0x30024a03..0x30024a35). */
static void CG_FlameLerpVec(const vec3_t to, const vec3_t from, float lerp, vec3_t out)
{
    float inv = 1.0f - lerp;

    VectorScale(from, inv, out);
    VectorMA(out, lerp, to, out);
}
