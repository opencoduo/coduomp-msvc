#include "../client_recovered.h"
#include "../globals.h"

// Source: uo_cgame_mp_x86.dll 0x300475f0..0x30047746
//
// Role: the local player's current weapon has just run dry; pick the best
// replacement weapon and commit it. Part of the cgame weapon-selection cluster
// (siblings 0x30047820 CG_SelectFirstWeaponInSlot, 0x300478a0, the
// wrap/cycle selector 0x30047960, and the commit primitive 0x30047390
// CG_FinishWeaponChange), all of which share the same held-bit / slot / ammo
// idioms and the same predicted-playerState globals. The sole caller
// (0x30022ef9) invokes it with no arguments after gating on cg.snap flags and
// the local client's predicted state, i.e. once per predicted frame when the
// active weapon is exhausted -- the classic CG_OutOfAmmoChange trigger.
//
// That server name is a
// script builtin in vehicle.c; this function touches no script VM, no vehicle
// state, and no precache path. It reads cg.snap, cg.currentWeaponInfo, the
// weapon-held bitset, the predicted clip/ammo arrays and the weapon-slot table,
// then commits a choice through CG_FinishWeaponChange -- weapon-select behavior,
// not precache. The same-module (cgame_mp.dll) PPC bank has CG_OutOfAmmoChange,
// whose documented behavior (switch away from an empty weapon to the next one
// that still has ammo) matches this body exactly; adopted behaviorally.
//
// ABI: takes no parameters (the caller at 0x30022ef9 sets up nothing before the
// plain CALL) and returns nothing meaningful (callers ignore EAX). The i386
// prologue reserves 0x1c bytes of stack (SUB ESP,0x1c) for the slot-priority
// scratch array; that and the EBX/ESI/EDI save/restore are calling-convention
// detail, not source behavior.
//
// Globals consumed (all in the cgame predicted-playerState cluster at 0x304831c4
// unless noted):
//   cg.snap (0x30459160)                       -- current client snapshot pointer
//   cg.currentWeaponInfo (0x30487980)          -- weaponInfo_t* of the active weapon
//   bg_weaponInfos[] (0x30134cd8)               -- weaponInfo_t* per registered weapon
//   bg_numWeapons (0x30134cd4)              -- count of registered weapons
//   cg.predictedPlayerState.weaponBits[] (0x304836f8)           -- "is weapon N held" bitset
//   cg.predictedPlayerState.weaponSlots[] (0x30483708) -- weapon index in each slot
//   cg.predictedPlayerState.clips[] (0x304834f8)     -- in-clip ammo, keyed by clipIndex
//   cg.predictedPlayerState.ammo[] (0x304832f8)      -- reserve ammo, keyed by ammoIndex
//   cg.predictedPlayerState (0x304831c4)       -- &cg.predictedPlayerState
//   cg_weaponSelect.integer (0x3044034c)              -- currently-selected weapon index

/* Slot-scan priority order (0x300476a3..0x300476d3): the weapon inventory
 * slots are searched 1,2,3,4,5,7,6 -- binoculars before satchel. */
#define CG_OUT_OF_AMMO_SLOT_SCAN_COUNT 7

/* BG_WeaponAmmo (0x30012260) is Mac BG_WeaponAmmo; no shared header declares it. */
int32_t BG_WeaponAmmo(const playerState_t *ps, int32_t weapon);

void CG_OutOfAmmoChange(void)
{
    int i;
    int slotOrder[CG_OUT_OF_AMMO_SLOT_SCAN_COUNT];
    int8_t slotWeapon;
    weaponInfo_t *weapInfo;

    /* 0x300475f0: no snapshot, no predicted player. */
    if (!cg.snap) {
        return;
    }

    /* 0x30047600..0x30047698: a stackable weapon first looks for another held,
     * stackable weapon in the same inventory slot with clip+reserve ammo. The
     * held test uses the signed word index (SAR 5). */
    weapInfo = cg.currentWeaponInfo;
    if (weapInfo->stackable) {
        for (i = 1; i <= BG_GetNumWeapons(); i++) {
            if (!Com_BitCheck(cg.predictedPlayerState.weaponBits, i)) {
                continue;
            }
            if (!BG_GetInfoForWeapon(i)->stackable) {
                continue;
            }
            if (BG_GetInfoForWeapon(i)->slot != weapInfo->slot) {
                continue;
            }
            if (BG_WeaponAmmo(&cg.predictedPlayerState, i)) {
                CG_FinishWeaponChange(i, cg_weaponSelect.integer);
                return;
            }
        }
    }

    /* 0x3004769d: only when the exhausted weapon (or its alt) occupies a slot,
     * scan the slots in priority order (unsigned count compare, JB). */
    if (BG_IsPlayerWeaponInSlot(&cg.predictedPlayerState, weapInfo->weaponIndex, qtrue)) {
        slotOrder[0] = WEAPSLOT_PRIMARY_FIRST;
        slotOrder[1] = WEAPSLOT_PRIMARY_SECOND;
        slotOrder[2] = WEAPSLOT_PISTOL;
        slotOrder[3] = WEAPSLOT_GRENADE;
        slotOrder[4] = WEAPSLOT_SMOKE_GRENADE;
        slotOrder[5] = WEAPSLOT_BINOCULAR;
        slotOrder[6] = WEAPSLOT_SATCHEL;

        for (i = 0; i < sizeof(slotOrder) / sizeof(slotOrder[0]); i++) {
            /* 0x300476e4: the slot byte is tested once in AL; the commit path
             * at 0x30047729 reads it again from memory. */
            slotWeapon = cg.predictedPlayerState.weaponSlots[slotOrder[i]];
            if (!slotWeapon) {
                continue;
            }
            if (BG_WeaponAmmo(&cg.predictedPlayerState, slotWeapon)) {
                CG_FinishWeaponChange(cg.predictedPlayerState.weaponSlots[slotOrder[i]], cg_weaponSelect.integer);
                return;
            }
        }
    }

    /* 0x30047716: fall back to the forward cycle that requires ammo. */
    CG_CycleWeap(qtrue, qtrue);
}
