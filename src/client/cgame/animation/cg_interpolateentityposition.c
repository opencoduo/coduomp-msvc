// Source: uo_cgame_mp_x86.dll 0x30021bb0..0x30021d2a
//
// CG_InterpolateEntityPosition (0x30021bb0) — Q3/ET cg_ents.c shape, reached from
// CG_CalcEntityLerpPositions (0x30021d30) for TR_INTERPOLATE entities (and
// TR_LINEAR_STOP clients). Evaluates the current/next snapshot trajectories into
// two scratch vectors reused for position and angles, lerps the origin linearly
// and the angles with LerpAngle (0x3004bd00). Retail has no nextSnap NULL check.
// For an ET_PLAYER next state it then publishes the blended lean scalars and view
// angles into bgs.clientinfo[nextState.clientNum], as the non-smoothed sibling
// does, and clears lerpAngles[0]/[2]. Retail passes cent in ESI.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

void CG_InterpolateEntityPosition(centity_t *cent)
{
    vec3_t current, next;
    float f;
    clientInfo_t *ci;

    f = cg.frameInterpolation;

    BG_EvaluateTrajectory(&cent->currentState.pos, cg.snap->serverTime, current);
    BG_EvaluateTrajectory(&cent->nextState.pos, cg.nextSnap->serverTime, next);

    cent->lerpOrigin[0] = current[0] + f * (next[0] - current[0]);
    cent->lerpOrigin[1] = current[1] + f * (next[1] - current[1]);
    cent->lerpOrigin[2] = current[2] + f * (next[2] - current[2]);

    BG_EvaluateTrajectory(&cent->currentState.apos, cg.snap->serverTime, current);
    BG_EvaluateTrajectory(&cent->nextState.apos, cg.nextSnap->serverTime, next);

    cent->lerpAngles[0] = LerpAngle(current[0], next[0], f);
    cent->lerpAngles[1] = LerpAngle(current[1], next[1], f);
    cent->lerpAngles[2] = LerpAngle(current[2], next[2], f);

    if (cent->nextState.eType == ET_PLAYER) {
        ci = &bgs.clientinfo[cent->nextState.clientNum];
        ci->leanAmount = LerpAngle(cent->currentState.leanValue, cent->nextState.leanValue, f);
        ci->viewPitch = cent->lerpAngles[0];
        ci->viewYaw = cent->lerpAngles[1];
        ci->viewRoll = cent->lerpAngles[2];
        cent->lerpAngles[0] = 0.0f;
        cent->lerpAngles[2] = 0.0f;
        ci->leanFraction = LerpAngle(cent->currentState.leanf, cent->nextState.leanf, f);
    }
}
