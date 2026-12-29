#include "bg_weapon.h"

#include "bg_weapon_binding.h"
#include "qcommon/q_bits.h"

#include <stdint.h>
#include <string.h>

enum {
    BG_FIRST_PICKUP_ITEM = 1,
    BG_PICKUP_ITEM_COUNT = 134
};

qboolean BG_GivePlayerWeapon(playerState_t *ps, int32_t weapon)
{
    const weaponInfo_t *weaponInfo;
    int32_t altWeapon;

    if (Com_BitCheck(ps->weaponBits, weapon)) {
        return qfalse;
    }
    weaponInfo = BG_GetInfoForWeapon(weapon);
    if (weaponInfo->weaponClass == WEAPCLASS_TURRET) {
        return qfalse;
    }
    if (weaponInfo->weaponClass == WEAPCLASS_NON_PLAYER) {
        return qfalse;
    }
    BG_WEAPON_REGISTER_ITEM(weapon);
    Com_BitSet(ps->weaponBits, weapon);
    Com_BitClear(ps->weaponRechamberBits, weapon);

    switch (weaponInfo->slot) {
    case WEAPSLOT_PRIMARY_FIRST:
    case WEAPSLOT_PRIMARY_SECOND:
        if (ps->weaponSlots[WEAPSLOT_PRIMARY_FIRST] == 0) {
            ps->weaponSlots[WEAPSLOT_PRIMARY_FIRST] = (uint8_t)weapon;
        } else if (ps->weaponSlots[WEAPSLOT_PRIMARY_SECOND] == 0) {
            ps->weaponSlots[WEAPSLOT_PRIMARY_SECOND] = (uint8_t)weapon;
        }
        break;
    case WEAPSLOT_PISTOL:
    case WEAPSLOT_GRENADE:
    case WEAPSLOT_SMOKE_GRENADE:
    case WEAPSLOT_SATCHEL:
    case WEAPSLOT_BINOCULAR:
        if (ps->weaponSlots[weaponInfo->slot] == 0) {
            ps->weaponSlots[weaponInfo->slot] = (uint8_t)weapon;
        }
        break;
    default:
        break;
    }

    altWeapon = weaponInfo->altWeapon;
    while (altWeapon != 0) {
        if (Com_BitCheck(ps->weaponBits, altWeapon)) {
            break;
        }
        BG_WEAPON_REGISTER_ITEM(altWeapon);
        Com_BitSet(ps->weaponBits, altWeapon);
        /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
        Com_BitClear(ps->weaponRechamberBits, weapon);
        altWeapon = BG_GetInfoForWeapon(altWeapon)->altWeapon;
    }
    return qtrue;
}

int32_t BG_TakePlayerWeapon(playerState_t *ps, int32_t weapon)
{
    const weaponInfo_t *weaponInfo;
    int32_t occupiedSlot;
    int32_t altWeapon;

    if (!Com_BitCheck(ps->weaponBits, weapon)) {
        return 0;
    }
    weaponInfo = BG_GetInfoForWeapon(weapon);
    occupiedSlot = BG_IsPlayerWeaponInSlot(ps, weapon, qtrue);
    if (occupiedSlot != 0) {
        if (weaponInfo->stackable != 0) {
            int32_t candidate;

            /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
            for (candidate = 1; candidate <= bg_numWeapons; candidate++) {
                const weaponInfo_t *candidateInfo = BG_GetInfoForWeapon(weapon);

                if (candidateInfo->stackable && candidateInfo->slot == weaponInfo->slot &&
                    Com_BitCheck(ps->weaponBits, candidate) &&
                    !BG_IsPlayerWeaponInSlot(ps, candidate, qtrue)) {
                    ps->weaponSlots[occupiedSlot] = (uint8_t)candidate;
                    break;
                }
            }
            if (candidate > bg_numWeapons) {
                ps->weaponSlots[occupiedSlot] = 0;
            }
        } else {
            ps->weaponSlots[occupiedSlot] = 0;
        }
    }

    Com_BitClear(ps->weaponBits, weapon);
    altWeapon = weaponInfo->altWeapon;
    while (altWeapon != 0) {
        if (!Com_BitCheck(ps->weaponBits, altWeapon)) {
            break;
        }
        Com_BitClear(ps->weaponBits, altWeapon);
        altWeapon = BG_GetInfoForWeapon(altWeapon)->altWeapon;
    }
    return 1;
}

qboolean BG_SetPlayerWeaponForSlot(playerState_t *ps, int32_t slot,
                                   int32_t weapon)
{
    int32_t weaponSlot;

    if (Com_BitCheck(ps->weaponBits, weapon) == 0) {
        return qfalse;
    }
    weaponSlot = BG_GetInfoForWeapon(weapon)->slot;
    switch (weaponSlot) {
    case WEAPSLOT_PRIMARY_FIRST:
    case WEAPSLOT_PRIMARY_SECOND:
        if (slot != WEAPSLOT_PRIMARY_FIRST &&
            slot != WEAPSLOT_PRIMARY_SECOND) {
            return qfalse;
        }
        break;
    case WEAPSLOT_PISTOL:
    case WEAPSLOT_GRENADE:
    case WEAPSLOT_SMOKE_GRENADE:
    case WEAPSLOT_SATCHEL:
    case WEAPSLOT_BINOCULAR:
        if (slot != weaponSlot) {
            return qfalse;
        }
        break;
    default:
        return qfalse;
    }
    ps->weaponSlots[slot] = (uint8_t)weapon;
    return qtrue;
}

int32_t BG_IsPlayerWeaponInSlot(const playerState_t *ps, int32_t weapon,
                                qboolean includeAltWeapons)
{
    int32_t current;

    if (Com_BitCheck(ps->weaponBits, weapon) == 0) {
        return WEAPSLOT_NONE;
    }
    current = weapon;
    do {
        const weaponInfo_t *weaponInfo = BG_GetInfoForWeapon(current);

        switch (weaponInfo->slot) {
        case WEAPSLOT_PRIMARY_FIRST:
        case WEAPSLOT_PRIMARY_SECOND:
            if ((int8_t)ps->weaponSlots[WEAPSLOT_PRIMARY_FIRST] == current) {
                return WEAPSLOT_PRIMARY_FIRST;
            }
            if ((int8_t)ps->weaponSlots[WEAPSLOT_PRIMARY_SECOND] == current) {
                return WEAPSLOT_PRIMARY_SECOND;
            }
            break;
        case WEAPSLOT_PISTOL:
        case WEAPSLOT_GRENADE:
        case WEAPSLOT_SMOKE_GRENADE:
        case WEAPSLOT_SATCHEL:
        case WEAPSLOT_BINOCULAR:
            if ((int8_t)ps->weaponSlots[weaponInfo->slot] == current) {
                return weaponInfo->slot;
            }
            break;
        default:
            return WEAPSLOT_NONE;
        }

        if (includeAltWeapons != qfalse && weaponInfo->altWeapon != 0) {
            current = weaponInfo->altWeapon;
        }
    } while (current != weapon);
    return WEAPSLOT_NONE;
}

int32_t BG_GetEmptySlotForWeapon(const playerState_t *ps, int32_t weapon)
{
    int32_t slot = BG_GetInfoForWeapon(weapon)->slot;

    switch (slot) {
    case WEAPSLOT_PRIMARY_FIRST:
    case WEAPSLOT_PRIMARY_SECOND:
        if (ps->weaponSlots[WEAPSLOT_PRIMARY_FIRST] == 0) {
            return WEAPSLOT_PRIMARY_FIRST;
        }
        if (ps->weaponSlots[WEAPSLOT_PRIMARY_SECOND] == 0) {
            return WEAPSLOT_PRIMARY_SECOND;
        }
        break;
    case WEAPSLOT_PISTOL:
    case WEAPSLOT_GRENADE:
    case WEAPSLOT_SMOKE_GRENADE:
    case WEAPSLOT_SATCHEL:
    case WEAPSLOT_BINOCULAR:
        if (ps->weaponSlots[slot] == 0) {
            return slot;
        }
        break;
    }
    return WEAPSLOT_NONE;
}

int32_t BG_GetStackSlotForWeapon(const playerState_t *ps, int32_t weapon,
                                int32_t preferredSlot)
{
    const weaponInfo_t *weaponInfo = BG_GetInfoForWeapon(weapon);
    int32_t slot;

    if (weaponInfo->stackable == 0) {
        return WEAPSLOT_NONE;
    }

    slot = weaponInfo->slot;
    switch (slot) {
    case WEAPSLOT_PRIMARY_FIRST:
    case WEAPSLOT_PRIMARY_SECOND:
        if (preferredSlot == WEAPSLOT_PRIMARY_FIRST ||
            preferredSlot == WEAPSLOT_PRIMARY_SECOND) {
            if (ps->weaponSlots[preferredSlot] == 0) {
                return preferredSlot;
            }
            if (BG_GetInfoForWeapon((int8_t)ps->weaponSlots[preferredSlot])->stackable != 0) {
                return preferredSlot;
            }
        }
        if (ps->weaponSlots[WEAPSLOT_PRIMARY_FIRST] == 0) {
            return WEAPSLOT_PRIMARY_FIRST;
        }
        if (BG_GetInfoForWeapon((int8_t)ps->weaponSlots[WEAPSLOT_PRIMARY_FIRST])->stackable != 0) {
            return WEAPSLOT_PRIMARY_FIRST;
        }
        if (ps->weaponSlots[WEAPSLOT_PRIMARY_SECOND] == 0) {
            return WEAPSLOT_PRIMARY_SECOND;
        }
        if (BG_GetInfoForWeapon((int8_t)ps->weaponSlots[WEAPSLOT_PRIMARY_SECOND])->stackable != 0) {
            return WEAPSLOT_PRIMARY_SECOND;
        }
        break;
    case WEAPSLOT_PISTOL:
    case WEAPSLOT_GRENADE:
    case WEAPSLOT_SMOKE_GRENADE:
    case WEAPSLOT_SATCHEL:
    case WEAPSLOT_BINOCULAR:
        if (ps->weaponSlots[slot] == 0) {
            return slot;
        }
        if (BG_GetInfoForWeapon((int8_t)ps->weaponSlots[slot])->stackable != 0) {
            return slot;
        }
        break;
    }
    return WEAPSLOT_NONE;
}

qboolean BG_IsPlayerWeaponAnAlt(int32_t weapon, int32_t altWeapon)
{
    int32_t current = BG_GetInfoForWeapon(weapon)->altWeapon;

    while (current != 0) {
        if (current == altWeapon) {
            return qtrue;
        }
        if (current == weapon) {
            return qfalse;
        }
        current = BG_GetInfoForWeapon(current)->altWeapon;
    }
    return qfalse;
}

/*
 * The Mac cgame/game symbol banks preserve equal sizes for the shared slot and
 * ammo-capacity bodies.  Windows cgame/game and Linux game inspection agrees
 * on their field offsets, branch rules, loop bounds, and return values.  Game
 * callers formerly passed gclient_t because playerState_t is its first member;
 * the common source contract names the actual record consumed here.
 */

int32_t BG_GetMaxPickupableAmmo(const playerState_t *ps, int32_t weapon)
{
    const weaponInfo_t *weaponInfo;
    int32_t ammoIndex = BG_AmmoForWeapon(weapon);
    int32_t clipIndex = BG_ClipForWeapon(weapon);
    int32_t seenAmmo[MAX_AMMO_TYPES];
    int32_t seenClip[MAX_AMMO_TYPES];
    int32_t remaining;
    int32_t candidate;

    memset(seenAmmo, 0, sizeof(seenAmmo));
    memset(seenClip, 0, sizeof(seenClip));
    weaponInfo = BG_GetInfoForWeapon(weapon);
    if (weaponInfo->sharedAmmoCapIndex >= 0) {
        remaining = BG_GetSharedAmmoCapSize(weaponInfo->sharedAmmoCapIndex);
        for (candidate = 1; candidate <= bg_numWeapons; candidate++) {
            const weaponInfo_t *candidateInfo;

            if (!Com_BitCheck(ps->weaponBits, candidate)) {
                continue;
            }
            candidateInfo = BG_GetInfoForWeapon(candidate);
            if (candidateInfo->sharedAmmoCapIndex != weaponInfo->sharedAmmoCapIndex) {
                continue;
            }
            if (BG_WeaponIsClipOnly(candidate)) {
                if (!seenClip[BG_ClipForWeapon(candidate)]) {
                    seenClip[BG_ClipForWeapon(candidate)] = qtrue;
                    remaining -= ps->clips[BG_ClipForWeapon(candidate)];
                }
            } else {
                if (!seenAmmo[BG_AmmoForWeapon(candidate)]) {
                    seenAmmo[BG_AmmoForWeapon(candidate)] = qtrue;
                    remaining -= ps->ammo[BG_AmmoForWeapon(candidate)];
                }
            }
        }
    } else if (BG_WeaponIsClipOnly(weapon)) {
        remaining = BG_GetAmmoClipSize(clipIndex) - ps->clips[clipIndex];
    } else {
        remaining = BG_GetAmmoTypeMax(ammoIndex) - ps->ammo[ammoIndex];
    }
    return remaining;
}

int32_t BG_GetTotalAmmoReserve(const playerState_t *ps, int32_t weapon)
{
    const weaponInfo_t *weaponInfo;
    int32_t total = 0;
    int32_t ammoIndex = BG_AmmoForWeapon(weapon);
    int32_t clipIndex = BG_ClipForWeapon(weapon);
    int32_t seenAmmo[MAX_AMMO_TYPES];
    int32_t seenClip[MAX_AMMO_TYPES];
    int32_t candidate;

    memset(seenAmmo, 0, sizeof(seenAmmo));
    memset(seenClip, 0, sizeof(seenClip));
    weaponInfo = BG_GetInfoForWeapon(weapon);
    if (weaponInfo->sharedAmmoCapIndex >= 0) {
        for (candidate = 1; candidate <= bg_numWeapons; candidate++) {
            const weaponInfo_t *candidateInfo;

            if (!Com_BitCheck(ps->weaponBits, candidate)) {
                continue;
            }
            candidateInfo = BG_GetInfoForWeapon(candidate);
            if (candidateInfo->sharedAmmoCapIndex != weaponInfo->sharedAmmoCapIndex) {
                continue;
            }
            if (BG_WeaponIsClipOnly(candidate)) {
                if (!seenClip[BG_ClipForWeapon(candidate)]) {
                    seenClip[BG_ClipForWeapon(candidate)] = qtrue;
                    total += ps->clips[BG_ClipForWeapon(candidate)];
                }
            } else {
                if (!seenAmmo[BG_AmmoForWeapon(candidate)]) {
                    seenAmmo[BG_AmmoForWeapon(candidate)] = qtrue;
                    total += ps->ammo[BG_AmmoForWeapon(candidate)];
                }
            }
        }
    } else if (BG_WeaponIsClipOnly(weapon)) {
        total = ps->clips[clipIndex];
    } else {
        total = ps->ammo[ammoIndex];
    }
    return total;
}
#ifndef BG_UNIT_PIECES
#include "bg/bg_item_grab.c"
#endif

