// Source: uo_cgame_mp_x86.dll 0x30036070..0x300361c7
//
// CG_PredictPlayerState — public prediction wrapper and per-frame update of the
// aim-down-sight "view error" applied to the first-person view.
//
// The function does two things in sequence:
//
//  1. Unconditionally: run CG_PredictPlayerState_Internal
//     (0x30035800, return value discarded), then refresh the tracked view/camera
//     entity slot cg_entities[cgViewErrorEntityIndex]: copy the requested view
//     origin (cg.predictedPlayerState.psOrigin) into its lerpOrigin vec3 (+0x208) and
//     evaluate the slot's angle trajectory (apos, +0x30) at cg.time into its
//     lerpAngles vec3 (+0x214) via BG_EvaluateTrajectory. (The two vec3s are
//     the same fields CG_CalcEntityLerpPositions/CG_GetDObjOrientation use.)
//
//  2. Only while the local player is the active first-person player
//     (cg.snap->ps.playerStateFlags & PSF_ACTIVE_PLAYER) AND the ADS scope
//     overlay is active this frame (CG_GetWeapReticleZoom): step the ADS view-error
//     accumulators. The step fires exactly once per activation, latched by
//     cg.adsViewErrorLatched, and only when the current weapon defines a nonzero
//     error envelope (adsViewErrorMax != 0). Each step rolls a random magnitude in
//     [adsViewErrorMin, adsViewErrorMax], a random phase, and advances the x/y
//     accumulators by AngleMod(prev + trig(phase) * magnitude).
// The same-module PPC bank identifies this wrapper as
// CG_PredictPlayerState; the inner 0x30035800 routine is its adjacent
// CG_PredictPlayerState_Internal.
//
//   * cg_entities element stride is 0x288 (IMUL EAX,index,0x288; ADD EAX,base).
//   * The FUCOMPP at 0x300360f6 compares adsViewErrorMax against 0.0f and the
//     following JNP skips the step when they are equal (adsViewErrorMax == 0).
//   * Phase = (float)rand() * (1/32768) * 2*pi; the two .rdata constants are
//     [0x3007bec0] = 0x38000000 = 1/32768 (3.0517578e-05f; rand() spans
//     0..32767, so this maps it onto one full circle) and
//     [0x3007be44] = 0x40c90fdb = 2*pi (6.2831855f).
//   * FSINCOS leaves cosine in st(0) and sine in st(1): the code stores cos into
//     the +0x8 local and sin into the +0x4 local, then
//       cg.adsViewErrorAngles.x = AngleMod(cg.adsViewErrorAngles.x + sin*mag);
//       cg.adsViewErrorAngles.y = AngleMod(cg.adsViewErrorAngles.y + cos*mag);

#include <stdlib.h>
#include "client/cgame/globals.h"
#include "client/cgame/client_recovered.h"

void CG_PredictPlayerState(void)
{
    centity_t *cent;
    float frac;
    float magnitude;
    float angle;
    float s;
    float c;

    CG_PredictPlayerState_Internal();

    cent = &cg_entities[cg.predictedPlayerState.psClientNum];
    cent->lerpOrigin[0] = cg.predictedPlayerState.psOrigin[0];
    cent->lerpOrigin[1] = cg.predictedPlayerState.psOrigin[1];
    cent->lerpOrigin[2] = cg.predictedPlayerState.psOrigin[2];
    BG_EvaluateTrajectory(&cent->currentState.apos, cg.time, cent->lerpAngles);

    if (!(cg.snap->ps.playerStateFlags & PSF_ACTIVE_PLAYER) || !CG_GetWeapReticleZoom(&frac)) {
        cg.adsViewErrorLatched = 0;
        return;
    }

    if (cg.currentWeaponInfo->adsViewErrorMax == 0.0f) {
        return;
    }
    if (cg.adsViewErrorLatched) {
        return;
    }
    cg.adsViewErrorLatched = 1;

    magnitude = flrand(cg.currentWeaponInfo->adsViewErrorMin, cg.currentWeaponInfo->adsViewErrorMax);
    angle = (float)(rand() / 32768.0f) * 6.2831855f;
    BG_SinCos(angle, &s, &c);
    cg.adsViewErrorAngles[0] = AngleNormalize360(s * magnitude + cg.adsViewErrorAngles[0]);
    cg.adsViewErrorAngles[1] = AngleNormalize360(c * magnitude + cg.adsViewErrorAngles[1]);
}
