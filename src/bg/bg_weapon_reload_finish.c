/* PM_Weapon_AllowReload, PM_Weapon_ReloadDelayedAction, PM_Weapon_FinishReload, PM_Weapon_CheckForReload: the retail unit piece split from bg_weapon_reload.c; bg_weapon_reload.c includes it in place
 * unless BG_UNIT_PIECES is defined. */
#include "bg_pmove.h"

#include "bg_weapon.h"
#include "qcommon/q_bits.h"

#include <stdint.h>

qboolean PM_Weapon_AllowReload(void)
{
    const int32_t clipIndex = BG_ClipForWeapon(pm->ps->currentWeapon);
    const int32_t ammoIndex = BG_AmmoForWeapon(pm->ps->currentWeapon);

    if (pm->ps->ammo[ammoIndex] != 0) {
        if (pm->ps->clips[clipIndex] < BG_GetAmmoClipSize(clipIndex)) {
            if (pml.weaponInfo->reloadRequiresAddRoom != 0) {
                if (pml.weaponInfo->reloadAmmoAdd == 0 ||
                    pml.weaponInfo->reloadAmmoAdd >= BG_GetAmmoClipSize(clipIndex)) {
                    if (pm->ps->clips[clipIndex] == 0) {
                        return qtrue;
                    }
                } else {
                    if (BG_GetAmmoClipSize(clipIndex) - pm->ps->clips[clipIndex] >= pml.weaponInfo->reloadAmmoAdd) {
                        return qtrue;
                    }
                }
            } else {
                return qtrue;
            }
        }
    }
    return qfalse;
}

void PM_Weapon_ReloadDelayedAction(void)
{
    int32_t fillTime;
    int32_t interruptTime;

    if (pml.weaponInfo->raiseEnabled == 0 ||
        Com_BitCheck(pm->ps->weaponRechamberBits, pm->ps->currentWeapon) == 0) {
        PM_ReloadClip();
        return;
    }

    Com_BitClear(pm->ps->weaponRechamberBits, pm->ps->currentWeapon);
    PM_AddEvent(EV_EJECT_BRASS);

    if ((pm->ps->weaponState == WEAPON_STATE_RELOAD_START ||
         pm->ps->weaponState == WEAPON_STATE_RELOAD_START_INTERRUPT) &&
        pml.weaponInfo->reloadStartAddTime == 0) {
        return;
    }
    if (pm->ps->weaponTime == 0) {
        PM_ReloadClip();
        return;
    }

    if (pm->ps->weaponState == WEAPON_STATE_RELOAD_START ||
        pm->ps->weaponState == WEAPON_STATE_RELOAD_START_INTERRUPT) {
        if (pml.weaponInfo->reloadStartAddTime < pml.weaponInfo->reloadStartTime) {
            fillTime = pml.weaponInfo->reloadStartAddTime;
        } else {
            fillTime = pml.weaponInfo->reloadStartTime;
        }
    } else {
        const int32_t clipIndex =
            BG_ClipForWeapon(pm->ps->currentWeapon);

        if (pm->ps->clips[clipIndex] == 0 &&
            pml.weaponInfo->weaponType == WEAPTYPE_BULLET) {
            fillTime = pml.weaponInfo->reloadEmptyTime;
        } else {
            fillTime = pml.weaponInfo->reloadTime;
        }
        if (pml.weaponInfo->reloadAddTime != 0 &&
            pml.weaponInfo->reloadAddTime < fillTime) {
            fillTime = pml.weaponInfo->reloadAddTime;
        }
    }

    if (pml.weaponInfo->raiseInterruptTime < fillTime) {
        interruptTime = pml.weaponInfo->raiseInterruptTime;
    } else {
        interruptTime = 1;
    }

    fillTime -= interruptTime;
    if (fillTime < 1) {
        PM_ReloadClip();
    } else {
        pm->ps->weaponDelay = fillTime;
    }
}

qboolean PM_Weapon_FinishReload(qboolean pendingInterrupt)
{
    if (pm->ps->weaponState == WEAPON_STATE_RELOAD_START ||
        pm->ps->weaponState == WEAPON_STATE_RELOAD_START_INTERRUPT) {
        if (pendingInterrupt != qfalse) {
            PM_Weapon_ReloadDelayedAction();
        }

        if (pm->ps->weaponTime == 0) {
            if ((pm->ps->weaponState != WEAPON_STATE_RELOAD_START_INTERRUPT ||
                 pm->ps->clips[BG_ClipForWeapon(pm->ps->currentWeapon)] == 0) &&
                PM_Weapon_AllowReload() != qfalse) {
                PM_SetReloadingState();
            } else {
                Com_BitClear(pm->ps->weaponRechamberBits, pm->ps->currentWeapon);
                if (pml.weaponInfo->reloadEndTime != 0) {
                    pm->ps->weaponState = WEAPON_STATE_RELOAD_END;
                    PM_StartWeaponAnim(PM_WEAPON_ANIM_RELOAD_END);
                    pm->ps->weaponTime = pml.weaponInfo->reloadEndTime;
                    PM_AddEvent(EV_RELOAD_END);
                } else {
                    pm->ps->weaponState = WEAPON_STATE_IDLE;
                    PM_StartWeaponAnim(PM_WEAPON_ANIM_IDLE);
                    return qfalse;
                }
            }
        }
        return qtrue;
    }

    if (pm->ps->weaponState == WEAPON_STATE_RELOAD_END) {
        pm->ps->weaponState = WEAPON_STATE_IDLE;
        PM_StartWeaponAnim(PM_WEAPON_ANIM_IDLE);
    } else if (pm->ps->weaponState == WEAPON_STATE_RELOADING ||
               pm->ps->weaponState == WEAPON_STATE_RELOADING_INTERRUPT) {
        if (pendingInterrupt != qfalse) {
            PM_Weapon_ReloadDelayedAction();
            if (pm->ps->weaponTime != 0) {
                return qtrue;
            }
        }

        if (pm->ps->weaponTime == 0) {
            Com_BitClear(pm->ps->weaponRechamberBits, pm->ps->currentWeapon);
            if (pml.weaponInfo->segmentedReload != 0) {
                if (pm->ps->weaponState != WEAPON_STATE_RELOADING_INTERRUPT &&
                    PM_Weapon_AllowReload() != qfalse) {
                    PM_SetReloadingState();
                    return qtrue;
                }

                if (pml.weaponInfo->reloadEndTime != 0) {
                    pm->ps->weaponState = WEAPON_STATE_RELOAD_END;
                    PM_StartWeaponAnim(PM_WEAPON_ANIM_RELOAD_END);
                    pm->ps->weaponTime = pml.weaponInfo->reloadEndTime;
                    PM_AddEvent(EV_RELOAD_END);
                    return qtrue;
                }

                pm->ps->weaponState = WEAPON_STATE_IDLE;
                PM_StartWeaponAnim(PM_WEAPON_ANIM_IDLE);
            } else {
                pm->ps->weaponState = WEAPON_STATE_IDLE;
                PM_StartWeaponAnim(PM_WEAPON_ANIM_IDLE);
            }
        }

        if (pendingInterrupt != qfalse) {
            return qtrue;
        }
    }

    return qfalse;
}

void PM_Weapon_CheckForReload(void)
{
    const int32_t reloadButton = pm->command.wbuttons & PM_WBUTTON_RELOAD;
    qboolean shouldBeginReload = qfalse;

    if (pml.weaponInfo->segmentedReload != 0 &&
        (pm->ps->weaponState == WEAPON_STATE_RELOAD_START ||
         pm->ps->weaponState == WEAPON_STATE_RELOADING) &&
        (pm->command.buttons & PM_BUTTON_FIRE) != 0 &&
        (pm->oldCommand.buttons & PM_BUTTON_FIRE) == 0) {
        if (pm->ps->weaponState == WEAPON_STATE_RELOAD_START) {
            pm->ps->weaponState = WEAPON_STATE_RELOAD_START_INTERRUPT;
        } else if (pm->ps->weaponState == WEAPON_STATE_RELOADING) {
            pm->ps->weaponState = WEAPON_STATE_RELOADING_INTERRUPT;
        }
    }

    if (pml.weaponInfo->weaponClass == WEAPCLASS_LMG) {
        if ((pm->ps->playerStateFlags & PMF_ADS) == 0 ||
            pm->ps->adsFraction < PM_WEAPON_LMG_ADS_FRACTION_MIN) {
            return;
        }
    }
    if ((pm->ps->playerStateFlags & PMF_SPRINTING) != 0) {
        return;
    }

    switch (pm->ps->weaponState) {
    case WEAPON_STATE_RAISING:
    case WEAPON_STATE_DROPPING:
    case WEAPON_STATE_MELEE_WINDUP:
    case WEAPON_STATE_MELEE_RELAX:
    case WEAPON_STATE_DEPLOYING:
    case WEAPON_STATE_BREAKING_DOWN:
        return;

    case WEAPON_STATE_RELOADING:
    case WEAPON_STATE_RELOADING_INTERRUPT:
    case WEAPON_STATE_RELOAD_START:
    case WEAPON_STATE_RELOAD_START_INTERRUPT:
    case WEAPON_STATE_RELOAD_END:
        if (pm->weaponAnimscriptEnabled != 0 &&
            !BG_WeaponIsClipOnly(pm->ps->currentWeapon)) {
            BG_AnimScriptEvent(pm->ps, ANIM_EVENT_RELOAD, qfalse, qtrue);
        }
        return;

    default: {
        const int32_t ammoIndex = BG_AmmoForWeapon(pm->ps->currentWeapon);
        const int32_t clipIndex = BG_ClipForWeapon(pm->ps->currentWeapon);

        if (reloadButton != 0 &&
            PM_Weapon_AllowReload() != qfalse) {
            shouldBeginReload = qtrue;
        }

        if (pm->ps->clips[clipIndex] == 0 && pm->ps->ammo[ammoIndex] != 0 &&
            pm->ps->weaponState != WEAPON_STATE_FIRING &&
            ((pm->ps->playerStateFlags & PMF_PRONE) == 0 ||
             (pm->command.forwardmove == 0 &&
              pm->command.rightmove == 0))) {
            shouldBeginReload = qtrue;
        }

        if (shouldBeginReload != qfalse) {
            PM_BeginWeaponReload();
        }
        return;
    }
    }
}
