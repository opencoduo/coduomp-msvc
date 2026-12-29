/* BG_WeaponAmmo: retail cgame bg_weapons (split from recovered_weapon_score_cvar_leaves.c). */

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

// Source RVA: 0x30012260
int32_t BG_WeaponAmmo(const playerState_t *ps, int32_t weapon)
{
    int ammoIndex = BG_AmmoForWeapon(weapon);
    int clipIndex = BG_ClipForWeapon(weapon);

    return ps->ammo[ammoIndex] + ps->clips[clipIndex];
}
