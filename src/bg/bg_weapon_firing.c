#include "bg_pmove.h"

#include "bg_vehicle.h"
#include "bg_weapon.h"
#include "qcommon/q_bits.h"

#include <stdint.h>

#define PM_WEAPON_NO_AMMO_TIME_PENALTY 500
#define PM_WEAPON_AMMO_PER_SHOT 1
#define PM_WEAPON_AMMO_NO_CONSUMPTION -1
#define PM_WEAPON_TIMER_HOLD_MSEC 1
#ifndef BG_UNIT_PIECES
#include "bg/bg_weapon_time_adjust.c"
#endif


qboolean PM_Weapon_FinishFiring(qboolean delayExpired)
{
    if ((pm->command.buttons & PM_BUTTON_FIRE) == 0 &&
        pml.weaponInfo->weaponType == WEAPTYPE_GRENADE &&
        pml.weaponInfo->specialTimeEnabled != 0 &&
        pm->ps->grenadeTimeLeft < pml.weaponInfo->specialTimeThreshold &&
        pm->ps->grenadeTimeLeft != 0) {
        return qfalse;
    }

    if ((pm->command.buttons & PM_BUTTON_FIRE) == 0 && delayExpired == qfalse) {
        if (pm->ps->weaponState == WEAPON_STATE_FIRING) {
            PM_ContinueWeaponAnim(PM_WEAPON_ANIM_IDLE);
        }
        pm->ps->weaponState = WEAPON_STATE_IDLE;
        return qtrue;
    }

    return qfalse;
}

void PM_Weapon_StartFiring(qboolean delayExpired)
{
    if (pml.weaponInfo->weaponType == WEAPTYPE_GRENADE) {
        if (delayExpired == qfalse && pm->ps->grenadeTimeLeft == 0) {
            if (PM_WeaponAmmoAvailable(pm->ps->currentWeapon) != 0) {
                pm->ps->grenadeTimeLeft = pml.weaponInfo->specialTimeThreshold;
                PM_StartWeaponAnim(PM_WEAPON_ANIM_SPECIAL_FIRE);
                PM_AddEvent(EV_PULLBACK_WEAPON);
            }

            pm->ps->weaponDelay = pml.weaponInfo->specialFireDelay;
            pm->ps->weaponTime = 0;
        }
    } else {
        pm->ps->weaponDelay = pml.weaponInfo->fireDelay;
        pm->ps->weaponTime = pml.weaponInfo->fireTime;

        if (pml.weaponInfo->adsFireDelayEnabled != 0) {
            /* The product remains live through the original integer conversion. */
            /* Preserve the live quotient and product through the qword
             * conversion; a float reciprocal can change the delay. */
            pm->ps->weaponDelay = (int32_t)((1.0f / pml.weaponInfo->adsFireDelayRate) *
                                          (1.0f - pm->ps->adsFraction));
        }

        BG_AnimScriptEvent(pm->ps, ANIM_EVENT_FIRE_WEAPON, qfalse, qtrue);
        if (pml.weaponInfo->raiseEnabled != 0) {
            Com_BitSet(pm->ps->weaponRechamberBits, pm->ps->currentWeapon);
        }
    }

    pm->ps->weaponState = WEAPON_STATE_FIRING;
    PM_SetProneMovementOverride();
}

int32_t PM_Weapon_GetAmmoRequired(int32_t weapon)
{
    (void)weapon;
    return PM_WEAPON_AMMO_PER_SHOT;
}

qboolean PM_Weapon_CheckFiringAmmo(void)
{
    playerState_t *ps = pm->ps;
    const int32_t weapon = ps->currentWeapon;
    const int32_t ammoRequired = PM_Weapon_GetAmmoRequired(weapon);
    qboolean reserveHasAmmo;

    if (PM_WeaponAmmoAvailable(weapon) >= ammoRequired) {
        return qtrue;
    }

    reserveHasAmmo =
        ps->ammo[BG_AmmoForWeapon(weapon)] >= ammoRequired ? qtrue : qfalse;

    if (pml.weaponInfo->weaponType != WEAPTYPE_GRENADE &&
        reserveHasAmmo == qfalse &&
        pml.weaponInfo->weaponClass != WEAPCLASS_SPOTTER) {
        PM_AddEvent(EV_NOAMMO);
    }

    if (reserveHasAmmo != qfalse) {
        PM_BeginWeaponReload();
    } else {
        PM_ContinueWeaponAnim(PM_WEAPON_ANIM_IDLE);
        ps = pm->ps;
        ps->weaponTime = (int32_t)(
            (uint32_t)ps->weaponTime + PM_WEAPON_NO_AMMO_TIME_PENALTY);
    }

    return qfalse;
}

void PM_Weapon_SetFPSFireAnim(void)
{
    playerState_t *ps = pm->ps;
    pmWeaponAnim_t animation;

    if (ps->adsFraction > PM_WEAPON_ADS_RAISE_THRESHOLD) {
        animation = PM_WeaponClipEmpty(ps->currentWeapon) != qfalse
                        ? PM_WEAPON_ANIM_ADS_FIRE_LASTSHOT
                        : PM_WEAPON_ANIM_ADS_FIRE;
    } else {
        animation = PM_WeaponClipEmpty(ps->currentWeapon) != qfalse
                        ? PM_WEAPON_ANIM_FIRE_LASTSHOT
                        : PM_WEAPON_ANIM_FIRE;
    }

    PM_StartWeaponAnim(animation);
}

void PM_Weapon_AddFiringAimSpreadScale(void)
{
    /* The Windows gate compares the stored encoding without floating arithmetic. */
    if (pm->ps->adsFraction == 1.0f) {
        return;
    }

    /* Both original x87 bodies retain multiply/add through the binary32 store. */
    pm->ps->aimSpreadScale += pml.weaponInfo->fireAimSpreadScale * PM_AIM_SPREAD_SCALE_MAX;
    if (pm->ps->aimSpreadScale > PM_AIM_SPREAD_SCALE_MAX) {
        pm->ps->aimSpreadScale = PM_AIM_SPREAD_SCALE_MAX;
    }
}

void PM_Weapon_FireWeapon(qboolean delayExpired)
{
    playerState_t *ps = pm->ps;
    int32_t weapon;

    if ((ps->playerStateFlags & PMF_SPRINTING) != 0) {
        return;
    }
    if (pml.weaponInfo->weaponClass == WEAPCLASS_SPOTTER &&
        ((ps->playerStateFlags & PMF_ADS) == 0 ||
         pml.weaponInfo->adsFireDelayEnabled == 0)) {
        return;
    }
    if (pml.weaponInfo->weaponClass == WEAPCLASS_LMG &&
        ((ps->playerStateFlags & PMF_ADS) == 0 ||
         ps->adsFraction < PM_WEAPON_LMG_ADS_FRACTION_MIN)) {
        return;
    }

    PM_Weapon_StartFiring(delayExpired);
    if (PM_Weapon_CheckFiringAmmo() == qfalse) {
        return;
    }

    /* Resolve the current state after firing setup and the ammo check. */
    ps = pm->ps;
    if (ps->weaponDelay != 0) {
        return;
    }

    weapon = ps->currentWeapon;
    if (PM_WeaponAmmoAvailable(weapon) != PM_WEAPON_AMMO_NO_CONSUMPTION &&
        ((ps->entityStateFlags & EF_RESTRICTED_MASK) == 0 ||
         BG_AllowPlayerWeaponAtVehiclePos(ps->vehicleType,
                                          ps->vehiclePosition) != qfalse)) {
        PM_WeaponUseAmmo(weapon, PM_Weapon_GetAmmoRequired(weapon));
        if (pml.weaponInfo->weaponType == WEAPTYPE_GAS) {
            const int32_t gasWeapon = pm->ps->currentWeapon;
            PM_WeaponUseAmmo(gasWeapon, PM_Weapon_GetAmmoRequired(gasWeapon));
        }
    }

    if (pml.weaponInfo->weaponType == WEAPTYPE_GRENADE) {
        pm->ps->weaponTime = pml.weaponInfo->fireTime;
    }
    if (pml.weaponInfo->weaponType == WEAPTYPE_GAS) {
        pm->ps->weaponTime = pml.weaponInfo->fireTime;
    }

    PM_Weapon_SetFPSFireAnim();
    if (PM_WeaponClipEmpty(pm->ps->currentWeapon) != qfalse) {
        PM_AddEvent(EV_FIRE_WEAPON_LASTSHOT);
    } else {
        PM_AddEvent(EV_FIRE_WEAPON);
    }
    PM_Weapon_AddFiringAimSpreadScale();
    PM_SwitchIfEmpty();
}

void PM_Weapon_FireMelee(void)
{
    const int32_t minimumTime = (int32_t)(
        (uint32_t)pml.weaponInfo->meleeTime - (uint32_t)pml.weaponInfo->meleeWindup);
    pmove_t *move = pm;

    if (move->ps->weaponTime < minimumTime) {
        move->ps->weaponTime = minimumTime;
    }

    PM_AddEvent(EV_FIRE_MELEE);
    move->ps->weaponState = WEAPON_STATE_MELEE_RELAX;
    PM_SetProneMovementOverride();
}

qboolean PM_Weapon_FinishMelee(void)
{
    if (pm->ps->weaponState == WEAPON_STATE_MELEE_WINDUP) {
        PM_Weapon_FireMelee();
        return qtrue;
    }
    if (pm->ps->weaponState == WEAPON_STATE_MELEE_RELAX) {
        PM_ContinueWeaponAnim(PM_WEAPON_ANIM_IDLE);
        pm->ps->weaponState = WEAPON_STATE_IDLE;
        return qtrue;
    }
    return qfalse;
}

void PM_Weapon_CheckForMelee(qboolean delayExpired)
{
    if (pml.weaponInfo->meleeDamage == 0) {
        return;
    }
    if ((pm->ps->playerStateFlags & PMF_ADS) != 0 &&
        BG_GetInfoForWeapon(pm->ps->currentWeapon)->weaponClass == WEAPCLASS_LMG) {
        return;
    }
    if (pm->ps->weaponState == WEAPON_STATE_BREAKING_DOWN) {
        return;
    }
    if (pml.weaponInfo->weaponType == WEAPTYPE_GRENADE &&
        ((pm->command.buttons & PM_BUTTON_FIRE) != 0 ||
         pm->ps->weaponState == WEAPON_STATE_FIRING)) {
        return;
    }
    if (delayExpired != qfalse) {
        return;
    }
    if (pm->ps->weaponDelay != 0 &&
        pm->ps->weaponState != WEAPON_STATE_RELOADING &&
        pm->ps->weaponState != WEAPON_STATE_RELOAD_START &&
        pm->ps->weaponState != WEAPON_STATE_RELOAD_END &&
        pm->ps->weaponState != WEAPON_STATE_RELOAD_START_INTERRUPT &&
        pm->ps->weaponState != WEAPON_STATE_RELOADING_INTERRUPT) {
        return;
    }

    if ((pm->command.buttons & PM_BUTTON_MELEE) == 0) {
        pm->ps->playerStateFlags &= ~PMF_MELEE_HELD;
        return;
    }
    if ((pm->ps->playerStateFlags & PMF_MELEE_HELD) != 0 ||
        (pm->ps->playerStateFlags & PMF_SPRINTING) != 0) {
        return;
    }

    pm->ps->playerStateFlags |= PMF_MELEE_HELD;
    switch (pm->ps->weaponState) {
    case WEAPON_STATE_RAISING:
    case WEAPON_STATE_DROPPING:
    case WEAPON_STATE_MELEE_WINDUP:
    case WEAPON_STATE_MELEE_RELAX:
        return;
    default:
        break;
    }

    BG_AnimScriptEvent(pm->ps, ANIM_EVENT_MELEE_ATTACK, qfalse, qtrue);
    PM_StartWeaponAnim(PM_WEAPON_ANIM_MELEE);
    PM_AddEvent(EV_MELEE_SWIPE);

    if (pml.weaponInfo->meleeWindup != 0) {
        pm->ps->weaponTime = pml.weaponInfo->meleeTime;
        pm->ps->weaponDelay = pml.weaponInfo->meleeWindup;
        pm->ps->weaponState = WEAPON_STATE_MELEE_WINDUP;
        PM_SetProneMovementOverride();
    } else {
        PM_Weapon_FireMelee();
    }
}
#ifndef BG_UNIT_PIECES
#include "bg/bg_prone_movement_override.c"
#endif

