#include "../client_recovered.h"
#include "math/vector_macros.h"


// Source: uo_cgame_mp_x86.dll 0x30021a30..0x30021ba5
//
// CG_LoopFx (eType 10 handler; cent in EAX). Keeps the emitter's next
// time marching with cg.time at a fixed (int-truncated) interval, skips frames
// within one interval, culls by squared distance from the predicted view origin
// (VectorDistanceSquared inlined from q_math, /Op) when a cull radius is set, then
// plays the effect oriented along angles2-slot direction when it is nonzero
// (traps 0xe8 / 0xe7). Shares CG_PlayFx's invalid-id diagnostic (0x30077150).
// cg.time is signed here (retail JLE/JL/JG).

void CG_LoopFx(centity_t *cent)
{
    entityState_t *es;
    int interval;
    float radius;
    int fxId;
    qhandle_t handle;
    float x, y, z;

    es = &cent->currentState;

    if (cg.time > cent->loopedFxNextTime) {
        interval = es->loopedFxInterval;
        if (cg.time - cent->loopedFxNextTime < interval)
            return;
        do {
            cent->loopedFxNextTime += interval;
        } while (cg.time - cent->loopedFxNextTime > interval);
    } else {
        cent->loopedFxNextTime = cg.time;
    }

    radius = es->loopedFxCullRadius;
    if (radius != 0.0f) {
        if (VectorDistanceSquared(cg.predictedPlayerState.psOrigin, cent->lerpOrigin) >= radius * radius)
            return;
    }

    fxId = es->loopedFxId;
    if (fxId <= 0 || fxId >= 80) {
        CG_Printf("ERROR: CG_PlayFx called with invalid effect id %i\n", fxId);
        return;
    }

    handle = cgs.effectDefs[fxId];
    /* Squared length in the q_math _VectorLength shape: copy z, y, x, then
     * fold x, y, z. */
    z = es->effectEndOrigin[2];
    y = es->effectEndOrigin[1];
    x = es->effectEndOrigin[0];
    if (x * x + y * y + z * z != 0.0f)
        trap_FX_PlayEffectID(handle, cent->lerpOrigin, es->effectEndOrigin);
    else
        trap_FX_PlaySimpleEffectID(handle, cent->lerpOrigin);
}
