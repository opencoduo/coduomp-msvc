/* PM_Weapon_CheckForChangeWeapon: the retail unit piece split from bg_weapon_transition.c; bg_weapon_transition.c includes it in place
 * unless BG_UNIT_PIECES is defined. */
#include "bg_pmove.h"

#include "bg_player_state.h"
#include "bg_vehicle.h"
#include "bg_weapon.h"
#include "qcommon/q_bits.h"

#include <stdint.h>

#define PM_CHANGE_ADS_EPSILON 9.9999997e-05f
#define PM_AIM_SPREAD_SCALE_ALT_SWITCH_MIN 128.0f

void PM_Weapon_CheckForChangeWeapon(void)
{
    if (pml.weaponInfo->weaponType == WEAPTYPE_GRENADE &&
        pml.weaponInfo->specialTimeEnabled != 0 &&
        pm->ps->grenadeTimeLeft < pml.weaponInfo->specialTimeThreshold &&
        pm->ps->grenadeTimeLeft != 0 &&
        Com_BitCheck(pm->ps->weaponBits, pm->ps->currentWeapon) != qfalse) {
        return;
    }

    if (pm->ps->weaponTime != 0 &&
        pm->ps->weaponState != WEAPON_STATE_RELOADING &&
        pm->ps->weaponState != WEAPON_STATE_RELOAD_START &&
        pm->ps->weaponState != WEAPON_STATE_RELOAD_END &&
        pm->ps->weaponState != WEAPON_STATE_RELOAD_START_INTERRUPT &&
        pm->ps->weaponState != WEAPON_STATE_RELOADING_INTERRUPT &&
        pm->ps->weaponState != WEAPON_STATE_RECHAMBERING &&
        (pm->ps->weaponState == WEAPON_STATE_FIRING ||
         pm->ps->weaponState == WEAPON_STATE_MELEE_WINDUP ||
         pm->ps->weaponState == WEAPON_STATE_MELEE_RELAX ||
         pm->ps->weaponDelay != 0)) {
        return;
    }

    if ((pm->ps->playerStateFlags & PMF_LADDER) != 0) {
        if (pm->ps->currentWeapon != 0) {
            PM_BeginWeaponChange(pm->ps->currentWeapon, 0);
        }
        return;
    }

    if ((pm->ps->playerStateFlags & PMF_WEAPON_DISABLED) != 0 ||
        (((pm->ps->entityStateFlags & EF_IN_VEHICLE) != 0 &&
          (pm->ps->entityStateFlags & EF_VEHICLE_ALLOW_WEAPON) == 0) &&
         BG_AllowPlayerWeaponAtVehiclePos(pm->ps->vehicleType,
                                          pm->ps->vehiclePosition) == qfalse)) {
        if (pm->ps->currentWeapon != 0) {
            PM_BeginWeaponChange(pm->ps->currentWeapon, 0);
        }
        return;
    }

    if (pm->ps->currentWeapon == pm->command.weapon ||
        ((pm->ps->playerStateFlags & PMF_FOLLOW) != 0 &&
         pm->ps->currentWeapon != 0) ||
        (pm->command.weapon != 0 &&
         Com_BitCheck(pm->ps->weaponBits, pm->command.weapon) == qfalse)) {
        if (pm->ps->currentWeapon != 0 &&
            Com_BitCheck(pm->ps->weaponBits, pm->ps->currentWeapon) == qfalse) {
            PM_BeginWeaponChange(pm->ps->currentWeapon, 0);
        }
        return;
    }

    PM_BeginWeaponChange(pm->ps->currentWeapon, pm->command.weapon);
}
