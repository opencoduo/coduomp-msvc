#include "../client_recovered.h"
#include "../globals.h"

// Source: uo_cgame_mp_x86.dll 0x30047820..0x30047898
//
// Role: scan the local player's weapon inventory slots in one direction and
// select the first slot that holds a usable weapon, committing the choice via
// CG_FinishWeaponChange. Part of the weapon-selection command cluster
// (0x300475f0 / 0x300478a0 / 0x30047960 all share the same slot/ammo idioms and
// the same globals). This helper is the plain linear slot sweep: forward selects
// slots 1..7 in order, backward selects slots 7..1.
//
// The Mac CG_SelectFirstWeaponInSlot is called by
// CG_CycleWeap in the same position where Windows CG_CycleWeap calls this
// directional slot sweep, resolving the source name despite the inlined Mac
// weapon-selection tail.
//
// Non-default register ABI (proven from the caller at 0x30047a52, which sets
// EAX=ESI = the forward/backward direction flag and EDI=[ESP+0x20] = the
// require-ammo flag before the plain CALL; the function ends in a plain RET and
// takes no stack arguments):
//   EAX = forward   : nonzero -> sweep slots 1..7; zero -> sweep slots 7..1
//   EDI = requireAmmo: when nonzero, skip a slot's weapon unless it has ammo
// Returns qtrue in EAX if a weapon was selected, qfalse if no slot qualified.
//
// Globals consumed (all fields of the cgame predicted playerState at 0x304831c4):
//   cg.predictedPlayerState.weaponSlots[slot] (0x30483708) — weapon index in each slot
//   cg.predictedPlayerState.clips[clipIndex]  (0x304834f8) — in-clip ammo
//   cg.predictedPlayerState.ammo[ammoIndex]   (0x304832f8) — reserve ammo
//   bg_weaponInfos[weapon] (0x30134cd8) — weaponInfo_t*, for clipIndex/ammoIndex
//   cg_weaponSelect.integer (0x3044034c) — the currently-selected weapon index
/* BG_WeaponAmmo (0x30012260) is Mac BG_WeaponAmmo; no shared header declares it. */
int32_t BG_WeaponAmmo(const playerState_t *ps, int32_t weapon);

/* Mac CG_SelectFirstWeaponInSlot 0x55840: do/while slot walk, BG_WeaponAmmo
 * test, CG_FinishWeaponChange (ours CG_FinishWeaponChange). */
qboolean CG_SelectFirstWeaponInSlot(int32_t forward, int32_t requireAmmo)
{
    int32_t slot;
    int32_t step;

    /* Forward sweeps slots 1..7, backward sweeps 7..1. */
    if (forward) {
        step = 1;
        slot = 1;
    } else {
        step = -1;
        slot = 7;
    }

    do {
        if (cg.predictedPlayerState.weaponSlots[slot]) {
            if (!requireAmmo || BG_WeaponAmmo(&cg.predictedPlayerState, cg.predictedPlayerState.weaponSlots[slot])) {
                CG_FinishWeaponChange(cg.predictedPlayerState.weaponSlots[slot], cg_weaponSelect.integer);
                return qtrue;
            }
        }
        slot += step;
    } while (slot && slot != WEAPSLOT_COUNT);

    return qfalse;
}
