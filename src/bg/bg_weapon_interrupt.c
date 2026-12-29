#include "bg_pmove.h"

#include "bg_weapon.h"

/*
 * Weapon-state interruption predicates shared by cgame and game. The retained
 * Windows bodies are instruction-identical apart from relocated globals and
 * calls:
 *
 *   uo_cgame_mp_x86.dll  0x30012120, 0x300121b0
 *   uo_game_mp_x86.dll   0x20012060, 0x200120f0
 *
 * Linux game implements the same state matrices at RVAs 0x000338b0 and
 * 0x00033a44. Windows inlines BG_GetInfoForWeapon and retains the direct
 * PM_ContinueWeaponAnim calls in these two bodies. The Mac
 * cgame/game symbol banks independently preserve both canonical names,
 * including the original `Interupt` spelling.
 */

qboolean PM_InteruptWeaponWithProneMove(void)
{
    playerState_t *ps = pm->ps;

    if ((ps->playerStateFlags & PMF_ADS) != 0 &&
        BG_GetInfoForWeapon(ps->currentWeapon)->weaponClass == WEAPCLASS_LMG) {
        return qfalse;
    }

    if (ps->weaponState == WEAPON_STATE_IDLE ||
        ps->weaponState == WEAPON_STATE_RAISING ||
        ps->weaponState == WEAPON_STATE_DROPPING ||
        ps->weaponState == WEAPON_STATE_RELOADING ||
        ps->weaponState == WEAPON_STATE_RELOAD_START ||
        ps->weaponState == WEAPON_STATE_RELOAD_END ||
        ps->weaponState == WEAPON_STATE_RELOAD_START_INTERRUPT ||
        ps->weaponState == WEAPON_STATE_RELOADING_INTERRUPT ||
        ps->weaponState == WEAPON_STATE_RECHAMBERING) {
        return qtrue;
    }
    if (ps->weaponState == WEAPON_STATE_FIRING || ps->weaponState == WEAPON_STATE_MELEE_RELAX) {
        return qfalse;
    }
    pm->ps->weaponTime = 0;
    pm->ps->weaponDelay = 0;
    pm->ps->weaponState = WEAPON_STATE_IDLE;
    PM_ContinueWeaponAnim(PM_WEAPON_ANIM_IDLE);
    return qtrue;
}

qboolean PM_InteruptWeaponWithSprintMove(void)
{
    playerState_t *ps = pm->ps;

    if (ps->weaponState == WEAPON_STATE_IDLE ||
        ps->weaponState == WEAPON_STATE_RAISING ||
        ps->weaponState == WEAPON_STATE_DROPPING ||
        ps->weaponState == WEAPON_STATE_RELOADING ||
        ps->weaponState == WEAPON_STATE_RELOAD_START ||
        ps->weaponState == WEAPON_STATE_RELOAD_END ||
        ps->weaponState == WEAPON_STATE_RELOAD_START_INTERRUPT ||
        ps->weaponState == WEAPON_STATE_RELOADING_INTERRUPT ||
        ps->weaponState == WEAPON_STATE_RECHAMBERING) {
        return qtrue;
    }
    if (ps->weaponState == WEAPON_STATE_FIRING ||
        ps->weaponState == WEAPON_STATE_MELEE_WINDUP ||
        ps->weaponState == WEAPON_STATE_MELEE_RELAX) {
        return qfalse;
    }
    pm->ps->weaponTime = 0;
    pm->ps->weaponDelay = 0;
    pm->ps->weaponState = WEAPON_STATE_IDLE;
    PM_ContinueWeaponAnim(PM_WEAPON_ANIM_SWITCH_RAISE);
    return qtrue;
}
