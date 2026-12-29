#include "bg_animation.h"
#include "bg_animation_services.h"
#include "bg_vehicle.h"

#include "math/q_math.h"

#include <math.h>
#include <stdint.h>

#pragma intrinsic(fabs)

/*
 * Windows cgame/game are instruction-identical after relocated addresses are
 * normalized:
 *
 *   BG_SwingAngles  0x30004330 / 0x20004330
 *   BG_PlayerAngles 0x30004550 / 0x20004550
 *
 * Linux game retains the canonical symbols at RVA 0x0001d9b4 and 0x0001dbac.
 * Supporting Mac cgame/game retain both names, equal per-pair sizes, and the
 * same call graph. Linux spills each updated angle to binary32 before calling
 * AngleMod; Windows carries the add/subtract directly into its inline BAMS
 * conversion. The reference expresses those operations with float locals and
 * AngleMod; /Op preserves their original binary32 assignment boundaries.
 */

void BG_SwingAngles(float target, float deadband, float maxDeviation,
                    float stepScale, float *angle, qboolean *active)
{
    float step;
    float delta;

    if (*active == qfalse) {
        delta = AngleSubtract(*angle, target);
        if (!(delta > deadband) && !(-deadband > delta)) {
            return;
        }
        *active = qtrue;
    }

    delta = AngleSubtract(target, *angle);
    step = (float)fabs(delta) * 0.05f;
    if (step < 0.5f) {
        step = 0.5f;
    }

    if (delta >= 0.0f) {
        step = (float)bg.frameTime * step * stepScale;
        if (step >= delta) {
            step = delta;
            *active = qfalse;
        } else {
            *active = qtrue;
        }
        *angle = AngleMod(*angle + step);
    } else if (delta < 0.0f) {
        step = -((float)bg.frameTime * step * stepScale);
        if (step <= delta) {
            step = delta;
            *active = qfalse;
        } else {
            *active = qtrue;
        }
        *angle = AngleMod(*angle + step);
    }

    delta = AngleSubtract(target, *angle);
    if (delta > maxDeviation) {
        *angle = AngleMod(target - maxDeviation);
    } else if (delta < -maxDeviation) {
        *angle = AngleMod(target + maxDeviation);
    }
}

void BG_PlayerAngles(const entityState_t *entity, clientInfo_t *clientInfo)
{
    float viewPitch;
    float torsoMaximum;
    float leanAmount;
    vec3_t legsAngles = {0.0f, 0.0f, 0.0f};
    vec3_t torsoAngles = {0.0f, 0.0f, 0.0f};
    vec3_t viewAngles;
    uint32_t moveType;

    /* Mac game and cgame call GetLeanFraction(leanFraction) here and discard the
     * result; LTCG inlines the pure call away. */
    GetLeanFraction(clientInfo->leanFraction);
    leanAmount = clientInfo->leanAmount;
    viewAngles[0] = clientInfo->viewPitch;
    viewAngles[1] = clientInfo->viewYaw;
    viewAngles[2] = clientInfo->viewRoll;
    viewAngles[1] = AngleMod(viewAngles[1]);

    if ((entity->eFlags & EF_RESTRICTED_MASK) &&
        !BG_AllowPlayerWeaponAtVehiclePos((vehicle_type_t)((entity->vehicleAnimState & VEHICLE_ANIM_STATE_TYPE_MASK) >> VEHICLE_ANIM_STATE_TYPE_SHIFT),
                                        entity->vehicleAnimState & VEHICLE_ANIM_STATE_POS_MASK)) {
        clientInfo->torsoYawActive = qtrue;
        clientInfo->leanActive = qtrue;
        clientInfo->legsYawActive = qtrue;
    } else if (BG_GetConditionValue(clientInfo, ANIM_COND_MOVETYPE, qfalse) & BG_ANIM_CLIMB_MOVE_TYPE_MASK) {
        clientInfo->torsoYawActive = qtrue;
        clientInfo->leanActive = qtrue;
        clientInfo->legsYawActive = qtrue;
    } else if (!(BG_GetConditionValue(clientInfo, ANIM_COND_MOVETYPE, qfalse) & BG_ANIM_IDLE_MOVE_TYPE_MASK)) {
        clientInfo->torsoYawActive = qtrue;
        clientInfo->leanActive = qtrue;
        clientInfo->legsYawActive = qtrue;
    } else if (BG_GetConditionValue(clientInfo, ANIM_COND_FIRING, qtrue)) {
        clientInfo->torsoYawActive = qtrue;
        clientInfo->leanActive = qtrue;
    }

    legsAngles[1] = viewAngles[1] + leanAmount;
    if (entity->eFlags & EF_ANGLE_FIXED_YAW) {
        legsAngles[1] = viewAngles[1];
        torsoAngles[1] = viewAngles[1];
        torsoMaximum = 90.0f;
    } else if (BG_GetConditionValue(clientInfo, ANIM_COND_MOVETYPE, qfalse) & BG_ANIM_CLIMB_MOVE_TYPE_MASK) {
        torsoAngles[1] = legsAngles[1];
        torsoMaximum = 0.0f;
    } else if (entity->eFlags & EF_ANGLE_TORSO_ONLY_YAW) {
        torsoAngles[1] = viewAngles[1];
        torsoMaximum = 90.0f;
    } else if (!(entity->eFlags & EF_ANGLE_TURRET_TIGHT)) {
        if (entity->eFlags & EF_ANGLE_TURRET_YAW) {
            torsoAngles[1] = viewAngles[1];
        } else {
            torsoAngles[1] = leanAmount * 0.3f + viewAngles[1];
        }
        torsoMaximum = 90.0f;
    } else {
        torsoAngles[1] = viewAngles[1];
        torsoMaximum = 45.0f;
    }

    if ((entity->eFlags & EF_RESTRICTED_MASK) &&
        BG_AllowPlayerWeaponAtVehiclePos((vehicle_type_t)((entity->vehicleAnimState & VEHICLE_ANIM_STATE_TYPE_MASK) >> VEHICLE_ANIM_STATE_TYPE_SHIFT),
                                        entity->vehicleAnimState & VEHICLE_ANIM_STATE_POS_MASK) &&
        entity->weapon != 0) {
        legsAngles[1] = clientInfo->turretOverrideAngles[1];
    }

    BG_SwingAngles(torsoAngles[1], 0.0f, torsoMaximum,
                   bg_compat_animation_swing_speed(),
                   &clientInfo->torsoYawAngle,
                   &clientInfo->torsoYawActive);

    if ((entity->eFlags & EF_ANGLE_FIXED_YAW) != 0) {
        BG_SwingAngles(legsAngles[1], 0.0f, 150.0f,
                       bg_compat_animation_swing_speed(),
                       &clientInfo->legsYawAngle,
                       &clientInfo->legsYawActive);
    } else if ((entity->eFlags & EF_ANGLE_TORSO_ONLY_YAW) != 0) {
        clientInfo->legsYawActive = qfalse;
        clientInfo->legsYawAngle = viewAngles[1] + leanAmount;
    } else {
        /* The original bodies clear ANIM_TOGGLEBIT and index the 512-entry
         * animation table directly.  This is implicitly bounded: legsAnim is
         * a 10-bit entity netfield, and clearing its 0x200 toggle bit leaves
         * exactly the table's 0..511 index domain. */
        if ((bgs.animationTable.entries[entity->legsAnim & ~ANIM_TOGGLEBIT].flagsLowByte &
             BG_ANIM_ENTRY_STRAFE_MASK) != 0) {
            clientInfo->legsYawActive = qfalse;
            BG_SwingAngles(viewAngles[1], 0.0f, 150.0f,
                           bg_compat_animation_swing_speed(),
                           &clientInfo->legsYawAngle,
                           &clientInfo->legsYawActive);
        } else if (clientInfo->legsYawActive) {
            BG_SwingAngles(legsAngles[1], 0.0f, 150.0f, bg_compat_animation_swing_speed(),
                           &clientInfo->legsYawAngle,
                           &clientInfo->legsYawActive);
        } else {
            BG_SwingAngles(legsAngles[1], 40.0f, 150.0f, bg_compat_animation_swing_speed(),
                           &clientInfo->legsYawAngle,
                           &clientInfo->legsYawActive);
        }
    }

    if (entity->eFlags & EF_RESTRICTED_MASK) {
        clientInfo->torsoYawAngle = viewAngles[1];
        clientInfo->legsYawAngle = viewAngles[1];
    } else {
        moveType = (uint32_t)BG_GetConditionValue(
            clientInfo, ANIM_COND_MOVETYPE, qfalse);
        if ((moveType & BG_ANIM_CLIMB_MOVE_TYPE_MASK) != 0) {
            clientInfo->torsoYawAngle = viewAngles[1] + leanAmount;
            clientInfo->legsYawAngle = viewAngles[1] + leanAmount;
        }
    }

    if (entity->eFlags & EF_ANGLE_FIXED_YAW) {
        viewPitch = 0.0f;
    } else if (entity->eFlags & EF_RESTRICTED_MASK) {
        viewPitch = 0.0f;
    } else {
        moveType = (uint32_t)BG_GetConditionValue(
            clientInfo, ANIM_COND_MOVETYPE, qfalse);
        if ((moveType & BG_ANIM_CLIMB_MOVE_TYPE_MASK) != 0) {
            viewPitch = 0.0f;
        } else if (viewAngles[0] > 180.0f) {
            viewPitch = (viewAngles[0] - 360.0f) * 0.6f;
        } else {
            viewPitch = viewAngles[0] * 0.6f;
        }
    }

    BG_SwingAngles(viewPitch, 0.0f, 45.0f, 0.15f,
                   &clientInfo->leanAngle, &clientInfo->leanActive);
}
