// Source: uo_cgame_mp_x86.dll 0x30048260..0x30048451
//
// CG_SpawnTracer — spawn a moving LINE bullet-tracer as an LE_MOVING_TRACER local
// entity that travels from the shot START point toward the shot END point. This is the
// alternate-path twin of CG_Tracer (0x30048a00): where that function builds
// tracer polygon endpoints directly for the current frame, this one allocates a
// self-animating localEntity_t whose TR_LINEAR trajectory carries the tracer along the
// ray over its lifetime (CG_AddMovingTracer renders it each frame until it expires).
// The
// name CG_SpawnTracer is the caller-observed placeholder already carried in
// client_recovered.h for 0x30048260; it is corroborated here by the body: the same
// bg_weaponInfos[weapon]->ammoType in {3,4,5} mode select and the same
// cg_tracerLengthMode{A,B} twins as CG_AddMovingTracer / CG_Tracer, the same
// LEF_TRACER_MODE_A flag, and it hangs a LE_MOVING_TRACER (leType==2) entity on the
// cg_activeLocalEntities list via CG_AllocLocalEntity. Exact CoD symbol unproven; role
// name kept.
//
// ABI (mixed register/stack, proven from this body + the sole caller CG_BulletTrajectoryEffects's
// non-7 branch at 0x30048e40..0x30048e4b: `MOV EAX,impactOrigin; LEA ECX,&muzzle;
// PUSH weapon; CALL; ADD ESP,4`):
//   register EAX -> endOrigin   (vec3, shot end point;   read as end[0..2] at +0/+4/+8)
//   register ECX -> startOrigin (vec3, shot start point; read as start[0..2] at +0/+4/+8)
//   stack  arg0  -> weapon      (int; index into bg_weaponInfos[] for length/flag select)
// caller-cleaned (bare RET; caller does ADD ESP,4). The register/stack split is an i386
// calling-convention detail; recovered here as ordered C parameters with no attribute
// (the syntax-only build does not require one).

#include "reference_client_crt.h"
#include "../client_recovered.h"
#include "../globals.h"
#include "../platform/crt_boundary.h"

#include <math.h>

/* With /Op, intrinsic sqrt calls _CIsqrt on the unrounded st0 sum (0x30048388). */
#pragma intrinsic(sqrt)

#include <stdint.h>
#include <stdlib.h>
#include "math/vector_macros.h"

/*
 * Exact constants read by this function:
 *   float @0x3007bff8 = -1000.0f  (ms/sec sign-flipped scale in the endTime formula)
 *   float @0x304506e8 = cg_tracerLengthLMG.value  (mode-A tracer length; .data)
 *   float @0x30530668 = cg_tracerLength.value  (mode-B tracer length; .data)
 *   float @0x304556c8 = cg_tracerSpeed        (tracer travel speed, units/s; .data)
 *   int32 @0x304831ac = cg.frametime  (current client frame duration, ms)
 *   int32 @0x304831b0 = cg.time       (current client time base, ms)
 * The -1000.0f is a .rdata pool constant (dumped via objdump -s -j .rdata); the rest are
 * mutable .data floats/ints declared in globals.h.
 */

void CG_SpawnTracer(const vec3_t startOrigin, const vec3_t endOrigin, int32_t weapon)
{
    const weaponInfo_t *weaponInfo;
    vec3_t start;
    vec3_t end;
    vec3_t dir;
    float dist;
    float tracerLength;
    localEntity_t *le;
    int32_t startDither;
    int32_t startTime;

    weaponInfo = (weaponInfo_t *)BG_GetInfoForWeapon(weapon);
    VectorCopy(startOrigin, start);
    VectorCopy(endOrigin, end);
    dir[0] = end[0] - start[0];
    dir[1] = end[1] - start[1];
    dir[2] = end[2] - start[2];
    dist = VectorNormalize(dir);

    /* Machine-gun ammo types use the LMG tracer length. */
    if (weaponInfo && (weaponInfo->ammoType == WEAPON_AMMO_TYPE_LMG || weaponInfo->ammoType == WEAPON_AMMO_TYPE_HMG ||
                       weaponInfo->ammoType == WEAPON_AMMO_TYPE_UMG)) {
        tracerLength = cg_tracerLengthLMG.value;
    } else {
        tracerLength = cg_tracerLength.value;
    }
    if (dist < tracerLength) {
        return;
    }

    /* Pull the end point back by the tracer length. */
    tracerLength = -tracerLength;
    end[0] = tracerLength * dir[0] + end[0];
    end[1] = tracerLength * dir[1] + end[1];
    end[2] = tracerLength * dir[2] + end[2];

    {
        /* Mac CG_BulletTrajectoryEffects: VectorDistance, inlined; retail stores and
         * reloads its result before dist (0x3004838d). */
        volatile float length = VectorDistance(start, end);
        dist = length;
    }

    le = CG_AllocLocalEntity();
    le->leType = LE_MOVING_TRACER;
    if (weaponInfo && (weaponInfo->ammoType == WEAPON_AMMO_TYPE_LMG || weaponInfo->ammoType == WEAPON_AMMO_TYPE_HMG ||
                       weaponInfo->ammoType == WEAPON_AMMO_TYPE_UMG)) {
        le->leFlags = LEF_TRACER_MODE_A;
    }

    /* Spread coincident tracer spawns across the frame. */
    if (cg.frametime) {
        startDither = (rand() % cg.frametime) / 2;
    } else {
        startDither = 0;
    }
    startTime = cg.time - startDither;
    le->endTime = startTime - (int)(dist * -1000.0f / cg_tracerSpeed.value);
    le->pos.trType = TR_LINEAR;
    le->pos.trTime = startTime;
    VectorCopy(start, le->pos.trBase);
    le->pos.trDelta[0] = cg_tracerSpeed.value * dir[0];
    le->pos.trDelta[1] = cg_tracerSpeed.value * dir[1];
    le->pos.trDelta[2] = cg_tracerSpeed.value * dir[2];
}
