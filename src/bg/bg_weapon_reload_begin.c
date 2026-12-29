/* PM_SetWeaponReloadAddAmmoDelay, PM_SetReloadingState, PM_BeginWeaponReload: the retail unit piece split from bg_weapon_reload.c; bg_weapon_reload.c includes it in place
 * unless BG_UNIT_PIECES is defined. */
#include "bg_pmove.h"

#include "bg_weapon.h"
#include "qcommon/q_bits.h"

#include <stdint.h>

void PM_SetWeaponReloadAddAmmoDelay(void)
{
    playerState_t *const ps = pm->ps;
    const int32_t weaponState = ps->weaponState;
    int32_t delay;

    if (weaponState == WEAPON_STATE_RELOAD_START ||
        weaponState == WEAPON_STATE_RELOAD_START_INTERRUPT) {
        if (pml.weaponInfo->reloadStartAddTime != 0) {
            if (pml.weaponInfo->reloadStartAddTime < pml.weaponInfo->reloadStartTime) {
                delay = pml.weaponInfo->reloadStartAddTime;
            } else {
                delay = pml.weaponInfo->reloadStartTime;
            }
        } else {
            delay = 0;
        }
    } else {
        const int32_t clipIndex =
            BG_ClipForWeapon(ps->currentWeapon);

        if (ps->clips[clipIndex] == 0 &&
            pml.weaponInfo->weaponType == WEAPTYPE_BULLET) {
            delay = pml.weaponInfo->reloadEmptyTime;
        } else {
            delay = pml.weaponInfo->reloadTime;
        }

        if (pml.weaponInfo->reloadAddTime != 0 &&
            pml.weaponInfo->reloadAddTime < delay) {
            delay = pml.weaponInfo->reloadAddTime;
        }
    }

    if (pml.weaponInfo->raiseEnabled != 0 &&
        Com_BitCheck(ps->weaponRechamberBits, ps->currentWeapon) != 0) {
        if (delay == 0) {
            delay = ps->weaponTime;
        }
        if (pml.weaponInfo->raiseInterruptTime < delay) {
            delay = pml.weaponInfo->raiseInterruptTime;
        }
        if (delay == 0) {
            delay = 1;
        }
        ps->weaponDelay = delay;
        return;
    }

    if (delay != 0) {
        ps->weaponDelay = delay;
    }
}

void PM_SetReloadingState(void)
{
    const int32_t clipIndex =
        BG_ClipForWeapon(pm->ps->currentWeapon);

    if (pm->ps->clips[clipIndex] == 0 &&
        pml.weaponInfo->weaponType == WEAPTYPE_BULLET) {
        PM_StartWeaponAnim(PM_WEAPON_ANIM_RELOAD_EMPTY);
        pm->ps->weaponTime = pml.weaponInfo->reloadEmptyTime;
        PM_AddEvent(EV_RELOAD_FROM_EMPTY);
    } else {
        PM_StartWeaponAnim(PM_WEAPON_ANIM_RELOAD);
        pm->ps->weaponTime = pml.weaponInfo->reloadTime;
        PM_AddEvent(EV_RELOAD);
    }

    if (pm->ps->weaponState == WEAPON_STATE_RELOAD_START_INTERRUPT) {
        pm->ps->weaponState = WEAPON_STATE_RELOADING_INTERRUPT;
    } else {
        pm->ps->weaponState = WEAPON_STATE_RELOADING;
    }

    PM_SetWeaponReloadAddAmmoDelay();
}

void PM_BeginWeaponReload(void)
{
    if ((pm->ps->weaponState != WEAPON_STATE_IDLE &&
         pm->ps->weaponState != WEAPON_STATE_FIRING &&
         pm->ps->weaponState != WEAPON_STATE_RECHAMBERING) ||
        pm->ps->currentWeapon == 0 || pm->ps->currentWeapon > BG_GetNumWeapons()) {
        return;
    }

    if (!BG_WeaponIsClipOnly(pm->ps->currentWeapon)) {
        BG_AnimScriptEvent(pm->ps, ANIM_EVENT_RELOAD, qfalse, qtrue);
    }

    if (pml.weaponInfo->segmentedReload == 0 ||
        pml.weaponInfo->reloadStartTime == 0) {
        PM_SetReloadingState();
        return;
    }

    PM_StartWeaponAnim(PM_WEAPON_ANIM_RELOAD_START);
    pm->ps->weaponTime = pml.weaponInfo->reloadStartTime;
    pm->ps->weaponState = WEAPON_STATE_RELOAD_START;
    PM_AddEvent(EV_RELOAD_START);
    PM_SetWeaponReloadAddAmmoDelay();
}
