// Source: uo_cgame_mp_x86.dll 0x3003fb60..0x3003ffb7

#include "../client_recovered.h"
#include "../globals.h"

#include <math.h>
#include <stdint.h>
#include <string.h>

/*
 * CG_OffsetFirstPersonView — add the first-person view-height, damage-kick,
 * movement-bob, lean, and impact-event offsets to the refdef origin and angles.
 * The sole call site is the first-person arm of CG_CalcViewValues,
 * the body reads/writes cg.refdef and cg.refdefViewAngles throughout, and the
 * same-module PPC name bank identifies this view helper as
 * CG_OffsetFirstPersonView.
 */

enum {
    CG_FIRST_PERSON_TRACE_HANDLE = 17,
    CG_IMPACT_KICK_RISE_MS = 150,
    CG_IMPACT_KICK_FALL_MS = 300,
    CG_IMPACT_KICK_TOTAL_MS = 450
};

void CG_OffsetFirstPersonView(void)
{
    float *origin;
    float *angles;
    vec3_t offset;
    float delta;
    float f;

    if (cg.nextSnap->ps.pmType == PM_TYPE_INTERMISSION) {
        return;
    }

    origin = cg.refdef.vieworg;
    angles = cg.refdefViewAngles;

    {
        bg_view_angle_state_t state;

        state.ps = &cg.predictedPlayerState;
        if (cg.damageDirLatestServerTime) {
            state.viewKickStartTime = cg.damageDirLatestServerTime - cg.predictedPlayerState.deltaTime;
        } else {
            state.viewKickStartTime = 0;
        }
        state.time = cg.time - cg.predictedPlayerState.deltaTime;
        state.viewKickPitch = cg.v_dmg_pitch;
        state.viewKickRoll = cg.v_dmg_roll;
        state.speed = cg.xyspeed;
        BG_CalculateViewAngles(&state, offset);
    }
    angles[0] += offset[0];
    angles[1] += offset[1];
    angles[2] += offset[2];

    if (cg.predictedPlayerState.entityStateFlags & EF_IN_VEHICLE) {
        origin[2] += 28.0f;
    } else {
        origin[2] += cg.predictedPlayerState.viewHeightCurrent;
    }

    if (cg.predictedPlayerState.entityStateFlags & EF_RESTRICTED_MASK) {
        return;
    }

    if (BG_GetInfoForWeapon(cg.snap->ps.currentWeapon)->weaponClass == WEAPCLASS_LMG &&
        cg.predictedPlayerState.adsFraction != 0.0f) {
        vec3_t proneAngles;
        vec3_t forward;
        vec3_t end;
        trace_t trace;

        proneAngles[0] = 0.0f;
        proneAngles[1] = cg.predictedPlayerState.proneDirection;
        proneAngles[2] = 0.0f;
        AngleVectors(proneAngles, forward, NULL, NULL);
        end[0] = origin[0] + forward[0] * (cg.predictedPlayerState.adsFraction * 19.0f);
        end[1] = origin[1] + forward[1] * (cg.predictedPlayerState.adsFraction * 19.0f);
        end[2] = origin[2] + forward[2] * (cg.predictedPlayerState.adsFraction * 19.0f);
        CG_Trace(&trace, origin, cg_firstPersonTraceMins, cg_firstPersonTraceMaxs, end, cg.snap->ps.psClientNum, CG_FIRST_PERSON_TRACE_HANDLE);
        if (!trace.allsolid) {
            origin[0] = trace.endpos[0];
            origin[1] = trace.endpos[1];
            origin[2] = trace.endpos[2];
        }
    }

    /* One variable carries the vertical bob and then the land delta; the
     * horizontal bob, land fraction and clamp height are three separate values.
     * Retail packs {vertical bob, cr, land delta} at esp+0xc and {horizontal
     * bob, land fraction, clamp} at esp+0x14 (stores 0x3003fd69, 0x3003fed6,
     * 0x3003ff3f, 0x3003ff8e); c2's packer gives that only for this grouping.
     * This block's first 81-record scheduler window ends after the land-delta
     * subtract only with the two code-free records of AngleVectors' Quake 3
     * right[0]/right[1] sums, which puts the int store after the lanes. */
    {
        vec3_t right;
        float bob;

        delta = BG_GetVerticalBobFactor(&cg.predictedPlayerState, cg.bobCyclePhase, cg.xyspeed, bg_bobMax.value);
        origin[2] += delta;
        bob = BG_GetHorizontalBobFactor(&cg.predictedPlayerState, cg.bobCyclePhase, cg.xyspeed, bg_bobMax.value);
        AngleVectors(angles, NULL, right, NULL);
        origin[0] = origin[0] + right[0] * bob;
        origin[1] = origin[1] + right[1] * bob;
        origin[2] = origin[2] + right[2] * bob;
    }

    delta = cg.time - cg.landTime;
    if (delta < 0) {
        cg.landTime = cg.time - CG_IMPACT_KICK_TOTAL_MS;
    }
    if (delta < CG_IMPACT_KICK_RISE_MS) {
        f = delta / CG_IMPACT_KICK_RISE_MS;
        cg.refdef.vieworg[2] += cg.landChange * f;
    } else if (delta < CG_IMPACT_KICK_TOTAL_MS) {
        delta -= CG_IMPACT_KICK_RISE_MS;
        f = 1.0f - delta / CG_IMPACT_KICK_FALL_MS;
        cg.refdef.vieworg[2] += cg.landChange * f;
    }

    CG_StepOffset();

    AddLeanToPosition(origin, angles[1], cg.predictedPlayerState.leanFraction, 16.0f, 20.0f);

    if (cg.refdef.vieworg[2] < cg.predictedPlayerState.psOrigin[2] + 8.0f) {
        cg.refdef.vieworg[2] = cg.predictedPlayerState.psOrigin[2] + 8.0f;
    }
}
