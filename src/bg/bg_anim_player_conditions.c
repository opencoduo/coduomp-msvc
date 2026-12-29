/* BG_AnimPlayerConditions: the retail unit piece split from bg_animation_player_conditions.c; bg_animation_player_conditions.c includes it in place
 * unless BG_UNIT_PIECES is defined. */
#include "bg_animation.h"
#include "bg_animation_services.h"
#include "bg_pmove.h"
#include "bg_weapon.h"
#include "qcommon/vehicle_types.h"

#include <stdint.h>

void BG_AnimPlayerConditions(const entityState_t *entity,
                             clientInfo_t *clientInfo)
{
    int32_t vehiclePosition;
    int32_t vehicleType;
    int32_t animationIndex;

    BG_UpdateConditionValue(entity->clientNum, ANIM_COND_WEAPON, entity->weapon, qtrue);
    BG_UpdateConditionValue(entity->clientNum, ANIM_COND_WEAPONCLASS,
                            BG_GetInfoForWeapon(entity->weapon)->weaponClass, qtrue);
    if (entity->eFlags & EF_ADS) {
        BG_UpdateConditionValue(entity->clientNum, ANIM_COND_WEAPON_POSITION, ANIM_WEAPON_POSITION_ADS, qtrue);
    } else {
        BG_UpdateConditionValue(entity->clientNum, ANIM_COND_WEAPON_POSITION, ANIM_WEAPON_POSITION_HIP, qtrue);
    }

    if ((entity->eFlags & EF_IN_VEHICLE) != 0) {
        vehiclePosition = entity->vehicleAnimState & VEHICLE_ANIM_STATE_POS_MASK;
        switch (vehiclePosition) {
        case BG_VEHICLE_POSITION_FIRST:
            BG_UpdateConditionValue(entity->clientNum, ANIM_COND_MOUNTED, ANIM_MOUNT_VEHICLE_DRIVER, qtrue);
            break;
        case BG_VEHICLE_POSITION_SECOND:
            BG_UpdateConditionValue(entity->clientNum, ANIM_COND_MOUNTED, ANIM_MOUNT_VEHICLE_GUNNER, qtrue);
            break;
        case BG_VEHICLE_POSITION_FIRST_PASSENGER:
        case BG_VEHICLE_POSITION_SECOND_PASSENGER:
        case BG_VEHICLE_POSITION_THIRD_PASSENGER:
        case BG_VEHICLE_POSITION_LAST_PASSENGER:
            BG_UpdateConditionValue(entity->clientNum, ANIM_COND_MOUNTED, vehiclePosition + 1, qtrue);
            break;
        }

        vehicleType = (entity->vehicleAnimState & VEHICLE_ANIM_STATE_TYPE_MASK) >> VEHICLE_ANIM_STATE_TYPE_SHIFT;
        switch (vehicleType) {
        case VEHICLE_TYPE_TANK:
            BG_UpdateConditionValue(entity->clientNum, ANIM_COND_VEHICLE, ANIM_VEHICLE_TANK, qtrue);
            break;
        case VEHICLE_TYPE_4_WHEEL:
            BG_UpdateConditionValue(entity->clientNum, ANIM_COND_VEHICLE, ANIM_VEHICLE_JEEP, qtrue);
            break;
        case VEHICLE_TYPE_ARTILLERY:
            BG_UpdateConditionValue(entity->clientNum, ANIM_COND_VEHICLE, ANIM_VEHICLE_FLAK88, qtrue);
            break;
        default:
            Com_Error(ERR_DROP, "\x15" "BG_AnimPlayerConditions: Vehicle type unknown: %i", vehicleType);
            break;
        }

        BG_UpdateConditionValue(entity->clientNum, ANIM_COND_VEHICLE_MOTION,
                                (entity->vehicleAnimState & VEHICLE_ANIM_STATE_MOTION_MASK) >> VEHICLE_ANIM_STATE_MOTION_SHIFT, qtrue);
    } else {
        BG_UpdateConditionValue(entity->clientNum, ANIM_COND_MOUNTED,
                                ANIM_MOUNT_UNUSED, qtrue);
        BG_UpdateConditionValue(entity->clientNum, ANIM_COND_VEHICLE,
                                ANIM_VEHICLE_UNUSED, qtrue);
        BG_UpdateConditionValue(entity->clientNum, ANIM_COND_VEHICLE_MOTION,
                                ANIM_VEHICLE_MOTION_UNUSED, qtrue);
    }

    BG_UpdateConditionValue(entity->clientNum, ANIM_COND_UNDERHAND,
                            clientInfo->viewPitch > 0.0f, qtrue);
    if (entity->eFlags & EF_CROUCHING) {
        BG_UpdateConditionValue(entity->clientNum, ANIM_COND_CROUCHING, qtrue, qtrue);
    } else {
        BG_UpdateConditionValue(entity->clientNum, ANIM_COND_CROUCHING, qfalse, qtrue);
    }
    if (entity->eFlags & EF_FIRING) {
        BG_UpdateConditionValue(entity->clientNum, ANIM_COND_FIRING, qtrue, qtrue);
    } else {
        BG_UpdateConditionValue(entity->clientNum, ANIM_COND_FIRING, qfalse, qtrue);
    }

    animationIndex = entity->legsAnim & ~ANIM_TOGGLEBIT;
    if (bgs.animationTable.entries[animationIndex].stateFlags != 0) {
        BG_UpdateConditionValue(entity->clientNum, ANIM_COND_MOVETYPE,
                                (int32_t)bgs.animationTable.entries[animationIndex].stateFlags, qfalse);
    }

    if ((bgs.animationTable.entries[animationIndex].flags & BG_ANIM_ENTRY_STRAFE_LEFT) != 0) {
        BG_UpdateConditionValue(entity->clientNum, ANIM_COND_STRAFING,
                                ANIM_STRAFE_LEFT, qtrue);
    } else if ((bgs.animationTable.entries[animationIndex].flags & BG_ANIM_ENTRY_STRAFE_RIGHT) != 0) {
        BG_UpdateConditionValue(entity->clientNum, ANIM_COND_STRAFING,
                                ANIM_STRAFE_RIGHT, qtrue);
    } else {
        BG_UpdateConditionValue(entity->clientNum, ANIM_COND_STRAFING,
                                ANIM_STRAFE_NOT, qtrue);
    }
}
