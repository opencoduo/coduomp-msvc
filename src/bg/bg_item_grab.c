/* BG_CanItemBeGrabbed: the retail unit piece split from bg_weapon_inventory.c; bg_weapon_inventory.c includes it in place
 * unless BG_UNIT_PIECES is defined. */
#include "bg_weapon.h"

#include "bg_weapon_binding.h"
#include "qcommon/q_bits.h"

#include <stdint.h>
#include <string.h>

#ifdef BG_UNIT_PIECES

enum {
    BG_FIRST_PICKUP_ITEM = 1,
    BG_PICKUP_ITEM_COUNT = 134
};
#endif

qboolean BG_CanItemBeGrabbed(const entityState_t *itemState,
                             const playerState_t *ps, int32_t traceMode)
{
    int32_t itemIndex = itemState->itemIndex;
    const gitem_t *item;
    int32_t weapon;

    if (itemIndex < BG_FIRST_PICKUP_ITEM || itemIndex >= BG_PICKUP_ITEM_COUNT) {
        Com_Error(ERR_DROP, "\x15" "BG_CanItemBeGrabbed: index out of range");
    }
    itemIndex = itemState->itemIndex;
    item = &bg_itemlist[itemIndex];
    if (itemState->clientNum == ps->psClientNum) {
        return qfalse;
    }

    switch (item->type) {
    case IT_WEAPON:
        weapon = item->weapon;
        if (Com_BitCheck(ps->weaponBits, weapon)) {
            if (BG_GetMaxPickupableAmmo(ps, weapon) <= 0) {
                return qfalse;
            }
        } else if (traceMode != 0) {
            return qfalse;
        }
        return qtrue;
    case IT_HEALTH:
        if (ps->stats[STAT_HEALTH] >= ps->stats[STAT_MAX_HEALTH]) {
            return qfalse;
        }
        return qtrue;
    case IT_AMMO:
        weapon = item->weapon;
        if (Com_BitCheck(ps->weaponBits, weapon)) {
            if (BG_GetMaxPickupableAmmo(ps, weapon) <= 0) {
                return qfalse;
            }
        } else if (!BG_WeaponIsClipOnly(weapon) || BG_GetMaxPickupableAmmo(ps, weapon) <= 0) {
            return qfalse;
        }
        return qtrue;
    case IT_BAD:
        Com_Error(ERR_DROP, "\x15" "BG_CanItemBeGrabbed: IT_BAD");
        break;
    }
    return qfalse;
}
