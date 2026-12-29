// Source: uo_cgame_mp_x86.dll 0x3001e680..0x3001e7ea
//
// CG_Item — the item-entity arm of the cgame entity render dispatch (centity in
// EBX under LTCG; sibling of CG_General 0x3001e430, also a /GS unit). Reports a
// bad item index, lazily registers the item's visuals (CG_RegisterItemVisuals
// 0x30044ac0), reports a missing XModel ("No XModel loaded for item index %i
// (%s)"), refreshes the DObj anim tree and submits one RT_MODEL refEntity. A
// weapon item marks its axes non-normalized; retail calls AnglesToAxis in each
// arm of that test. Named CG_Item (same-module PPC symbol).

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"
#include <string.h>
#include "math/vector_macros.h"


enum {
    CG_ITEM_INDEX_LIMIT = 134   /* CMP itemIndex,0x86: valid indices [0,133] */
};

void CG_Item(centity_t *cent)
{
    refEntity_t ent;
    entityState_t *es;
    gitem_t *item;
    itemInfo_t *itemInfo;
    struct DObj_s *dobj;

    es = &cent->currentState;
    if (es->itemIndex >= CG_ITEM_INDEX_LIMIT)
        CG_Error("Bad item index %i on entity", es->itemIndex);

    if (es->eFlags & EF_NODRAW)
        return;

    item = &bg_itemlist[es->itemIndex];
    itemInfo = &cg_items[es->itemIndex];
    if (!itemInfo->registered) {
        CG_RegisterItemVisuals(es->itemIndex);
        return;
    }

    if (!itemInfo->modelHandle)
        CG_Error("No XModel loaded for item index %i (%s)", es->itemIndex, item->pickupName);

    CG_PreProcess_GetDObj(es->number, es->eType, itemInfo->modelHandle);

    dobj = trap_GetDObj(es->number);
    if (!dobj)
        return;

    memset(&ent, 0, sizeof(ent));
    if (item->type == IT_WEAPON) {
        AnglesToAxis(cent->lerpAngles, ent.axis);
        ent.nonNormalizedAxes = 1.0f;
    } else {
        AnglesToAxis(cent->lerpAngles, ent.axis);
    }
    VectorCopy(cent->lerpOrigin, ent.origin);
    VectorCopy(cent->lerpOrigin, ent.oldorigin);
    ent.dobj = dobj;
    ent.owner = cent;
    ent.reType = RT_MODEL;

    trap_R_AddRefEntityToScene(&ent);
}
