// Source: uo_cgame_mp_x86.dll 0x30035680..0x3003570e
//
// CG_TouchItem - client-side predicted item pickup for one client entity.
//
// If item prediction is enabled, and the predicted player origin is inside the
// pickup box of this item entity, and the item was not already touched this
// frame, and BG_CanItemBeGrabbed allows the pickup, then hide the item locally
// (eFlags |= EF_NODRAW) and append an EV_ITEM_PICKUP predictable event carrying
// the item's modelindex to cg.predictedPlayerState, so the local player sees the
// pickup a frame before the server snapshot confirms it. This is the textbook
// Quake3/CoD CG_TouchItem: cg_predictItems.integer gate + BG_PlayerTouchesItem +
// miscTime dedup + BG_CanItemBeGrabbed + BG_AddPredictableEventToPlayerstate.
//
// REJECTED: this function copies no 3x3 matrix; it gates on
// globals, calls two BG item helpers, and mutates the predicted player state's
// event rings. Identification is proven by the call graph: callee 0x30005e00 is
// BG_CanItemBeGrabbed (its own "BG_CanItemBeGrabbed: index out of range" /
// "BG_CanItemBeGrabbed: IT_BAD" diagnostic strings), and callee 0x30005d70 is
// the item-pickup proximity test BG_PlayerTouchesItem (box x,y +/-36, z -88..+18
// against cg.predictedPlayerState). Event id 148 (0x94) stored into the 4-slot
// playerState event ring is EV_ITEM_PICKUP.
//
// ABI: the client entity is passed in EDI (register calling convention). ESI is
// caller-saved across the BG_PlayerTouchesItem call (PUSH/POP ESI); the single
// dword pushed before BG_CanItemBeGrabbed is caller-cleaned (ADD ESP,4). Plain
// RET, no stack args, no return value.

#include <stddef.h>
#include <stdint.h>

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"
#include "reference_static_assert.h"

// Offsets this function proves against the machine code (i386, 4-byte pointers):
REFERENCE_STATIC_ASSERT(cg_touchitem_37, offsetof(centity_t, currentState.eFlags) == 0x08); /* "currentState.eFlags at +0x08 (OR [EDI+0x8],0x80)" */
REFERENCE_STATIC_ASSERT(cg_touchitem_39, offsetof(centity_t, currentState.itemIndex) == 0x8c); /* "currentState.modelindex at +0x8c (MOV EAX,[EDI+0x8c])" */
REFERENCE_STATIC_ASSERT(cg_touchitem_41, offsetof(centity_t, currentState.clientNum) == 0x94); /* "currentState.otherEntityNum at +0x94" */
REFERENCE_STATIC_ASSERT(cg_touchitem_43, offsetof(centity_t, miscTime) == 0x1fc); /* "centity miscTime at +0x1fc (MOV [EDI+0x1fc],ECX)" */

void CG_TouchItem(centity_t *cent)
{
    if (!cg_predictItems.integer) {
        return;
    }
    if (!BG_PlayerTouchesItem(&cg.predictedPlayerState, &cent->currentState, cg.time)) {
        return;
    }

    /* Never pick an item up twice in one prediction. */
    if (cent->miscTime == cg.time) {
        return;
    }

    if (!BG_CanItemBeGrabbed(&cent->currentState, &cg.predictedPlayerState, 1)) {
        return;
    }

    /* Hide it locally until the snapshot confirms the pickup. */
    cent->currentState.eFlags |= EF_NODRAW;
    cent->miscTime = cg.time;

    /* Inlined: stores EV_ITEM_PICKUP and the low byte of the item index. */
    BG_AddPredictableEventToPlayerstate(EV_ITEM_PICKUP, cent->currentState.itemIndex, &cg.predictedPlayerState);
}
