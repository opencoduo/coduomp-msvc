#include "../client_recovered.h"
#include "../globals.h"

// Source: uo_cgame_mp_x86.dll 0x30047960..0x30047bd3
//
// CG_CycleWeap — circular weapon-selection scanner. It is the orchestrator
// for the weapon-select cluster around CG_FinishWeaponChange: if the current weapon
// belongs to a numbered inventory slot, scan neighboring slots first; otherwise scan
// held weapon indices first. The two fallback orders intentionally differ by path,
// matching the instruction flow at 0x30047a35 and 0x30047b57.
//
// This function is not the exported VM dispatcher; it
// reads cg.snap, cg_weaponSelect.integer, bg_weaponInfos, cg weapon-slot/ammo globals, and
// commits cvars through CG_FinishWeaponChange/trap_Cvar_Set. The existing header
// The Mac CG_CycleWeap shares BG_GetStackSlotForWeapon and
// CG_SelectFirstWeaponInSlot, and the corresponding next/previous-weapon command
// callers establish the same circular selection role, resolving the source name.
/* BG_WeaponAmmo (0x30012260) is Mac BG_WeaponAmmo; no shared header declares it. */
int32_t BG_WeaponAmmo(const playerState_t *ps, int32_t weapon);

void CG_CycleWeap(int32_t forward, int32_t requireAmmo)
{
    int32_t step;
    int32_t stopSlot;
    int32_t stopWeapon;
    int32_t slot;
    int32_t weapon;

    if (!cg.snap) {
        return;
    }
    if (!(cg.snap->ps.playerStateFlags & PSF_ACTIVE_PLAYER)) {
        return;
    }

    if (forward) {
        step = 1;
        stopSlot = WEAPSLOT_PRIMARY_FIRST;
        stopWeapon = 1;
    } else {
        step = -1;
        stopSlot = WEAPSLOT_LAST_DROPPABLE;
        stopWeapon = BG_GetNumWeapons();
    }

    slot = BG_IsPlayerWeaponInSlot(&cg.predictedPlayerState, cg_weaponSelect.integer, qtrue);
    if (!slot) {
        slot = BG_GetStackSlotForWeapon(&cg.predictedPlayerState, cg_weaponSelect.integer, WEAPSLOT_NONE);
    }

    if (slot) {
        /* Walk the neighbouring inventory slots 1..7 circularly. */
        for (slot = (slot + step + WEAPSLOT_COUNT - 2) % (WEAPSLOT_COUNT - 1) + 1; slot != stopSlot;
             slot = (slot + step + WEAPSLOT_COUNT - 2) % (WEAPSLOT_COUNT - 1) + 1) {
            if (!cg.predictedPlayerState.weaponSlots[slot]) {
                continue;
            }
            if (requireAmmo && !BG_WeaponAmmo(&cg.predictedPlayerState, cg.predictedPlayerState.weaponSlots[slot])) {
                continue;
            }
            CG_FinishWeaponChange(cg.predictedPlayerState.weaponSlots[slot], cg_weaponSelect.integer);
            return;
        }
        if (CG_SelectFirstWeaponNotInSlot(forward, requireAmmo)) {
            return;
        }
        CG_SelectFirstWeaponInSlot(forward, requireAmmo);
    } else {
        /* Walk the held weapons that are not in a slot, skipping the current
         * weapon's alternates. */
        weapon = cg_weaponSelect.integer;
        for (;;) {
            weapon = (weapon + step + BG_GetNumWeapons() - 1) % BG_GetNumWeapons() + 1;
            if (weapon == stopWeapon) {
                break;
            }
            if (!Com_BitCheck(cg.predictedPlayerState.weaponBits, weapon)) {
                continue;
            }
            if (BG_IsPlayerWeaponAnAlt(weapon, cg_weaponSelect.integer)) {
                continue;
            }
            if (BG_IsPlayerWeaponInSlot(&cg.predictedPlayerState, weapon, qtrue)) {
                continue;
            }
            if (BG_GetStackSlotForWeapon(&cg.predictedPlayerState, weapon, WEAPSLOT_NONE)) {
                continue;
            }
            if (requireAmmo && !BG_WeaponAmmo(&cg.predictedPlayerState, weapon)) {
                continue;
            }
            CG_FinishWeaponChange(weapon, cg_weaponSelect.integer);
            return;
        }
        if (CG_SelectFirstWeaponInSlot(forward, requireAmmo)) {
            return;
        }
        CG_SelectFirstWeaponNotInSlot(forward, requireAmmo);
    }

    /* The selection is no longer held: clear it. Retail 0x30047b6d..0x30047bc8
     * is CG_FinishWeaponChange inlined with weapon 0 (Mac CG_CycleWeap ends
     * Com_BitCheck, CG_FinishWeaponChange); 0x30047b9c pushes that 0. */
    if (!Com_BitCheck(cg.predictedPlayerState.weaponBits, cg_weaponSelect.integer)) {
        CG_FinishWeaponChange(0, cg_weaponSelect.integer);
    }
}
