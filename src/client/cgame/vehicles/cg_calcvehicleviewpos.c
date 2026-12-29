// Source: uo_cgame_mp_x86.dll 0x30040810..0x30041541
//
// CG_CalcVehicleViewPos: place the vehicle-view camera (cg.refdef.vieworg and
// cg.refdefViewAngles) from the vehicle DObj tags, then trace it back from the
// vehicle body so it does not enter world geometry. Strings: "tag_chasecam"
// 0x3007a724, "thompson_MP" 0x3007a718, "tag_secondary_view" 0x3007a704,
// "tag_aimdownbarrel" 0x3007a6f0, "tag_barrel" 0x300771e0, "tag_body"
// 0x300771f8.

#include <math.h>
#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#define DotProduct(x, y) ((x)[0] * (y)[0] + (x)[1] * (y)[1] + (x)[2] * (y)[2])
#define VectorSubtract(a, b, c) ((c)[0] = (a)[0] - (b)[0], (c)[1] = (a)[1] - (b)[1], (c)[2] = (a)[2] - (b)[2])
#define VectorAdd(a, b, c) ((c)[0] = (a)[0] + (b)[0], (c)[1] = (a)[1] + (b)[1], (c)[2] = (a)[2] + (b)[2])
#define VectorCopy(a, b) ((b)[0] = (a)[0], (b)[1] = (a)[1], (b)[2] = (a)[2])
#define VectorScale(v, s, o) ((o)[0] = (v)[0] * (s), (o)[1] = (v)[1] * (s), (o)[2] = (v)[2] * (s))
#define VectorMA(v, s, b, o) ((o)[0] = (v)[0] + (b)[0] * (s), (o)[1] = (v)[1] + (b)[1] * (s), (o)[2] = (v)[2] + (b)[2] * (s))
#define VectorLength(v) ((float)sqrt(DotProduct(v, v)))

#define VEHICLE_VIEW_MODE_DRIVER 1
#define VEHICLE_VIEW_MODE_GUNNER 2
#define VEHICLE_VIEW_MODE_CHASE 5
#define VEHICLE_POSITION_GUNNER 2
#define VEHICLE_VIEW_SWAY_SCALE 2.0f
#define VEHICLE_VIEW_SWAY_RESET_MS 200
#define VEHICLE_VIEW_TRACE_CONTENTS (CONTENTS_SOLID | CONTENTS_GLASS | CONTENTS_VEHICLECLIP)
#define VEHICLE_VIEW_RETRACE_CONTENTS (CONTENTS_SOLID | CONTENTS_GLASS)


void CG_CalcVehicleViewPos(void)
{
    vec3_t mins = { -8, -8, -8 };
    vec3_t maxs = { 8, 8, 8 };
    centity_t *cent;
    DObj *obj;
    int viewMode;
    DObjSkelMat mat, tagMat;
    vec3_t offset;
    /* One function-scope vector: the gunner block's view angles and the
     * chase block's local offset share retail's home. trap_SetViewAngles
     * escapes it, so it is live through the whole function and pos gets its
     * own home after maxs (0x3004103d). */
    vec3_t angles;

    if (!(cg.predictedPlayerState.entityStateFlags & EF_IN_VEHICLE)) {
        return;
    }
    if (cg.predictedPlayerState.viewLockedEntityNum == ENTITYNUM_NONE) {
        return;
    }
    cent = &cg_entities[cg.predictedPlayerState.viewLockedEntityNum];
    obj = trap_GetDObj(cent->currentState.number);
    if (!obj) {
        return;
    }
    CG_CalcEntityLerpPositions(cent);
    viewMode = cent->currentState.stateFilter;

    if (viewMode == VEHICLE_VIEW_MODE_CHASE && cg.predictedPlayerState.adsFraction == 0.0f) {
        if (CG_DObjGetWorldTagMatrix(cent, obj, "tag_chasecam", &tagMat)) {
            VectorCopy(tagMat.origin, cg.refdef.vieworg);
        }
    } else if (cg.predictedPlayerState.vehiclePosition == VEHICLE_POSITION_GUNNER) {
        playerState_t ps;
        int cycle;
        float osc;
        axis_t axis;
        float upScale;

        ps = cg.predictedPlayerState;
        ps.currentWeapon = BG_GetWeaponIndexForName("thompson_MP");
        BG_CalculateWeaponPosition_Sway(&ps, cg_vehicleViewSwayPreviousViewAngles, cg_vehicleViewSwayOffset,
                                        cg_vehicleViewSwayViewAngles, VEHICLE_VIEW_SWAY_SCALE, cg.frametime);

        cycle = cg.time % 100;
        if (cycle > 50) {
            cycle = 100 - cycle;
        }
        osc = cycle * 0.02f;

        if (!CG_DObjGetWorldTagMatrix(cent, obj, CG_GetVehicleViewPosOriginTag(cg.predictedPlayerState.vehiclePosition), &mat)) {
            return;
        }
        VectorCopy(mat.origin, cg.refdef.vieworg);

        if (!CG_DObjGetWorldTagMatrix(cent, obj, "tag_secondary_view", &tagMat)) {
            angles[0] = -20;
            angles[1] = 0;
            angles[2] = 6.5f;
            VectorScale(mat.axis[0], angles[0], offset);
            VectorMA(offset, angles[1], mat.axis[1], offset);
            VectorMA(offset, angles[2], mat.axis[2], offset);
        } else {
            VectorSubtract(tagMat.origin, mat.origin, offset);
        }

        if ((cg.snap->ps.entityStateFlags & EF_FIRING) && !cent->currentState.hudTagMask) {
            VectorMA(offset, osc * -0.5f, mat.axis[0], offset);
        }

        VectorCopy(mat.axis[0], axis[0]);
        VectorCopy(mat.axis[1], axis[1]);
        VectorCopy(mat.axis[2], axis[2]);
        VectorMA(offset, cg_vehicleViewSwayOffset[0], mat.axis[0], offset);
        VectorMA(offset, cg_vehicleViewSwayOffset[1], mat.axis[1], offset);
        upScale = -cg_vehicleViewSwayOffset[2];
        VectorMA(offset, upScale, mat.axis[2], offset);
        VectorAdd(offset, cg.refdef.vieworg, cg.refdef.vieworg);

        AxisToAngles(axis, angles);
        cg.refdefViewAngles[0] = angles[0];
        cg.refdefViewAngles[2] = angles[2];
        angles[2] = 0;
        if (fabs(AngleNormalize180(cg.predictedPlayerState.viewAngles[0] - angles[0])) > 0.4f) {
            angles[0] -= cg.predictedPlayerState.deltaAngles[0] * (360.0f / 65536);
            angles[1] -= cg.predictedPlayerState.deltaAngles[1] * (360.0f / 65536);
            angles[2] = -(cg.predictedPlayerState.deltaAngles[2] * (360.0f / 65536));
            trap_SetViewAngles(angles);
        }

        if ((cg.snap->ps.entityStateFlags & EF_FIRING) && !cent->currentState.hudTagMask) {
            cg.refdefViewAngles[0] -= osc * 0.5f;
            cg.refdefViewAngles[1] += Q_SwayRand(2.3342339992523193f, 3.1978652477264404f, cg.time) * 0.25f;
        }
    } else if (!BG_AllowPlayerWeaponAtVehiclePos(cg.predictedPlayerState.vehicleType, cg.predictedPlayerState.vehiclePosition)
               && (cg.predictedPlayerState.adsFraction == 0.0f) == (viewMode != VEHICLE_VIEW_MODE_DRIVER)) {
        vec3_t delta, pos;
        axis_t axis;

        cg.refdefViewAngles[2] = 0;
        if (!CG_DObjGetWorldTagMatrix(cent, obj, CG_GetVehicleViewPosOriginTag(cg.predictedPlayerState.vehiclePosition), &mat)) {
            return;
        }
        if (CG_DObjGetWorldTagMatrix(cent, obj, "tag_chasecam", &tagMat)) {
            VectorSubtract(tagMat.origin, mat.origin, delta);
            if (cent->currentState.stateFilter == VEHICLE_VIEW_MODE_DRIVER) {
                VectorScale(delta, 2.5f, delta);
            }
        } else {
            VectorScale(mat.axis[0], -200, delta);
            VectorMA(delta, 0, mat.axis[1], delta);
            VectorMA(delta, 32, mat.axis[2], delta);
        }

        angles[0] = DotProduct(delta, mat.axis[0]);
        angles[1] = DotProduct(delta, mat.axis[1]);
        angles[2] = DotProduct(delta, mat.axis[2]);
        VectorCopy(mat.origin, cg.refdef.vieworg);

        AnglesToAxis(cg.refdefViewAngles, axis);
        VectorScale(axis[0], angles[0], offset);
        VectorMA(offset, angles[1], axis[1], offset);
        VectorMA(offset, angles[2], axis[2], offset);
        if (cent->currentState.stateFilter == VEHICLE_VIEW_MODE_GUNNER) {
            offset[2] *= 0.75f;
        }

        VectorAdd(offset, cg.refdef.vieworg, pos);
        if (cent->currentState.stateFilter == VEHICLE_VIEW_MODE_DRIVER && cg.predictedPlayerState.adsFraction != 0.0f) {
            VectorMA(pos, -135, axis[2], pos);
        }
        /* Mac shape (0x774..0x7f4 of its body): a stale-sample reset and a
         * pos - origin difference that the next statements overwrite. MSVC
         * removes both as dead stores; retail stores only the final copy. */
        if (cg.time - cg_vehicleViewSwayPrevTime > VEHICLE_VIEW_SWAY_RESET_MS) {
            VectorCopy(pos, cg_vehicleViewSwayOrigin);
        }
        VectorSubtract(pos, cg_vehicleViewSwayOrigin, offset);
        VectorCopy(pos, cg_vehicleViewSwayOrigin);
        cg_vehicleViewSwayPrevTime = cg.time;

        VectorSubtract(cg_vehicleViewSwayOrigin, mat.origin, offset);
        /* The Mac body recomputes each length in place (six sqrt calls).
         * Written that way, the two scale temporaries stay distinct and the
         * two VectorNormalize calls stay separate (0x30041127, 0x3004115d);
         * one shared limit variable tail-merges them into one call. */
        if (VectorLength(offset) > VectorLength(delta) * 2) {
            VectorNormalize(offset);
            VectorScale(offset, VectorLength(delta) * 2, offset);
            VectorAdd(offset, mat.origin, cg_vehicleViewSwayOrigin);
        } else if (VectorLength(offset) < VectorLength(delta) * 0.5f) {
            VectorNormalize(offset);
            VectorScale(offset, VectorLength(delta) * 0.5f, offset);
            VectorAdd(offset, mat.origin, cg_vehicleViewSwayOrigin);
        }
        VectorCopy(cg_vehicleViewSwayOrigin, cg.refdef.vieworg);
    } else if (viewMode == VEHICLE_VIEW_MODE_DRIVER
               && CG_DObjGetWorldTagMatrix(cent, obj, BG_GetVehiclePosTag(cg.predictedPlayerState.vehiclePosition), &tagMat)) {
        VectorMA(tagMat.origin, -12, tagMat.axis[0], cg.refdef.vieworg);
        VectorMA(cg.refdef.vieworg, 0, tagMat.axis[1], cg.refdef.vieworg);
        VectorMA(cg.refdef.vieworg, 32, tagMat.axis[2], cg.refdef.vieworg);
    } else if (CG_DObjGetWorldTagMatrix(cent, obj, "tag_aimdownbarrel", &tagMat)) {
        VectorCopy(tagMat.origin, cg.refdef.vieworg);
    } else {
        if (!CG_DObjGetWorldTagMatrix(cent, obj, cg_vehicleBarrelTagName, &tagMat)) {
            return;
        }
        VectorMA(tagMat.origin, 30, tagMat.axis[0], cg.refdef.vieworg);
        VectorMA(cg.refdef.vieworg, -3, tagMat.axis[1], cg.refdef.vieworg);
        VectorMA(cg.refdef.vieworg, 10, tagMat.axis[2], cg.refdef.vieworg);
    }

    {
        vec3_t start;
        trace_t trace;

        if (!CG_DObjGetWorldTagMatrix(cent, obj, cg_vehicleBodyTagName, &tagMat)) {
            VectorCopy(cg_entities[cg.predictedPlayerState.viewLockedEntityNum].lerpOrigin, start);
        } else {
            VectorCopy(tagMat.origin, start);
        }
        start[2] += 20;

        CG_Trace(&trace, start, mins, maxs, cg.refdef.vieworg, cg.predictedPlayerState.viewLockedEntityNum, VEHICLE_VIEW_TRACE_CONTENTS);
        if (trace.startsolid && (trace.contents & CONTENTS_VEHICLECLIP)) {
            CG_Trace(&trace, start, mins, maxs, cg.refdef.vieworg, cg.predictedPlayerState.viewLockedEntityNum, VEHICLE_VIEW_RETRACE_CONTENTS);
        }
        if (trace.fraction != 1.0) {
            cg.refdef.vieworg[0] = trace.endpos[0];
            cg.refdef.vieworg[1] = trace.endpos[1];
            cg.refdef.vieworg[2] = (1.0f - trace.fraction) * 32 + trace.endpos[2];
            CG_Trace(&trace, start, mins, maxs, cg.refdef.vieworg, cg.predictedPlayerState.viewLockedEntityNum, VEHICLE_VIEW_RETRACE_CONTENTS);
            VectorCopy(trace.endpos, cg.refdef.vieworg);
        }
    }
}

