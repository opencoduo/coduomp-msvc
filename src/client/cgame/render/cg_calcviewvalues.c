// Source: uo_cgame_mp_x86.dll 0x30041a30..0x30041e1c

#include "../client_recovered.h"
#include "math/vector_macros.h"

#include <math.h>
#include <stdint.h>
#include <string.h>

/*
 * CG_CalcViewValues builds the current frame's renderer refdef and returns true
 * when either the view-origin collision trace clipped the camera or the final
 * view-projection pass reported its special mark-render result.
 * CG_CalcViewValues is the same-module PPC name whose behavior and call
 * graph match this dispatcher; no size correspondence is used.
 */

#define CG_BOB_CYCLE_DIVISOR        255.0f
#define CG_BOB_PHASE_TWO_PI           6.2831855f
#define CG_VIEW_COLLISION_DOWN         8.0f
#define CG_VIEW_COLLISION_UP         200.0f

enum {
    CG_LADDER_JUMP_SPEED_DELAY = 500,
    CG_VIEW_COLLISION_MASK = 0x20,
    CG_VIEW_COLLISION_HANDLE = 32,
    CG_VIEW_TRACE_EXCLUDE_NONE = -1
};

qboolean CG_CalcViewValues(void)
{
    playerState_t *ps;
    qboolean clipped;

    clipped = qfalse;
    memset(&cg.refdef, 0, sizeof(cg.refdef));

    if (cg.lockedViewFace) {
        CG_CalcCubemapViewValues();
        return qfalse;
    }

    CG_CalcVrect();

    if (cg.screenReadyState) {
        CG_Error(cg_cinematicCameraUnavailableMessage);
    }

    ps = &cg.predictedPlayerState;

    if (ps->pmType == PM_TYPE_INTERMISSION) {
        VectorCopy(ps->psOrigin, cg.refdef.vieworg);
        VectorCopy(ps->viewAngles, cg.refdefViewAngles);
        AnglesToAxis(cg.refdefViewAngles, cg.refdef.viewaxis);
        return CG_CalcFov();
    }

    {
        float bobCycle = ps->bobCycle & 255;
        cg.bobCyclePhase = (float)(bobCycle / CG_BOB_CYCLE_DIVISOR * CG_BOB_PHASE_TWO_PI) + CG_BOB_PHASE_TWO_PI;
    }
    /* Inlined BG_GetSpeed 0xe7d0; volatile: retail stores, reloads and restores the _CIsqrt root (0x30041b96..0x30041b9e). */
    {
        float speed;

        if (cg.predictedPlayerState.playerStateFlags & PMF_LADDER) {
            if (cg.time - cg.predictedPlayerState.lastJumpCommandTime < CG_LADDER_JUMP_SPEED_DELAY) {
                speed = 0.0f;
            } else {
                speed = cg.predictedPlayerState.velocity[2];
            }
        } else {
            volatile float length = (float)sqrt((double)(cg.predictedPlayerState.velocity[0] * cg.predictedPlayerState.velocity[0]
                                                         + cg.predictedPlayerState.velocity[1] * cg.predictedPlayerState.velocity[1]));
            speed = length;
        }
        cg.xyspeed = speed;
    }

    CG_CalcVehicleViewValues();

    /* Copying through the Q3 ps pointer keeps the error-decay adds reading
     * cg.refdef.vieworg (0x30041c64), not the forwarded ps origin. */
    VectorCopy(ps->psOrigin, cg.refdef.vieworg);
    VectorCopy(ps->viewAngles, cg.refdefViewAngles);

    if (cg_errorDecay.value > 0) {
        float t;
        float f;

        t = cg.time - cg.predictedErrorTime;
        f = (cg_errorDecay.value - t) / cg_errorDecay.value;
        if (f > 0 && f < 1) {
            cg.refdef.vieworg[0] = cg.refdef.vieworg[0] + cg.predictedError[0] * f;
            cg.refdef.vieworg[1] = cg.refdef.vieworg[1] + cg.predictedError[1] * f;
            cg.refdef.vieworg[2] = cg.refdef.vieworg[2] + cg.predictedError[2] * f;
        } else {
            cg.predictedErrorTime = 0;
        }
    }

    CG_CalcTurretViewValues();

    if (cg.renderingThirdPerson) {
        CG_OffsetThirdPersonView();
    } else if ((cg.predictedPlayerState.entityStateFlags & EF_IN_VEHICLE) &&
               cg.predictedPlayerState.viewLockedEntityNum != ENTITYNUM_NONE) {
        CG_CalcVehicleViewPos();
    } else {
        CG_OffsetFirstPersonView();
    }

    if (cg.predictedPlayerState.pmType != PM_TYPE_NOCLIP) {
        vec3_t end;

        end[0] = cg.refdef.vieworg[0];
        end[1] = cg.refdef.vieworg[1];
        end[2] = cg.refdef.vieworg[2];
        end[2] -= CG_VIEW_COLLISION_DOWN;
        if (CG_PointContents(end, CG_VIEW_TRACE_EXCLUDE_NONE, CG_VIEW_COLLISION_MASK)) {
            vec3_t start;
            trace_t trace;

            start[0] = cg.refdef.vieworg[0];
            start[1] = cg.refdef.vieworg[1];
            start[2] = cg.refdef.vieworg[2];
            start[2] += CG_VIEW_COLLISION_UP;
            CG_Trace(&trace, start, cg_viewCollisionMins, cg_viewCollisionMaxs, end, CG_VIEW_TRACE_EXCLUDE_NONE, CG_VIEW_COLLISION_HANDLE);
            if (trace.fraction < 1.0f) {
                cg.refdef.vieworg[0] = trace.endpos[0];
                cg.refdef.vieworg[1] = trace.endpos[1];
                cg.refdef.vieworg[2] = trace.endpos[2];
                clipped = qtrue;
            }
        }
    }

    AnglesToAxis(cg.refdefViewAngles, cg.refdef.viewaxis);

    if (CG_CalcFov() || clipped) {
        return qtrue;
    }
    return qfalse;
}
