// Source: uo_cgame_mp_x86.dll 0x30020540..0x3002138e
//
// CG_Vehicle_DoControllers -- per-frame DObj tag setup and tread-dust effects
// for a vehicle entity. The body, turret and barrel tags take the snapshot
// angles lerped by cg.frameInterpolation. While the local player rides this
// vehicle as its gunner, the secondary base/gun tags follow the predicted view
// (relative to the vehicle axis, pitch-clamped); otherwise they lerp the
// snapshot. The jeep's steering wheel spins with the wheel angle. Each of the
// six wheel tags is traced to the ground, its local tag offset set from the
// contact point, and a surface-keyed tread effect played once the contact has
// moved more than 32 units. The Mac cgame symbol CG_Vehicle_DoControllers has
// the same callees.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"
#include "math/vector_macros.h"

#include <malloc.h>

/* Q3 q_shared.h vector macros; the Mac body clears all six angle vectors and
 * copies/subtracts/adds the follow-block vectors whole. */
#define VectorClear(a) ((a)[0] = (a)[1] = (a)[2] = 0)
#define VectorSubtract(a, b, c) ((c)[0] = (a)[0] - (b)[0], (c)[1] = (a)[1] - (b)[1], (c)[2] = (a)[2] - (b)[2])
#define VectorAdd(a, b, c) ((c)[0] = (a)[0] + (b)[0], (c)[1] = (a)[1] + (b)[1], (c)[2] = (a)[2] + (b)[2])
#define VectorScale(v, s, o) ((o)[0] = (v)[0] * (s), (o)[1] = (v)[1] * (s), (o)[2] = (v)[2] * (s))
/* One rand() per component: the macro repeats the scale expression. */
#define random() ((float)rand() / 32768.0f)
#define VectorMA(v, s, b, o) ((o)[0] = (v)[0] + (b)[0] * (s), (o)[1] = (v)[1] + (b)[1] * (s), (o)[2] = (v)[2] + (b)[2] * (s))
#include <stdlib.h>

#define VEH_PACKED_ANGLE_BIAS 127.0f
#define VEH_PACKED_ANGLE_RANGE 30.0f
#define VEH_STEERING_WHEEL_PITCH 210.0f
#define VEH_STEERING_WHEEL_SCALE 0.75f
#define VEH_STEERING_WHEEL_DRIVER_SCALE 4.0f
#define VEH_WHEEL_TRACE_HEIGHT 40.0f
#define VEH_WHEEL_TRACE_EXTRA 16.0f
#define VEH_WHEEL_TRAIL_MIN_MOVE 32.0f
#define VEH_WHEEL_TRAIL_MAX_MOVE 200.0f
#define VEH_WHEEL_TRAIL_DROP 10.0f
#define VEH_WHEEL_TRAIL_JITTER 8.0f

#define VEH_WHEEL_CONTENTS (CONTENTS_SOLID | CONTENTS_GLASS | CONTENTS_VEHICLECLIP)

enum {
    VEH_WHEEL_COUNT = 6,
    VEH_SEAT_DRIVER = 1,
    VEH_SEAT_GUNNER = 2,
    VEH_BASE_POSE_MODEL = 0
};


void CG_Vehicle_DoControllers(centity_t *cent, uint32_t *partBits)
{
    DObj *obj;
    vec3_t bodyAngles;
    vec3_t turretAngles;
    vec3_t barrelAngles;
    vec3_t wheelAngles;
    vec3_t baseAngles;
    vec3_t gunAngles;
    vec3_t steerAngles;
    float nextTime = 0; /* dead initializer: retail load schedule (0x30020a3a) */
    float prevTime;
    float time;
    float traceDist;
    float dist;
    float minDist;
    DObjSkelMat *boneMats;
    DObjSkelMat *boneMat;
    matrix43_t axis;
    vec3_t right;
    vec3_t wheelPos;
    vec3_t start;
    vec3_t end;
    vec3_t contact;
    vec3_t localOffset;
    trace_t trace;
    int bone;
    int effect;
    int i;

    obj = trap_GetDObj(cent->currentState.number);

    VectorClear(turretAngles);
    VectorClear(barrelAngles);
    VectorClear(bodyAngles);
    VectorClear(wheelAngles);
    VectorClear(baseAngles);
    VectorClear(gunAngles);

    bodyAngles[0] = LerpAngle(((float)cent->currentState.vehicleBodyPitchPacked - VEH_PACKED_ANGLE_BIAS) * VEH_PACKED_ANGLE_RANGE / VEH_PACKED_ANGLE_BIAS,
                              ((float)cent->nextState.vehicleBodyPitchPacked - VEH_PACKED_ANGLE_BIAS) * VEH_PACKED_ANGLE_RANGE / VEH_PACKED_ANGLE_BIAS,
                              cg.frameInterpolation);
    bodyAngles[2] = LerpAngle(((float)cent->currentState.vehicleBodyRollPacked - VEH_PACKED_ANGLE_BIAS) * VEH_PACKED_ANGLE_RANGE / VEH_PACKED_ANGLE_BIAS,
                              ((float)cent->nextState.vehicleBodyRollPacked - VEH_PACKED_ANGLE_BIAS) * VEH_PACKED_ANGLE_RANGE / VEH_PACKED_ANGLE_BIAS,
                              cg.frameInterpolation);

    barrelAngles[0] = LerpAngle(cent->currentState.vehicleBarrelPitch, cent->nextState.vehicleBarrelPitch, cg.frameInterpolation);
    turretAngles[1] = LerpAngle(cent->currentState.vehicleTurretYaw, cent->nextState.vehicleTurretYaw, cg.frameInterpolation);
    wheelAngles[1] = LerpAngle(cent->currentState.vehicleWheelAngle, cent->nextState.vehicleWheelAngle, cg.frameInterpolation);

    nextTime = cent->nextState.time * 0.001f;
    prevTime = cent->currentState.time * 0.001f;
    time = (nextTime - prevTime) * cg.frameInterpolation + prevTime;

    CG_DObjSetLocalTag(obj, cg_vehicleBodyTagName, partBits, bodyAngles, vec3_origin);
    CG_DObjSetLocalTag(obj, cg_vehicleTurretTagName, partBits, turretAngles, vec3_origin);
    CG_DObjSetLocalTag(obj, cg_vehicleBarrelTagName, partBits, barrelAngles, vec3_origin);

    if ((cg.snap->ps.entityStateFlags & EF_IN_VEHICLE) && cg.snap->ps.vehiclePosition == VEH_SEAT_GUNNER
        && cg.snap->ps.viewLockedEntityNum == cent->currentState.number) {
        playerState_t ps;
        vec3_t vehAngles;
        vec3_t viewAngles;
        vec3_t angles;
        vec3_t limited;
        vec3_t delta;
        axis_t viewAxis;
        axis_t vehAxis;
        axis_t invVehAxis;

        VectorCopy(cent->lerpAngles, vehAngles);
        VectorAdd(vehAngles, bodyAngles, vehAngles);

        ps = cg.predictedPlayerState;
        if (!(cg.snap->ps.playerStateFlags & PSF_FOLLOWING) && !cg.demoPlayback) {
            usercmd_t cmd;

            trap_GetUserCmd(trap_GetCurrentCmdNumber(), &cmd);
            PM_UpdateViewAngles(&ps, &cmd, CG_TraceCapsule);
        }

        VectorCopy(ps.viewAngles, viewAngles);
        AnglesToAxis(viewAngles, viewAxis);
        AnglesToAxis(vehAngles, vehAxis);
        MatrixTranspose(vehAxis, invVehAxis);
        MatrixMultiply(viewAxis, invVehAxis, vehAxis);
        AxisToAngles(vehAxis, angles);
        angles[2] = 0;

        /* The clamped copy and the difference are two vectors sharing one
         * packed frame slot (retail [ebp+0x14]): c2's packer needs both
         * entries to reproduce the retail frame. Mac calls
         * AngleNormalize180 three times here; LTCG merges the calls into
         * retail's single call (0x3002091e) with the same code. */
        VectorCopy(angles, limited);
        limited[0] = AngleNormalize180(limited[0]) < -cent->currentState.vehicleFollowPitchDownLimit ? -cent->currentState.vehicleFollowPitchDownLimit :
            AngleNormalize180(limited[0]) > cent->currentState.vehicleFollowPitchUpLimit ? cent->currentState.vehicleFollowPitchUpLimit : AngleNormalize180(limited[0]);
        VectorSubtract(limited, angles, delta);
        VectorAdd(delta, viewAngles, viewAngles);

        AnglesToAxis(viewAngles, viewAxis);
        AnglesToAxis(vehAngles, vehAxis);
        MatrixTranspose(vehAxis, invVehAxis);
        MatrixMultiply(viewAxis, invVehAxis, vehAxis);
        AxisToAngles(vehAxis, angles);

        baseAngles[1] = angles[1] - turretAngles[1];
        gunAngles[0] = angles[0];
    } else {
        baseAngles[1] = LerpAngle(cent->currentState.vehicleSecondaryBaseYaw, cent->nextState.vehicleSecondaryBaseYaw, cg.frameInterpolation);
        gunAngles[0] = LerpAngle(cent->currentState.vehicleSecondaryGunPitch, cent->nextState.vehicleSecondaryGunPitch, cg.frameInterpolation);
    }

    if (cent->currentState.vehicleType == VEHICLE_TYPE_4_WHEEL) {
        CG_DObjSetLocalTag(obj, cg_vehicleSecondaryBaseTagName, partBits, baseAngles, vec3_origin);
        CG_DObjSetLocalTag(obj, cg_vehicleSecondaryGunTagName, partBits, gunAngles, vec3_origin);
    } else {
        CG_DObjSetLocalTag(obj, bg_secondaryPlayerTagName, partBits, baseAngles, vec3_origin);
        CG_DObjSetLocalTag(obj, cg_vehicleSecondaryGunTagName, partBits, gunAngles, vec3_origin);
    }

    if (cent->currentState.vehicleType == VEHICLE_TYPE_4_WHEEL) {
        steerAngles[0] = VEH_STEERING_WHEEL_PITCH;
        steerAngles[1] = 0;
        if ((cg.snap->ps.entityStateFlags & EF_IN_VEHICLE) && cg.snap->ps.vehiclePosition == VEH_SEAT_DRIVER
            && cg.snap->ps.viewLockedEntityNum == cent->currentState.number && cg.snap->ps.adsFraction == 0) {
            steerAngles[2] = wheelAngles[1] * VEH_STEERING_WHEEL_DRIVER_SCALE;
        } else {
            steerAngles[2] = wheelAngles[1] * VEH_STEERING_WHEEL_SCALE;
        }
        CG_DObjSetLocalTag(obj, cg_vehicleSteeringWheelTagName, partBits, steerAngles, tv(2, 0, 0));
    }

    traceDist = cent->currentState.vehicleWheelTracePacked * 0.001f;
    boneMats = _alloca(trap_DObjNumBones(obj) * sizeof(DObjSkelMat));
    AngleVectors(cent->lerpAngles, axis.axis[0], right, axis.axis[2]);
    /* The left axis is stored through a pointer local. c2 numbers the
     * scalarised axis elements at their first direct reference, so axis[1] no
     * longer takes the lowest numbers here and the inlined
     * MatrixTransformVector43 lanes rank z, x, y as retail (fmul
     * [esi+eax+0x38] first, 0x30020d5a). Same stores and values. */
    {
        float *left = axis.axis[1];

        left[0] = 0 - right[0];
        left[1] = 0 - right[1];
        left[2] = 0 - right[2];
    }
    VectorCopy(cent->lerpOrigin, axis.origin);
    trap_XModelGetBasePose(obj, VEH_BASE_POSE_MODEL, boneMats);

    for (i = 0; i < VEH_WHEEL_COUNT; i++) {
        vec3_t dir;

        bone = trap_DObjGetBoneIndex(obj, cg_vehicleWheelTags[i]);
        if (bone < 0) {
            continue;
        }

        boneMat = &boneMats[bone];
        MatrixTransformVector43(boneMat->origin, &axis, wheelPos);
        VectorMA(wheelPos, VEH_WHEEL_TRACE_HEIGHT, axis.axis[2], start);
        VectorMA(wheelPos, -traceDist, axis.axis[2], end);

        if (trap_DObjSetRotTransIndex(obj, partBits, bone)) {
            CG_Trace(&trace, start, NULL, NULL, end, cent->currentState.number, VEH_WHEEL_CONTENTS);
            dist = (traceDist + VEH_WHEEL_TRACE_HEIGHT) * trace.fraction;
            minDist = VEH_WHEEL_TRACE_HEIGHT - traceDist;
            if (dist < minDist) {
                dist = minDist;
            }
            VectorMA(start, -dist, axis.axis[2], contact);
            MatrixTransposeTransformVector43(contact, &axis, localOffset);
            localOffset[0] -= boneMat->origin[0];
            localOffset[1] -= boneMat->origin[1];
            localOffset[2] -= boneMat->origin[2];

            if (wheelAngles[1] != 0 && (i == 0 || i == 1)) {
                CG_DObjSetLocalTagInternal(obj, wheelAngles, localOffset, bone);
            } else {
                CG_DObjSetLocalTagInternal(obj, NULL, localOffset, bone);
            }
        } else {
            VectorCopy(wheelPos, contact);
        }

        VectorMA(wheelPos, -(traceDist + VEH_WHEEL_TRACE_EXTRA), axis.axis[2], end);
        CG_Trace(&trace, start, NULL, NULL, end, cent->currentState.number, VEH_WHEEL_CONTENTS);

        if (!cg_vehicletrails.integer || !(trace.fraction < 1.0f)) {
            continue;
        }

        /* Mac compares the three lanes with vec3_origin's (f18..f20 from the
         * vec3_origin pointer); the const object folds to 0.0f here. */
        if ((cent->vehicleWheelLastOrigin[i][0] == vec3_origin[0] && cent->vehicleWheelLastOrigin[i][1] == vec3_origin[1] && cent->vehicleWheelLastOrigin[i][2] == vec3_origin[2])
            || VectorDistance(contact, cent->vehicleWheelLastOrigin[i]) > VEH_WHEEL_TRAIL_MAX_MOVE) {
            VectorCopy(contact, cent->vehicleWheelLastOrigin[i]);
            continue;
        }
        /* Both wheel-trail tests call VectorDistance, as the first does;
         * retail inlines it at this site. */
        if (!(VectorDistance(contact, cent->vehicleWheelLastOrigin[i]) > VEH_WHEEL_TRAIL_MIN_MOVE)) {
            continue;
        }

        dir[0] = contact[0] - cent->vehicleWheelLastOrigin[i][0];
        dir[1] = contact[1] - cent->vehicleWheelLastOrigin[i][1];
        dir[2] = contact[2] - cent->vehicleWheelLastOrigin[i][2];
        effect = VEH_TREAD_EFFECT_NONE;
        VectorNormalize(dir);
        VectorCopy(contact, cent->vehicleWheelLastOrigin[i]);

        switch ((trace.surfaceFlags >> SURFACE_TYPE_SHIFT) & SURFACE_TYPE_MASK) {
        case 18:
            effect = VEH_TREAD_EFFECT_TANK_SAND;
            break;
        case 10:
            effect = VEH_TREAD_EFFECT_TANK_GRASS;
            break;
        case 6:
            effect = VEH_TREAD_EFFECT_TANK_DIRT;
            break;
        case 11:
        case 17:
            effect = VEH_TREAD_EFFECT_TANK_ROCK;
            break;
        case 19:
            effect = VEH_TREAD_EFFECT_TANK_SNOW_ALT;
            break;
        case 12:
            effect = VEH_TREAD_EFFECT_TANK_SNOW;
            break;
        }
        if (effect && cent->currentState.vehicleType == VEHICLE_TYPE_4_WHEEL) {
            effect += VEH_TREAD_EFFECT_JEEP_OFFSET;
        }

        if (cent->currentState.vehicleType == VEHICLE_TYPE_4_WHEEL && (axis.axis[0][0] * dir[0] + axis.axis[0][1] * dir[1] + axis.axis[0][2] * dir[2] < 0 || i == 0 || i == 1)) {
            contact[2] -= VEH_WHEEL_TRAIL_DROP;
        } else {
            contact[2] += random() * VEH_WHEEL_TRAIL_JITTER;
        }

        if (effect && cgs.media.vehicleTreadEffects[effect]) {
            /* Q3 VectorScale puts the negated scale on the right of each
             * multiply; MSVC keeps FCHS ahead of FMUL (0x3002128f). */
            VectorScale(dir, -(random() * 0.5f + 0.25f), dir);
            trap_FX_PlayEffectID(cgs.media.vehicleTreadEffects[effect], contact, dir);
        }
    }

    if (cent->currentState.time < 0) {
        cent->miscTime = -1;
    } else {
        cent->miscTime = time * 1000.0f;
    }
}
