/* PM_Weapon_CheckForDeployBreakdown: the retail unit piece split from bg_weapon_transition.c; bg_weapon_transition.c includes it in place
 * unless BG_UNIT_PIECES is defined. */
#include "bg_pmove.h"

#include "bg_player_state.h"
#include "bg_vehicle.h"
#include "bg_weapon.h"
#include "qcommon/q_bits.h"

#include <stdint.h>

#define PM_CHANGE_ADS_EPSILON 9.9999997e-05f
#define PM_AIM_SPREAD_SCALE_ALT_SWITCH_MIN 128.0f

void PM_Weapon_CheckForDeployBreakdown(void)
{
    int32_t weaponClass = pml.weaponInfo->weaponClass;

    if (weaponClass != WEAPCLASS_LMG && weaponClass != WEAPCLASS_SPOTTER) {
        return;
    }
    if (pm->adsInputBlocked != 0) {
        return;
    }

    switch (pm->ps->weaponState) {
    case WEAPON_STATE_RAISING:
    case WEAPON_STATE_DROPPING:
    case WEAPON_STATE_MELEE_WINDUP:
    case WEAPON_STATE_MELEE_RELAX:
        return;

    case WEAPON_STATE_BREAKING_DOWN:
        if (pm->weaponAnimscriptEnabled != 0) {
            BG_AnimScriptEvent(pm->ps, ANIM_EVENT_LMG_BREAKDOWN, qtrue, qtrue);
        }
        break;

    case WEAPON_STATE_RELOADING:
    case WEAPON_STATE_RELOADING_INTERRUPT:
    case WEAPON_STATE_RELOAD_START:
    case WEAPON_STATE_RELOAD_START_INTERRUPT:
    case WEAPON_STATE_RELOAD_END:
        if ((pm->ps->playerStateFlags & PMF_ADS) != 0) {
            return;
        }
        break;

    default:
        break;
    }

    if ((pm->ps->playerStateFlags & PMF_ADS) != 0 &&
        pm->ps->adsFraction != 1.0f &&
        pm->ps->weaponState != WEAPON_STATE_DEPLOYING) {
        PM_BeginWeaponDeploy();
    } else if ((pm->ps->playerStateFlags & PMF_ADS) == 0 &&
               pm->ps->adsFraction != 0.0f &&
               pm->ps->weaponState != WEAPON_STATE_BREAKING_DOWN) {
        PM_BeginWeaponBreakingdown();
    }
}
