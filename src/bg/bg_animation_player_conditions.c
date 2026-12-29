#include "bg_animation.h"
#include "bg_animation_services.h"
#include "bg_pmove.h"
#include "bg_weapon.h"
#include "qcommon/vehicle_types.h"

#include <stdint.h>

/*
 * The Windows cgame/game functions have the same instruction graph after
 * absolute globals and their module-owned fatal-error edge are normalized:
 *
 *   BG_AnimUpdatePlayerStateConditions  0x300035f0 / 0x200035d0
 *   BG_AnimPlayerConditions             0x30004860 / 0x20004860
 *
 * Linux retains the corresponding bodies at RVA 0x0001c973 and 0x0001e194.
 * Supporting Mac cgame/game preserve the canonical names, equal sizes, and
 * matching calls to BG_UpdateConditionValue and BG_GetInfoForWeapon. Those
 * calls expose the original source structure that MSVC inlined into direct
 * condition-word stores in the Windows images.
 */

enum {
    BG_PLAYER_STATE_SUPPRESS_INPUT_CONDITION = 0x00800000u,
    BG_PMOVE_INPUT_CONDITION_BIT = 0x01,
    BG_VEHICLE_POSITION_FIRST = 1,
    BG_VEHICLE_POSITION_SECOND = 2,
    BG_VEHICLE_POSITION_FIRST_PASSENGER = 3,
    BG_VEHICLE_POSITION_SECOND_PASSENGER = 4,
    BG_VEHICLE_POSITION_THIRD_PASSENGER = 5,
    BG_VEHICLE_POSITION_LAST_PASSENGER = 6
};

void BG_AnimUpdatePlayerStateConditions(pmove_t *pmove)
{
    playerState_t *player = pmove->ps;
    int32_t vehiclePosition;
    int32_t vehicleType;
    qboolean inputCondition;

    BG_UpdateConditionValue(player->psClientNum, ANIM_COND_WEAPON,
                            player->currentWeapon, qtrue);
    BG_UpdateConditionValue(
        player->psClientNum, ANIM_COND_WEAPONCLASS,
        BG_GetInfoForWeapon(player->currentWeapon)->weaponClass, qtrue);
    if (player->entityStateFlags & EF_ADS) {
        BG_UpdateConditionValue(player->psClientNum, ANIM_COND_WEAPON_POSITION, ANIM_WEAPON_POSITION_ADS, qtrue);
    } else {
        BG_UpdateConditionValue(player->psClientNum, ANIM_COND_WEAPON_POSITION, ANIM_WEAPON_POSITION_HIP, qtrue);
    }

    if ((player->entityStateFlags & EF_IN_VEHICLE) != 0) {
        vehiclePosition = player->vehiclePosition;
        switch (vehiclePosition) {
        case BG_VEHICLE_POSITION_FIRST:
            BG_UpdateConditionValue(player->psClientNum, ANIM_COND_MOUNTED, ANIM_MOUNT_VEHICLE_DRIVER, qtrue);
            break;
        case BG_VEHICLE_POSITION_SECOND:
            BG_UpdateConditionValue(player->psClientNum, ANIM_COND_MOUNTED, ANIM_MOUNT_VEHICLE_GUNNER, qtrue);
            break;
        case BG_VEHICLE_POSITION_FIRST_PASSENGER:
        case BG_VEHICLE_POSITION_SECOND_PASSENGER:
        case BG_VEHICLE_POSITION_THIRD_PASSENGER:
        case BG_VEHICLE_POSITION_LAST_PASSENGER:
            BG_UpdateConditionValue(player->psClientNum, ANIM_COND_MOUNTED, vehiclePosition + 1, qtrue);
            break;
        }

        vehicleType = player->vehicleType;
        switch (vehicleType) {
        case VEHICLE_TYPE_TANK:
            BG_UpdateConditionValue(player->psClientNum, ANIM_COND_VEHICLE, ANIM_VEHICLE_TANK, qtrue);
            break;
        case VEHICLE_TYPE_4_WHEEL:
            BG_UpdateConditionValue(player->psClientNum, ANIM_COND_VEHICLE, ANIM_VEHICLE_JEEP, qtrue);
            break;
        case VEHICLE_TYPE_ARTILLERY:
            BG_UpdateConditionValue(player->psClientNum, ANIM_COND_VEHICLE, ANIM_VEHICLE_FLAK88, qtrue);
            break;
        default:
            Com_Error(ERR_DROP, "\x15" "BG_AnimUpdatePlayerStateConditions: Vehicle type unknown: %i", vehicleType);
            break;
        }

        BG_UpdateConditionValue(player->psClientNum, ANIM_COND_VEHICLE_MOTION,
                                player->vehicleMotion, qtrue);
    } else {
        if (player->entityStateFlags & EF_FORCED_STANCE_MASK) {
            BG_UpdateConditionValue(player->psClientNum, ANIM_COND_MOUNTED, ANIM_MOUNT_MG42, qtrue);
        } else {
            BG_UpdateConditionValue(player->psClientNum, ANIM_COND_MOUNTED, ANIM_MOUNT_UNUSED, qtrue);
        }
        BG_UpdateConditionValue(player->psClientNum, ANIM_COND_VEHICLE,
                                ANIM_VEHICLE_UNUSED, qtrue);
        BG_UpdateConditionValue(player->psClientNum, ANIM_COND_VEHICLE_MOTION,
                                ANIM_VEHICLE_MOTION_UNUSED, qtrue);
    }

    BG_UpdateConditionValue(player->psClientNum, ANIM_COND_UNDERHAND,
                            player->viewAngles[0] > 0.0f, qtrue);

    inputCondition = pmove->command.buttons & BG_PMOVE_INPUT_CONDITION_BIT;
    if (pmove->ps->playerStateFlags & BG_PLAYER_STATE_SUPPRESS_INPUT_CONDITION) {
        inputCondition = qfalse;
    }
    if (inputCondition) {
        BG_UpdateConditionValue(player->psClientNum, ANIM_COND_FIRING, qtrue, qtrue);
    } else {
        BG_UpdateConditionValue(player->psClientNum, ANIM_COND_FIRING, qfalse, qtrue);
    }
}
#ifndef BG_UNIT_PIECES
#include "bg/bg_anim_player_conditions.c"
#endif

