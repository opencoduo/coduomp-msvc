#include "bg_pmove.h"

#include "bg_player_state.h"
#include "bg_vehicle.h"
#include "bg_weapon.h"
#include "qcommon/q_bits.h"

#include <stdint.h>

#define PM_CHANGE_ADS_EPSILON 9.9999997e-05f
#define PM_AIM_SPREAD_SCALE_ALT_SWITCH_MIN 128.0f
/*
 * Complete weapon-change and ADS transition subsystem shared by the cgame and
 * game modules.  The retained Windows bodies agree instruction for instruction
 * apart from relocated globals and calls:
 *
 *   function                              cgame       game
 *   PM_BeginWeaponDeploy                  0x300129a0  0x200128e0
 *   PM_BeginWeaponBreakingdown            0x30012ab0  0x200129f0
 *   PM_BeginWeaponChange                  0x30012bc0  0x20012b00
 *   PM_Weapon_FinishWeaponChange          0x30012e70  0x20012db0
 *   PM_Weapon_FinishWeaponRaise           0x300131b0  0x200130f0
 *   PM_Weapon_FinishWeaponDeploy          0x30013200  0x20013140
 *   PM_Weapon_FinishWeaponBreakdown       0x30013250  0x20013190
 *   PM_Weapon_CheckForDeployBreakdown     0x300138c0  0x20013800
 *   PM_Weapon_CheckForChangeWeapon        0x30013d30  0x20013c70
 *
 * The Linux game module implements the same decisions at RVAs 0x000347aa,
 * 0x0003484c, 0x000348ee, 0x00034c14, 0x00035064, 0x000350c2,
 * 0x00035120, 0x00035b66, and 0x000362ea.  Its provisional
 * PM_BeginAimDownSight/PM_EndAimDownSight spellings are normalized to the
 * canonical names exported by both Mac modules.  All floating-point operands
 * here are values already stored as binary32; no expression retains a live x87
 * intermediate; the Windows integer operation graph defines this subsystem.
 */

void PM_BeginWeaponDeploy(void)
{
    if (pm->ps->weaponState != WEAPON_STATE_DEPLOYING) {
        pm->ps->weaponState = WEAPON_STATE_DEPLOYING;
        pm->ps->weaponTime = pml.weaponInfo->adsInTime;
        PM_StartWeaponAnim(PM_WEAPON_ANIM_ADS_IN);
        PM_AddEvent(EV_DEPLOY_WEAPON);
        BG_AnimScriptEvent(pm->ps, ANIM_EVENT_LMG_DEPLOY, qfalse, qtrue);
    }
}

void PM_BeginWeaponBreakingdown(void)
{
    if (pm->ps->weaponState != WEAPON_STATE_BREAKING_DOWN) {
        pm->ps->weaponState = WEAPON_STATE_BREAKING_DOWN;
        pm->ps->weaponTime = pml.weaponInfo->adsOutTime;
        PM_StartWeaponAnim(PM_WEAPON_ANIM_ADS_OUT);
        PM_AddEvent(EV_BREAKDOWN_WEAPON);
        BG_AnimScriptEvent(pm->ps, ANIM_EVENT_LMG_BREAKDOWN, qfalse, qtrue);
    }
}

void PM_BeginWeaponChange(int32_t currentWeapon, int32_t nextWeapon)
{
    const weaponInfo_t *currentWeaponInfo;
    qboolean isAltSwitch;
    qboolean canPlayLowerAnim;
    int32_t altSlot;

    if (nextWeapon < 0 || nextWeapon > BG_GetNumWeapons()) {
        return;
    }
    if (nextWeapon != 0 &&
        Com_BitCheck(pm->ps->weaponBits, nextWeapon) == qfalse) {
        return;
    }
    if (pm->ps->weaponState == WEAPON_STATE_DROPPING) {
        return;
    }
    if ((pml.weaponInfo->weaponClass == WEAPCLASS_LMG ||
         pml.weaponInfo->weaponClass == WEAPCLASS_SPOTTER) &&
        ((pm->ps->playerStateFlags & PMF_ADS) != 0 ||
         pm->ps->adsFraction > PM_CHANGE_ADS_EPSILON)) {
        return;
    }

    pm->ps->weaponDelay = 0;

    if (currentWeapon == 0 ||
        Com_BitCheck(pm->ps->weaponBits, currentWeapon) == qfalse ||
        pm->ps->grenadeTimeLeft > 0) {
        pm->ps->weaponTime = 0;
        pm->ps->weaponState = WEAPON_STATE_DROPPING;
        pm->ps->grenadeTimeLeft = 0;
        PM_SetProneMovementOverride();
        BG_AddPredictableEventToPlayerstate(EV_REMOVE_WEAPON_ATTACHMENTS,
                                            currentWeapon, pm->ps);
        return;
    }

    currentWeaponInfo = BG_GetInfoForWeapon(currentWeapon);
    isAltSwitch = nextWeapon != 0 &&
                  nextWeapon == currentWeaponInfo->altWeapon;
    canPlayLowerAnim = qtrue;
    if (BG_WeaponIsClipOnly(currentWeapon) &&
        pm->ps->clips[BG_ClipForWeapon(currentWeapon)] == 0) {
        canPlayLowerAnim = qfalse;
    }

    pm->ps->grenadeTimeLeft = 0;
    if (isAltSwitch != qfalse) {
        PM_AddEvent(EV_WEAPON_ALT);
        PM_StartWeaponAnim(PM_WEAPON_ANIM_ALT_SWITCH_LOWER);
    } else if (canPlayLowerAnim != qfalse) {
        PM_AddEvent(EV_PUTAWAY_WEAPON);
        PM_StartWeaponAnim(PM_WEAPON_ANIM_LOWER);
    }

    if (isAltSwitch == qfalse) {
        BG_AnimScriptEvent(pm->ps, ANIM_EVENT_DROP_WEAPON, qfalse, qfalse);
    }

    pm->ps->weaponState = WEAPON_STATE_DROPPING;
    PM_SetProneMovementOverride();

    if (isAltSwitch != qfalse) {
        pm->ps->weaponTime = currentWeaponInfo->altSwitchLowerTime;
    } else {
        pm->ps->weaponTime = currentWeaponInfo->lowerTime;
    }

    if (isAltSwitch != qfalse) {
        altSlot = BG_IsPlayerWeaponInSlot(pm->ps, currentWeapon, qtrue);
        if (altSlot != WEAPSLOT_NONE) {
            BG_SetPlayerWeaponForSlot(pm->ps, altSlot, nextWeapon);
        }
    }
}

qboolean PM_Weapon_FinishWeaponChange(void)
{
    int32_t requestedWeapon;
    int32_t oldWeapon;

    if (pm->ps->weaponState == WEAPON_STATE_DROPPING) {
        if ((pm->ps->playerStateFlags & PMF_LADDER) != 0 ||
            Com_BitCheck(pm->ps->weaponBits, pm->command.weapon) == qfalse) {
            requestedWeapon = 0;
        } else if ((pm->ps->playerStateFlags & PMF_WEAPON_DISABLED) != 0 ||
                   Com_BitCheck(pm->ps->weaponBits, pm->command.weapon) == qfalse ||
                   ((pm->ps->entityStateFlags & EF_IN_VEHICLE) != 0 &&
                    (pm->ps->entityStateFlags & EF_VEHICLE_ALLOW_WEAPON) == 0 &&
                    BG_AllowPlayerWeaponAtVehiclePos(pm->ps->vehicleType, pm->ps->vehiclePosition) == qfalse)) {
            requestedWeapon = 0;
        } else {
            requestedWeapon = pm->command.weapon;
            if (requestedWeapon < 0 || requestedWeapon > BG_GetNumWeapons()) {
                requestedWeapon = 0;
            }
        }
        if (Com_BitCheck(pm->ps->weaponBits, requestedWeapon) == qfalse) {
            requestedWeapon = 0;
        }

        oldWeapon = pm->ps->currentWeapon;
        pm->ps->currentWeapon = (uint8_t)requestedWeapon;
        pml.weaponInfo = BG_GetInfoForWeapon(pm->ps->currentWeapon);

        if (oldWeapon == requestedWeapon) {
            pm->ps->weaponState = WEAPON_STATE_IDLE;
            PM_StartWeaponAnim(PM_WEAPON_ANIM_IDLE);
            return qtrue;
        }

        if (oldWeapon == 0) {
            pm->ps->weaponState = WEAPON_STATE_RAISING;
            pm->ps->weaponTime =
                BG_GetInfoForWeapon(requestedWeapon)->switchRaiseTime;
            pm->ps->aimSpreadScale = PM_AIM_SPREAD_SCALE_MAX;
            PM_StartWeaponAnim(PM_WEAPON_ANIM_SWITCH_RAISE);
            PM_SetProneMovementOverride();
            return qtrue;
        }
        pm->ps->weaponState = WEAPON_STATE_RAISING;
        PM_SetProneMovementOverride();
        if (BG_GetInfoForWeapon(requestedWeapon)->weaponClass == WEAPCLASS_LMG) {
            pm->ps->adsFraction = 0.0f;
        }

        if (requestedWeapon != 0 && requestedWeapon == BG_GetInfoForWeapon(oldWeapon)->altWeapon) {
            pm->ps->weaponTime = BG_GetInfoForWeapon(requestedWeapon)->altSwitchRaiseTime;
        } else {
            PM_AddEvent(EV_RAISE_WEAPON);
            pm->ps->weaponTime = BG_GetInfoForWeapon(requestedWeapon)->switchRaiseTime;
        }

        BG_UpdateConditionValue(pm->ps->psClientNum, ANIM_COND_WEAPON,
                                requestedWeapon, qtrue);
        BG_UpdateConditionValue(pm->ps->psClientNum, ANIM_COND_WEAPONCLASS,
                                BG_GetInfoForWeapon(requestedWeapon)->weaponClass, qtrue);

        if (requestedWeapon != 0 && requestedWeapon == BG_GetInfoForWeapon(oldWeapon)->altWeapon) {
            if (pm->ps->aimSpreadScale < PM_AIM_SPREAD_SCALE_ALT_SWITCH_MIN) {
                pm->ps->aimSpreadScale = PM_AIM_SPREAD_SCALE_ALT_SWITCH_MIN;
            }
            PM_StartWeaponAnim(PM_WEAPON_ANIM_ALT_SWITCH_RAISE);
        } else {
            BG_AnimScriptEvent(pm->ps, ANIM_EVENT_RAISE_WEAPON, qfalse, qfalse);
            pm->ps->aimSpreadScale = PM_AIM_SPREAD_SCALE_MAX;
            PM_StartWeaponAnim(PM_WEAPON_ANIM_SWITCH_RAISE);
        }


        return qtrue;
    }
    return qfalse;
}

qboolean PM_Weapon_FinishWeaponRaise(void)
{
    playerState_t *ps = pm->ps;

    if (ps->weaponState == WEAPON_STATE_RAISING) {
        ps->weaponState = WEAPON_STATE_IDLE;
        PM_StartWeaponAnim(PM_WEAPON_ANIM_IDLE);
        return qtrue;
    }
    return qfalse;
}

qboolean PM_Weapon_FinishWeaponDeploy(void)
{
    playerState_t *ps = pm->ps;

    if (ps->weaponState == WEAPON_STATE_DEPLOYING) {
        ps->weaponState = WEAPON_STATE_IDLE;
        PM_StartWeaponAnim(PM_WEAPON_ANIM_IDLE);
        return qtrue;
    }
    return qfalse;
}

qboolean PM_Weapon_FinishWeaponBreakdown(void)
{
    playerState_t *ps = pm->ps;

    if (ps->weaponState == WEAPON_STATE_BREAKING_DOWN) {
        ps->weaponState = WEAPON_STATE_IDLE;
        PM_StartWeaponAnim(PM_WEAPON_ANIM_IDLE);
        return qtrue;
    }
    return qfalse;
}
#ifndef BG_UNIT_PIECES
#include "bg/bg_weapon_deploy_check.c"
#endif

#ifndef BG_UNIT_PIECES
#include "bg/bg_weapon_change_check.c"
#endif

