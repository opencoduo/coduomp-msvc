#include "bg_pmove.h"

#include "bg_weapon.h"
#include "qcommon/q_bits.h"

#include <stdint.h>

/*
 * Complete weapon-reload subsystem shared by cgame and game.  Every Windows
 * cgame body has an instruction-identical Windows game body apart from global,
 * branch, and call addresses:
 *
 *                                      cgame       game
 *   PM_ReloadClip                      0x30012290  0x200121d0
 *   PM_SetWeaponReloadAddAmmoDelay     0x30012660  0x200125a0
 *   PM_SetReloadingState               0x30012740  0x20012680
 *   PM_BeginWeaponReload               0x30012860  0x200127a0
 *   PM_Weapon_AllowReload              0x300132a0  0x200131e0
 *   PM_Weapon_ReloadDelayedAction      0x30013320  0x20013260
 *   PM_Weapon_FinishReload             0x30013470  0x200133b0
 *   PM_Weapon_CheckForReload           0x300136d0  0x20013610
 *   PM_SwitchIfEmpty       0x30013a00  0x20013940
 *
 * The Linux game bodies at RVAs 0x00033c78, 0x00034320, 0x0003454b,
 * 0x00034659, 0x0003517e, 0x000352d2, 0x00035564, 0x000358b2, and
 * 0x00035ce8 retain the same gates, state transitions, integer operations,
 * events, and return values.  Mac cgame/game traceback symbols independently
 * supply the canonical names used here.  The Linux reconstruction's
 * PM_FillCurrentWeaponClip, PM_SetReloadAddDelay, and PM_BeginReloadLoop names
 * were provisional aliases for PM_ReloadClip, PM_SetWeaponReloadAddAmmoDelay,
 * and PM_SetReloadingState.
 *
 * The only floating-point operation in this cluster is comparison of the
 * stored binary32 ADS fraction with binary32 0.99f.  An unordered value passes
 * that LMG gate in every authoritative body, so the comparison below remains a
 * direct ordered less-than test.  No platform behavior or x87 emulation split
 * is required.
 */

void PM_ReloadClip(void)
{
    int32_t ammoIndex, clipIndex, reserveAmmo, clipAmmo, amount;

    if ((pm->ps->weaponState == WEAPON_STATE_RELOAD_START ||
         pm->ps->weaponState == WEAPON_STATE_RELOAD_START_INTERRUPT) &&
        pml.weaponInfo->reloadStartAmmoAdd == 0) {
        return;
    }

    ammoIndex = BG_AmmoForWeapon(pm->ps->currentWeapon);
    clipIndex = BG_ClipForWeapon(pm->ps->currentWeapon);
    reserveAmmo = pm->ps->ammo[ammoIndex];
    clipAmmo = pm->ps->clips[clipIndex];
    amount = BG_GetAmmoClipSize(clipIndex) - clipAmmo;
    if (amount > reserveAmmo) {
        amount = reserveAmmo;
    }

    if (pm->ps->weaponState == WEAPON_STATE_RELOAD_START ||
        pm->ps->weaponState == WEAPON_STATE_RELOAD_START_INTERRUPT) {
        if (pml.weaponInfo->reloadStartAmmoAdd < BG_GetAmmoClipSize(clipIndex) &&
            amount > pml.weaponInfo->reloadStartAmmoAdd) {
            amount = pml.weaponInfo->reloadStartAmmoAdd;
        }
    } else {
        if (pml.weaponInfo->reloadAmmoAdd != 0 &&
            pml.weaponInfo->reloadAmmoAdd < BG_GetAmmoClipSize(clipIndex) &&
            amount > pml.weaponInfo->reloadAmmoAdd) {
            amount = pml.weaponInfo->reloadAmmoAdd;
        }
    }

    if (amount != 0) {
        pm->ps->ammo[ammoIndex] -= amount;
        pm->ps->clips[clipIndex] += amount;
    }
}
#ifndef BG_UNIT_PIECES
#include "bg/bg_weapon_reload_begin.c"
#endif

#ifndef BG_UNIT_PIECES
#include "bg/bg_weapon_reload_finish.c"
#endif

#ifndef BG_UNIT_PIECES
#include "bg/bg_weapon_reload_clip_only.c"
#endif

