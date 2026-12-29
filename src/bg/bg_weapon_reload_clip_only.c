/* PM_SwitchIfEmpty: the retail unit piece split from bg_weapon_reload.c; bg_weapon_reload.c includes it in place
 * unless BG_UNIT_PIECES is defined. */
#include "bg_pmove.h"

#include "bg_weapon.h"
#include "qcommon/q_bits.h"

#include <stdint.h>

/* Mac game and cgame PM_SwitchIfEmpty call BG_WeaponIsClipOnly, BG_ClipForWeapon
 * and BG_AmmoForWeapon and re-read pm->ps for each test. */
void PM_SwitchIfEmpty(void)
{
    if (!BG_WeaponIsClipOnly(pm->ps->currentWeapon)) {
        return;
    }
    if (pml.weaponInfo->weaponClass == WEAPCLASS_SPOTTER) {
        return;
    }
    if (pm->ps->clips[BG_ClipForWeapon(pm->ps->currentWeapon)]) {
        return;
    }
    if (pm->ps->ammo[BG_AmmoForWeapon(pm->ps->currentWeapon)]) {
        return;
    }

    (void)BG_TakePlayerWeapon(pm->ps, pm->ps->currentWeapon);
    PM_AddEvent(EV_NOAMMO);
}
