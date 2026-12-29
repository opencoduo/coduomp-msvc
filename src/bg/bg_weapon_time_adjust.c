/* PM_Weapon_WeaponTimeAdjust: the retail unit piece split from bg_weapon_firing.c; bg_weapon_firing.c includes it in place
 * unless BG_UNIT_PIECES is defined. */
#include "bg_pmove.h"

#include "bg_vehicle.h"
#include "bg_weapon.h"
#include "qcommon/q_bits.h"

#include <stdint.h>

#define PM_WEAPON_NO_AMMO_TIME_PENALTY 500
#define PM_WEAPON_AMMO_PER_SHOT 1
#define PM_WEAPON_AMMO_NO_CONSUMPTION -1
#define PM_WEAPON_TIMER_HOLD_MSEC 1

/*
 * Complete firing and melee state-machine cluster shared by cgame and game.
 * The retained Windows cgame/game bodies are instruction-identical apart from
 * relocated globals and calls:
 *
 *   function                            cgame       game
 *   PM_Weapon_WeaponTimeAdjust          0x30013c50  0x20013b90
 *   PM_Weapon_FinishFiring              0x30013ea0  0x20013de0
 *   PM_Weapon_StartFiring               0x30013f20  0x20013e60
 *   PM_Weapon_GetAmmoRequired           0x300140d0  0x20014010
 *   PM_Weapon_CheckFiringAmmo           0x300140e0  0x20014020
 *   PM_Weapon_SetFPSFireAnim            0x300141b0  0x200140f0
 *   PM_Weapon_AddFiringAimSpreadScale   0x30014240  0x20014180
 *   PM_Weapon_FireWeapon                0x300142a0  0x200141e0
 *   PM_Weapon_FireMelee                 0x30014450  0x20014390
 *   PM_Weapon_FinishMelee               0x300144c0  0x20014400
 *   PM_Weapon_CheckForMelee             0x30014520  0x20014460
 *   PM_SetProneMovementOverride         0x3000d780  0x2000d530
 *
 * Linux game retains the same state transitions at RVAs 0x000360fa,
 * 0x000366b2, 0x0003679b, 0x00036997, 0x000369a1, 0x00036acc,
 * 0x00036b6a, 0x00036c0e, 0x00036e91, 0x00036f38, 0x00036fb7,
 * and 0x0002c5dd.  Mac symbols supply the canonical names that correct four
 * swapped or provisional cgame reconstruction names.
 *
 * Windows inlines the guard from PM_ContinueWeaponAnim(0) at three sites and
 * then calls PM_StartWeaponAnim(0); Linux and Mac retain the wrapper call.
 * The predicates are exact, so this common source uses the original
 * PM_ContinueWeaponAnim spelling without a platform variant.
 */

qboolean PM_Weapon_WeaponTimeAdjust(void)
{
    if (pm->ps->weaponTime != 0) {
        pm->ps->weaponTime -= pml.msec;
        if (pm->ps->weaponTime <= 0) {
            if (pml.weaponInfo->weaponTimeHold != 0 &&
                (pm->command.buttons & PM_BUTTON_FIRE) != 0 &&
                pm->ps->currentWeapon == pm->command.weapon &&
                PM_WeaponAmmoAvailable(pm->ps->currentWeapon) != 0) {
                pm->ps->weaponTime = PM_WEAPON_TIMER_HOLD_MSEC;
                if (pm->ps->weaponState == WEAPON_STATE_RECHAMBERING) {
                    PM_Weapon_FinishRechamber();
                } else if (pm->ps->weaponState == WEAPON_STATE_FIRING ||
                           pm->ps->weaponState == WEAPON_STATE_MELEE_WINDUP ||
                           pm->ps->weaponState == WEAPON_STATE_MELEE_RELAX) {
                    PM_ContinueWeaponAnim(PM_WEAPON_ANIM_IDLE);
                    pm->ps->weaponState = WEAPON_STATE_IDLE;
                }
            } else {
                pm->ps->weaponTime = 0;
            }
        }
    }

    if (pm->ps->weaponDelay != 0) {
        pm->ps->weaponDelay -= pml.msec;
        if (pm->ps->weaponDelay <= 0) {
            pm->ps->weaponDelay = 0;
            return qtrue;
        }
    }
    return qfalse;
}
