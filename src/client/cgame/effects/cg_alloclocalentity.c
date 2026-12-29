// Source: uo_cgame_mp_x86.dll 0x3002aa70..0x3002aaf5
//
// CG_AllocLocalEntity — allocate a transient cgame local entity.
// The function is proven to be the cgame local-entity allocator:
//   - it pops a node off the cg_freeLocalEntities free list [0x30537d80],
//   - memset()s it to zero (rep stosd, 0x3b=59 dwords = 236 = sizeof(localEntity_t)),
//   - links it at the head of the cg_activeLocalEntities [0x30537da0] active list,
//   - when the free list is empty it recycles the oldest active entity by inlining
//     CG_FreeLocalEntity, which raises the CG_ERROR string
//     "CG_FreeLocalEntity: not active" (global_30077908) via CG_Error
//     (0x3002b300) when that entity's ->prev link is null.
// This is the canonical Quake3/CoD CG_AllocLocalEntity; the sibling initializer at
// 0x3002a9e0 (CG_InitLocalEntities) proves the list/free-list layout and the
// 236-byte entity size, matching this function's rep-stosd count.
//
// ABI: __cdecl-ish, no arguments, returns the new localEntity_t * in EAX (RET, no
// stack cleanup). ESI/EDI saved/restored by the prologue/epilogue.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <string.h>

/* Defined in recovered_medium_leaves.c (retail 0x3002aa30). */

/* Q3/ET cg_localents.c shape. */
localEntity_t *CG_AllocLocalEntity(void)
{
    localEntity_t *le;

    if (!cg_freeLocalEntities) {
        // no free entities, so free the one at the end of the chain
        // remove the oldest active entity
        CG_FreeLocalEntity(cg_activeLocalEntities.prev);
    }

    cg_numLocalEntities++;

    le = cg_freeLocalEntities;
    cg_freeLocalEntities = cg_freeLocalEntities->next;

    memset(le, 0, sizeof(*le));

    le->next = cg_activeLocalEntities.next;
    le->prev = &cg_activeLocalEntities;
    cg_activeLocalEntities.next->prev = le;
    cg_activeLocalEntities.next = le;
    return le;
}
