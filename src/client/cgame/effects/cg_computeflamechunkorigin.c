// Source: uo_cgame_mp_x86.dll 0x30025990..0x30025c5c
//
// CG_FlameCalcOrg (0x30025990) — per-frame world position of a flame
// chunk. A bone-attached chunk transforms its bone-local position by the owner's
// world bone matrix; a free chunk is extrapolated along its drift direction with
// a vertical rise/fall term.
//
// ABI: LTCG passes the chunk in EBX; the time and the output vector are the two
// caller-cleaned stack arguments.
//
// Machine-code facts:
//   - The two elapsed times are (int time - double stamp) * 0.001f with a
//     binary32 multiply; the spawn delta is computed before the drift delta and
//     each re-FILDs the time (the drift operand's float conversion type keeps
//     the two int conversions from being shared).
//   - The bone path calls the original AnglesToAxis (0x3004c200) and
//     DObjSkel2MatrixMultiply43 (0x3004ab30), and reindexes cg_entities from
//     f->ownerInfoIndex after every call. Retail has no index or bone guards.
//   - CG_pow (0x3006bb20) is `_CIpow`; the clamp evaluates the pow chain twice.

#include "reference_client_crt.h"
#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"
#include "math/vector_macros.h"

#include <math.h>

#define VectorMA(v, s, b, o) ((o)[0] = (v)[0] + (b)[0] * (s), (o)[1] = (v)[1] + (b)[1] * (s), (o)[2] = (v)[2] + (b)[2] * (s))

#define CG_FLAME_CHUNK_STATIC_MODE_LIMIT 2 /* kind < 2 applies the size-dependent rise */

void CG_FlameCalcOrg(flameChunk_t *f, int32_t time, vec3_t out)
{
    float z;
    float driftRadius;
    float elapsedSpawn;
    float elapsedDrift;
    float sizeBias;
    float w;
    DObj *dobj;
    DObjSkelMat *boneMatrices;
    matrix43_t local;
    DObjSkelMat world;

    driftRadius = f->expansionRate * -1.5f;
    elapsedSpawn = (float)(time - f->spawnTime) * 0.001f;
    elapsedDrift = (float)((float)time - f->driftStartTime) * 0.001f;

    if (f->boneHandle) {
        if (!cg_entities[f->ownerInfoIndex].currentValid) {
            return;
        }
        dobj = (DObj *)trap_GetDObj(f->ownerInfoIndex);
        if (!dobj) {
            return;
        }
        CG_DObjCalcBone(dobj, &cg_entities[f->ownerInfoIndex], f->boneHandle - 1);
        boneMatrices = trap_DObjGetMatrixArray(dobj);
        AnglesToAxis(cg_entities[f->ownerInfoIndex].lerpAngles, local.axis);
        VectorCopy(cg_entities[f->ownerInfoIndex].lerpOrigin, local.origin);
        DObjSkel2MatrixMultiply43(&boneMatrices[f->boneHandle - 1], &local, &world);

        VectorCopy(world.origin, out);
        VectorMA(out, f->localPos[0], world.axis[0], out);
        VectorMA(out, f->localPos[1], world.axis[1], out);
        VectorMA(out, f->localPos[2], world.axis[2], out);
        return;
    }

    out[0] = f->localPos[0] + f->driftDir[0] * (elapsedDrift * f->driftSpeed);
    out[1] = f->localPos[1] + f->driftDir[1] * (elapsedDrift * f->driftSpeed);
    out[2] = z = f->localPos[2] + f->driftDir[2] * (elapsedDrift * f->driftSpeed);

    /* 1/290 rounds to 0x3b61fc78. */
    sizeBias = (1.0f - f->radius * 0.0034482758f) * 0.35f;
    if (0.65f * (float)pow(f->driftSpeed * 0.0011111111f, 2.0) + sizeBias < 0.0f) {
        w = 0.0f;
    } else {
        w = 0.65f * (float)pow(f->driftSpeed * 0.0011111111f, 2.0) + sizeBias;
        if (w > 1.0f) {
            w = 1.0f;
        }
    }

    out[2] = z - ((float)((f->kind < CG_FLAME_CHUNK_STATIC_MODE_LIMIT) * (1.0f - w) * elapsedDrift * elapsedSpawn * driftRadius)
                  + elapsedDrift * elapsedSpawn * f->expansionRate) * f->soundAmpRate;
}

