#include "../client_recovered.h"
#include "../globals.h"

// Source: uo_cgame_mp_x86.dll 0x300478a0..0x30047956
//
// CG_SelectFirstWeaponNotInSlot: scan the local player's held weapons by weapon
// index (over
// bg_weaponInfos[1..bg_numWeapons], gated by the cg.predictedPlayerState.weaponBits ownership
// bitset) in one direction and select the first held weapon that is NOT already
// assigned to a numbered inventory slot, committing the choice via
// CG_FinishWeaponChange. This is the by-index sibling of the by-slot sweep
// CG_SelectFirstWeaponInSlot (0x30047820); both live in the
// weapon-selection command cluster (0x300475f0 / 0x30047820 / 0x300478a0 /
// 0x30047960) and share the same held-bit / ammo / CG_FinishWeaponChange idioms
// and the same cg predicted-playerState globals.
//
// Name adjudication: CG_SelectFirstWeaponNotInSlot is recovered from the Mac
// cgame traceback symbol at code-section offset 0x55720. Its complete 0xec-byte
// PPC body has the same two inputs, scan direction, ownership test,
// BG_IsPlayerWeaponInSlot/BG_GetStackSlotForWeapon gates, optional ammo test,
// selection call, and boolean result. It is integer
// weapon-inventory logic: it iterates a weapon-ownership bitset, calls the two
// BG inventory-slot helpers, tests ammo, and calls CG_FinishWeaponChange. No exact
// same-module Windows symbol is present; the independent PPC body proves the
// exact shared-source name.
//
// Non-default register ABI (proven from the two callers at 0x30047a40 and
// 0x30047b65 in FUN_30047960, each of which sets EAX = a direction flag and
// PUSHes the require-ammo flag as one cdecl stack slot — caller does `ADD ESP,4`
// after the CALL — before the plain CALL; the function ends in a plain RET):
//   EAX          = forward     : nonzero -> scan weapon indices 1..bg_numWeapons
//                                ascending; zero -> scan bg_numWeapons..1
//                                descending (0x300478a6 JZ selects the branch).
//   [ESP+4]      = requireAmmo : when nonzero, skip a weapon unless it has ammo.
// Returns qtrue in EAX if a weapon was selected, qfalse if none qualified.
//
// Globals consumed:
//   cg.predictedPlayerState.weaponBits[]                (0x304836f8) — 128-bit "weapon N held" mask
//   cg.predictedPlayerState.clips[clipIndex] (0x304834f8) — in-clip ammo
//   cg.predictedPlayerState.ammo[ammoIndex]  (0x304832f8) — reserve ammo
//   bg_weaponInfos[weapon]              (0x30134cd8) — weaponInfo_t*, for clip/ammo index
//   bg_numWeapons                   (0x30134cd4) — registered weapon-info count
//   cg_weaponSelect.integer                   (0x3044034c) — currently-selected weapon index
//   &cg.predictedPlayerState           (0x304831c4) — playerState_t passed to the BG helpers
//
// Selection predicate (per candidate weapon `w`): the weapon must be held
// (cg.predictedPlayerState.weaponBits bit set), BG_IsPlayerWeaponInSlot(ps, w, checkAlt=1) must
// return 0 (the weapon is not currently placed in a tracked inventory slot), and
// BG_GetStackSlotForWeapon(ps, w, slot=0) must return 0 (it does not stack into a
// slot either). Such a "loose" held weapon is the selection target. When
// requireAmmo is set, it additionally requires clips[clipIndex] + ammo[ammoIndex]
// to be nonzero.

qboolean CG_SelectFirstWeaponNotInSlot(int32_t forward, int32_t requireAmmo)
{
    int32_t step;
    int32_t weapon;
    playerState_t *ps;
    weaponInfo_t *weaponInfo;
    int32_t slot;

    if (forward) {
        step = 1;
        weapon = 1;
    } else {
        weapon = BG_GetNumWeapons();
        step = -1;
    }

    for (;;) {
        if (Com_BitCheck(cg.predictedPlayerState.weaponBits, weapon)) {
            ps = &cg.predictedPlayerState;
            /* The stack test reuses the in-slot result (WEAPSLOT_NONE here):
             * LTCG weighs the call on that variable, not the propagated 0, so
             * BG_GetStackSlotForWeapon stays a call (0x300478f2) as in retail
             * (a literal argument inlines it). */
            slot = BG_IsPlayerWeaponInSlot(ps, weapon, 1);
            if (slot == WEAPSLOT_NONE &&
                BG_GetStackSlotForWeapon(ps, weapon, slot) == WEAPSLOT_NONE) {
                if (requireAmmo) {
                    /* Original behavior: an empty weapon re-enters the loop
                     * without advancing `weapon` (0x30047926 JZ 0x300478c0), so
                     * the scan repeats the same weapon. */
                    if (!BG_WeaponAmmo(&cg.predictedPlayerState, weapon)) {
                        continue;
                    }
                }
                CG_FinishWeaponChange(weapon, cg_weaponSelect.integer);
                return qtrue;
            }
        }

        weapon += step;
        if (weapon == 0 || weapon == BG_GetNumWeapons()) {
            return qfalse;
        }
    }
}
