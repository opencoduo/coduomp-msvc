// Source: uo_cgame_mp_x86.dll 0x30044ac0..0x30044b87
//
// CG_RegisterItemVisuals(itemNum) — register (once) all render assets for a single
// item: its world model, icon model, HUD icon shader, and pickup sound. The result
// is cached in cg_items[itemNum] (itemInfo_t, 0x304531a0, stride 0x24) and the
// "registered" flag is set so a later call is a no-op.
// REJECTED — this body is
// item asset registration: it contains NO x87 instructions, no sin/cos, and no
// debug-line traps. The real identity is proven by the call graph: this function is
// the lazy-init target invoked by CG_Item (0x3001e680) and CG_RegisterItems
// (config-string decode loop) whenever an item's cache slot is not yet registered,
// and it registers the item's models/icon/sound from bg_itemlist[itemNum].
//
// ABI: itemNum arrives in EAX (custom register-argument convention; the callers
// CG_Item / CG_RegisterWeapon compute the index into EAX before the CALL). The
// function pushes/pops ECX only to reserve one 4-byte stack local and returns void.
//
// The item table at .data 0x300827a0 is the shared bg_itemlist[] (gitem_t).

#include "client/cgame/client_recovered.h"

/* Model categories passed to trap_R_RegisterModel for the two model-name slots.
 * 0x30044b0f..b18: NEG EDX; SBB EDX,EDX; ADD EDX,7 computes 7 when the loop index
 * (EDI) is 0 and 6 when it is 1 — i.e. category 7 for worldModel, 6 for iconModel. */
enum {
    CG_ITEM_MODEL_CATEGORY_WORLD = 7, /* gitem_t.worldModel (+0x08) */
    CG_ITEM_MODEL_CATEGORY_ICON  = 6, /* gitem_t.iconModel  (+0x0c) */
    CG_ITEM_ICON_SHADER_PARAM    = 5  /* second arg to CG_RegisterShader for hudIcon */
};

void CG_RegisterItemVisuals(int itemNum)
{
    itemInfo_t *itemInfo;
    const gitem_t *item;
    int i;

    itemInfo = &cg_items[itemNum];
    if (itemInfo->registered) {
        return;
    }

    item = &bg_itemlist[itemNum];

    /* Only the registered flag is cleared while the entry is rebuilt. */
    itemInfo->registered = 0;

    /* gitem_t.worldModel/iconModel and itemInfo_t.modelHandle/iconModelHandle are
     * consecutive two-element model slots (an array in the original); the shared
     * declarations name the two members separately. Empty names leave their handle slot untouched. */
    for (i = 0; i < 2; i++) {
        if ((&item->worldModel)[i] && *(&item->worldModel)[i]) {
            (&itemInfo->modelHandle)[i] = trap_R_RegisterModel((&item->worldModel)[i], i ? CG_ITEM_MODEL_CATEGORY_ICON : CG_ITEM_MODEL_CATEGORY_WORLD);
        }
    }

    itemInfo->iconShader = trap_R_RegisterShader(item->hudIcon, CG_ITEM_ICON_SHADER_PARAM);

    if (item->pickupSound) {
        itemInfo->pickupSound = trap_Com_SoundAliasString(item->pickupSound);
    }
    itemInfo->pickupSoundAlt = itemInfo->pickupSound;

    if (item->type == IT_WEAPON) {
        CG_RegisterWeapon(item->weapon);
    }

    itemInfo->registered = 1;
}
