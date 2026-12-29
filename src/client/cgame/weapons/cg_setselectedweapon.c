#include "../client_recovered.h"
#include "../globals.h"

// Source: uo_cgame_mp_x86.dll 0x30022660..0x300226b9
//
// Role: CG_ItemPickup — commit an auto/initial weapon selection. Given a
// weapon index (in EAX), it latches the index and three cg.time snapshots, then
// — only when the index names a real weapon row of the HUD ammo-item table AND no
// weapon is currently selected — writes the "cg_weaponSelect" cvar to the weapon
// that row belongs to, via trap_Cvar_Set("cg_weaponSelect", va("%i", weapon)).
//
// Single caller (0x30022da1, in the spawn/HUD-event path): it loads the weapon
// index from [self+0xa4] into EBX, then `MOV EAX,EBX` before the plain CALL, so
// the argument arrives in EAX with no stack args and the callee ends in a plain
// RET. Expressed here as one `int32_t weaponIndex` parameter.
//
// The mechanical globals it first-touches
// (0x3048ae38/3c/40/44) carry that same wrong owner=vectordistance2d label. The
// behavior (latch a weapon index + time, gate on a valid weapon row and "nothing
// selected", set cg_weaponSelect) is a weapon-select commit; named
// CG_ItemPickup by proven role. Distinct from CG_FinishWeaponChange
// (0x30047390), which sets the same cvar unconditionally from the requested index
// (no ammo-item/kind gate and no "cg_weaponSelect_vmCvar.integer==0" guard) and also asserts
// cl_run. The id-to-name binding rests on behavior/call-graph, not a symbol table.
//
// bg_itemlist[i] is a gitem_t (0x30 bytes): +0x20 type (itemType_t), +0x24
// weapon (the weapon index the row belongs to). The mechanical exporter
// split those two fields out as the bogus "vectordistance2d" globals 0x300827c0/
// 0x300827c4; they are element-0-relative field accesses into this one array.
void CG_ItemPickup(int32_t weaponIndex)
{
    int32_t weapon;

    /* 0x30022660: cg.time is read once into ECX for the three stamps below. */
    cg.lastRequestedWeapon = weaponIndex;
    cg.weaponSelectTimeA = cg.time;
    cg.weaponSelectTimeB = cg.time;

    /* 0x30022671 CMP [index*0x30+0x300827c0],IT_WEAPON indexes bg_itemlist
     * directly (no item pointer is formed). */
    if (bg_itemlist[weaponIndex].type != IT_WEAPON) {
        return;
    }
    /* 0x3002268e: the row's weapon is read before the cg_weaponSelect test
     * branches. */
    weapon = bg_itemlist[weaponIndex].weapon;
    if (cg_weaponSelect.integer != 0) {
        return;
    }

    cg.weaponSelectTime = cg.time;
    trap_Cvar_Set("cg_weaponSelect", va("%i", weapon));
}
