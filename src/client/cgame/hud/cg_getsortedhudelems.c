// Source: uo_cgame_mp_x86.dll 0x3002a440..0x3002a498
//
// CG_GetSortedHudElems — collect the active HUD elements from the local player's
// two embedded playerState hud arrays and return them, sorted for drawing.
// Size
// matching is forbidden and the machine code proves a different function
// entirely: this reads no weapon/BG state, takes no weapon index, and returns a
// count of gathered HUD-element pointers, not a per-weapon value. The name
// CG_GetSortedHudElems is proven by behavior + call graph:
//   - it walks the two hud arrays embedded in the local playerState (reached via
//     cg.snap + 0x0c = ps base, then ps+0x7f8 and ps+0x267c);
//   - it gathers the ACTIVE entries (type != 0) into the caller's list and qsorts
//     them by the float sort key at hudElem_t+0x6c (comparator at 0x3002a400);
//   - its only caller, CG_DrawHudElems (0x3002a4a0), then calls CG_DrawSingleHudElem
//     (0x3002a310) on each returned element in sorted order;
// and corroborated by the same-module PPC cgame_mp.dll bank, which names the
// sibling pair CG_DrawHudElems / CG_GetSortedHudElems.
//
// ABI (proven from the call site, 0x3002a4a0): the output list pointer arrives in
// EDX (register argument, `hudElem_t **sortedList`); the count is returned in EAX
// (plain `RET`, no stack cleanup). ESI/EDI are callee-saved (PUSH/POP). The list
// slots hold POINTERS to the hud elements (the qsort element size is 4).

#include "client/cgame/globals.h"          /* cg.snap, snapshot_t, hudElem_t, HUD count */
#include "client/cgame/client_recovered.h"
#include "reference_client_crt.h"

#include <stdint.h>

/*
 * The qsort comparator compare_hudelems (0x3002a400) is reconstructed in its own
 * artifact (src/client/cgame/hud/hudelemsortcompare.c) and declared in globals.h.
 * It compares two hud elements by their float sortKey (hudElem_t+0x6c) ascending.
 */

/*
 * Gather the active HUD elements into sortedList and sort them by sortKey.
 * Returns the number of elements gathered (0..2*PLAYERSTATE_HUD_ELEM_COUNT).
 *
 * The output list pointer is the EDX register argument at the call site.
 */
int CG_GetSortedHudElems(hudElem_t **sortedList)
{
    playerState_t *ps;
    int count;
    int i;

    /* MOV EDI,[cg.snap]; ADD EDI,0xc: the playerState pointer is formed first. */
    ps = &cg.snap->ps;
    count = 0;

    /* Archival elements (ps+0x267c) first, then current elements (ps+0x7f8);
     * each array stops at its first inactive (type 0) entry. */
    for (i = 0; i < PLAYERSTATE_HUD_ELEM_COUNT && ps->hudArchival[i].type != 0; i++) {
        sortedList[count++] = &ps->hudArchival[i];
    }
    for (i = 0; i < PLAYERSTATE_HUD_ELEM_COUNT && ps->hudCurrent[i].type != 0; i++) {
        sortedList[count++] = &ps->hudCurrent[i];
    }

    qsort(sortedList, count, sizeof(sortedList[0]), compare_hudelems);

    return count;
}
