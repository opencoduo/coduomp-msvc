// Source: uo_cgame_mp_x86.dll 0x30045550..0x30045c01
//
// CG_FakeTrajectoryEffects - synthesize up to eight spread trajectories from a
// weapon tag and emit the first non-client bullet impact or tracer. DObj tag
// matrices, weapon spread, traces and bullet effects prove this identity.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <stdint.h>
#include <stdlib.h>

enum {
    FAKE_TRAJECTORY_COUNT = 8,
    FAKE_TRAJECTORY_ENTITY_LIMIT = 1024,
    FAKE_TRAJECTORY_TRACE_MASK = 0x2802031,
    FAKE_TRAJECTORY_VEHICLE_MASK = 0x10000,
    FAKE_TRAJECTORY_SURF_NOIMPACT = 0x4
};

#define FAKE_TRAJECTORY_RAND_RANGE 32768.0f
#define FAKE_TRAJECTORY_PITCH_LIMIT 5.0f
#define FAKE_TRAJECTORY_YAW_LIMIT 2.0f
#define FAKE_TRAJECTORY_AIM_DISTANCE 10240.0f

#define DotProduct(x, y) ((x)[0] * (y)[0] + (x)[1] * (y)[1] + (x)[2] * (y)[2])
#define VectorSubtract(a, b, c) ((c)[0] = (a)[0] - (b)[0], (c)[1] = (a)[1] - (b)[1], (c)[2] = (a)[2] - (b)[2])
#define VectorCopy(a, b) ((b)[0] = (a)[0], (b)[1] = (a)[1], (b)[2] = (a)[2])
#define VectorMA(v, s, b, o) ((o)[0] = (v)[0] + (b)[0] * (s), (o)[1] = (v)[1] + (b)[1] * (s), (o)[2] = (v)[2] + (b)[2] * (s))

/* Bullet muzzle packet: the game module's weapon_muzzle_t layout. */
typedef struct {
    vec3_t forward;
    vec3_t right;
    vec3_t up;
    vec3_t muzzleTrace;
    vec3_t gunForward;
    const weaponInfo_t *weapDef;
} cg_weaponParms_t;

void CG_FakeTrajectoryEffects(int32_t entityNum, int32_t weaponIndex, const char *tagName)
{
    float spread;
    float tracerChance = cg_tracerChance.value;
    vec3_t dir;
    int32_t i;
    vec3_t end;
    vec3_t angles;
    axis_t axis;
    trace_t trace;
    cg_weaponParms_t wp;
    vec3_t desired;
    DObjSkelMat tagMat;
    trace_t vehicleTrace;
    centity_t *cent;
    DObj *obj;
    float pitch;
    float yaw;
    float scale;

    if (cg_fakeTrajectoryTime == cg.time && cg_fakeTrajectoryEntity == entityNum) {
        return;
    }
    cg_fakeTrajectoryTime = cg.time;
    cg_fakeTrajectoryEntity = entityNum;
    if (entityNum < 0 || entityNum >= FAKE_TRAJECTORY_ENTITY_LIMIT) {
        return;
    }

    cent = &cg_entities[entityNum];
    obj = (DObj *)trap_GetDObj(entityNum);
    wp.weapDef = BG_GetInfoForWeapon(weaponIndex);
    if (wp.weapDef && (wp.weapDef->ammoType == WEAPON_AMMO_TYPE_LMG || wp.weapDef->ammoType == WEAPON_AMMO_TYPE_HMG || wp.weapDef->ammoType == WEAPON_AMMO_TYPE_UMG)) {
        tracerChance = cg_tracerChanceLMG.value;
    }

    CG_DObjGetWorldTagMatrix(cent, obj, tagName, &tagMat);

    if (tagName && !Q_stricmp(tagName, "tag_altfire")) {
        /* Steer the alt-fire tag toward the camera's aim point, at most five
         * degrees of pitch and two of yaw. */
        AnglesToAxis(cg.snap->ps.viewAngles, axis);
        end[0] = axis[0][0] * FAKE_TRAJECTORY_AIM_DISTANCE + cg.refdef.vieworg[0];
        end[1] = axis[0][1] * FAKE_TRAJECTORY_AIM_DISTANCE + cg.refdef.vieworg[1];
        end[2] = axis[0][2] * FAKE_TRAJECTORY_AIM_DISTANCE + cg.refdef.vieworg[2];
        CG_Trace(&trace, cg.refdef.vieworg, vec3_origin, vec3_origin, end, entityNum, FAKE_TRAJECTORY_TRACE_MASK);
        if (trace.startsolid || trace.allsolid) {
            CG_Printf("%i: bullet started in solid\n", cg.time);
        }

        wp.gunForward[0] = trace.endpos[0] - tagMat.origin[0];
        wp.gunForward[1] = trace.endpos[1] - tagMat.origin[1];
        wp.gunForward[2] = trace.endpos[2] - tagMat.origin[2];
        VectorNormalize(wp.gunForward);
        vectoangles(tagMat.axis[0], angles);
        vectoangles(wp.gunForward, desired);

        dir[0] = AngleSubtract(angles[0], desired[0]);
        dir[1] = AngleSubtract(angles[1], desired[1]);
        if (dir[0] < -FAKE_TRAJECTORY_PITCH_LIMIT) {
            pitch = -FAKE_TRAJECTORY_PITCH_LIMIT;
        } else if (dir[0] > FAKE_TRAJECTORY_PITCH_LIMIT) {
            pitch = FAKE_TRAJECTORY_PITCH_LIMIT;
        } else {
            pitch = dir[0];
        }
        if (dir[1] < -FAKE_TRAJECTORY_YAW_LIMIT) {
            yaw = -FAKE_TRAJECTORY_YAW_LIMIT;
        } else if (dir[1] > FAKE_TRAJECTORY_YAW_LIMIT) {
            yaw = FAKE_TRAJECTORY_YAW_LIMIT;
        } else {
            yaw = dir[1];
        }
        angles[0] = AngleSubtract(angles[0], pitch);
        angles[1] = AngleSubtract(angles[1], yaw);
        angles[2] = AngleSubtract(angles[2], 0.0f);
        AngleVectors(angles, axis[0], axis[1], axis[2]);
    } else {
        VectorCopy(tagMat.axis[0], axis[0]);
        VectorCopy(tagMat.axis[1], axis[1]);
        VectorCopy(tagMat.axis[2], axis[2]);
        AxisToAngles(axis, desired);
    }

    VectorCopy(axis[0], wp.forward);
    VectorCopy(axis[1], wp.right);
    VectorCopy(axis[2], wp.up);
    VectorCopy(wp.forward, wp.gunForward);
    VectorCopy(tagMat.origin, wp.muzzleTrace);

    for (i = 0; i < FAKE_TRAJECTORY_COUNT; i++) {
        spread = (float)rand() / FAKE_TRAJECTORY_RAND_RANGE * wp.weapDef->maxSpread + wp.weapDef->hipSpreadStandMin;
        BG_Bullet_Endpos(spread, end, wp.forward);
        CG_Trace(&trace, wp.muzzleTrace, vec3_origin, vec3_origin, end, entityNum, FAKE_TRAJECTORY_TRACE_MASK);
        if (tagName && !Q_stricmp(tagName, "tag_altfire")) {
            CG_Trace(&vehicleTrace, wp.muzzleTrace, vec3_origin, vec3_origin, end, entityNum, FAKE_TRAJECTORY_VEHICLE_MASK);
        } else {
            CG_Trace(&vehicleTrace, wp.muzzleTrace, vec3_origin, vec3_origin, end, ENTITYNUM_WORLD, FAKE_TRAJECTORY_VEHICLE_MASK);
        }
        if (vehicleTrace.fraction < trace.fraction && vehicleTrace.entityNum != ENTITYNUM_NONE && cg_entities[vehicleTrace.entityNum].currentValid && cg_entities[vehicleTrace.entityNum].currentState.eType == ET_VEHICLE) {
            trace = vehicleTrace;
        }

        if (trace.entityNum < MAX_CLIENTS) {
            continue;
        }

        if (trace.fraction < 1.0f) {
            if (!(trace.surfaceFlags & FAKE_TRAJECTORY_SURF_NOIMPACT)) {
                VectorSubtract(trace.endpos, wp.muzzleTrace, dir);
                VectorNormalize(dir);
                scale = DotProduct(trace.normal, dir) * -2.0f;
                VectorMA(dir, scale, trace.normal, dir);
                CG_BulletHitEvent(entityNum, trace.endpos, trace.normal, dir, weaponIndex, (trace.surfaceFlags >> 20) & 31, entityNum + 1, 1 + (tagName == cg_muzzleTagNames[5]));
            } else if ((float)rand() / FAKE_TRAJECTORY_RAND_RANGE < tracerChance) {
                CG_SpawnTracer(wp.muzzleTrace, trace.endpos, weaponIndex);
            }
        } else if ((float)rand() / FAKE_TRAJECTORY_RAND_RANGE < tracerChance) {
            CG_SpawnTracer(wp.muzzleTrace, trace.endpos, weaponIndex);
        }
        return;
    }
}
