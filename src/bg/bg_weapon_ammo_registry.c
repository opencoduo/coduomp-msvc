/* BG_ClipForWeapon, BG_AmmoForWeapon, BG_WeaponIsClipOnly: the retail unit piece split from bg_weapon_registry.c; bg_weapon_registry.c includes it in place
 * unless BG_UNIT_PIECES is defined. */
#include "bg_weapon.h"

#include "bg_weapon_binding.h"
#include "qcommon/q_string.h"

#include <stdint.h>
#include <string.h>

/*
 * These three accessors are instruction-identical between the authoritative
 * Windows cgame and game modules apart from the weapon-table relocation:
 *
 *   uo_cgame_mp_x86.dll  0x30012230, 0x30012240, 0x30012250
 *   uo_game_mp_x86.dll   0x20012170, 0x20012180, 0x20012190
 *
 * The Linux game module performs the same lookup and field loads at RVAs
 * 0x00033bad, 0x00033bd6, and 0x00033bff.  The Mac cgame/game symbol banks
 * independently preserve the canonical names.
 */
int32_t BG_ClipForWeapon(int32_t weapon)
{
    return BG_GetInfoForWeapon(weapon)->clipIndex;
}

int32_t BG_AmmoForWeapon(int32_t weapon)
{
    return BG_GetInfoForWeapon(weapon)->ammoIndex;
}

int32_t BG_WeaponIsClipOnly(int32_t weapon)
{
    return BG_GetInfoForWeapon(weapon)->clipRequired;
}
