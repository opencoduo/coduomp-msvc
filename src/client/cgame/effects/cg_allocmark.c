// Source: uo_cgame_mp_x86.dll 0x3002e490..0x3002e51c
//
// CG_AllocMark — allocate a mark poly (transient decal) from the cgame mark
// pool. Pops a node off the free list cg_freeMarkPolys; if that list is empty,
// reclaims the run of oldest active marks that share the current oldest mark's
// markTime, pushing each back onto the free list, then pops. Zeroes the node and
// appends it at the newest (nextMark) end of the cg_activeMarkPolys circular
// doubly-linked list, then returns it.
//
// The
// globals it drives are the mark-poly free list (0x303b5d20 = cg_freeMarkPolys),
// the mark-poly pool (0x303b5d40 = cg_markPolys), and the active-list sentinel
// (0x30412d40 = cg_activeMarkPolys, with its nextMark link at 0x30412d44), all
// set up by CG_InitMarkPolys (0x3002e400) and consumed by CG_ImpactMark
// (0x3002e520, the caller that fills the returned node) and CG_AddMarks
// (0x3002e8c0). The "CG_FreeLocalEntity: not active" string handed to
// CG_Error on the reclaim path is a copy-pasted list-integrity assert
// shared with the local-entity free routine (a different pool) and does not name
// this allocator.
//
// ABI: no arguments, returns the node in EAX (RET, caller-cleaned / cdecl).

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <string.h>

/* Defined with the mark pool in math_pool_helpers.c (retail 0x3002e450). */

/* Q3 cg_marks.c shape: free the whole oldest same-time group, then pop. */
markPoly_t *CG_AllocMark(void)
{
    markPoly_t *le;
    int32_t time;

    if (!cg_freeMarkPolys) {
        // no free entities, so free the one at the end of the chain
        // remove the oldest active entity
        time = cg_activeMarkPolys.prevMark->markTime;
        while (cg_activeMarkPolys.prevMark && time == cg_activeMarkPolys.prevMark->markTime) {
            CG_FreeMarkPoly(cg_activeMarkPolys.prevMark);
        }
    }

    le = cg_freeMarkPolys;
    cg_freeMarkPolys = cg_freeMarkPolys->nextMark;

    memset(le, 0, sizeof(*le));

    // link into the active list
    le->nextMark = cg_activeMarkPolys.nextMark;
    le->prevMark = &cg_activeMarkPolys;
    cg_activeMarkPolys.nextMark->prevMark = le;
    cg_activeMarkPolys.nextMark = le;
    return le;
}
