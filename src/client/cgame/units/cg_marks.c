/* Retail cgame cg_marks translation unit: the module units in retail address order. */
#include "client/cgame/globals.h"
#include "client/cgame/client_recovered.h"
/* Mark-poly (decal) pool. The mechanical owner=quatinverse labels on these five
 * addresses were wrong (the first-touching function is the pool initializer
 * CG_InitMarkPolys, 0x3002e400, not "QuatInverse"). Repaired in place to the real
 * mark-poly free-list head, pool array, and active-list sentinel proven by
 * CG_InitMarkPolys and CG_AllocMark (0x3002e490). Zero-initialized in C; the
 * runtime pointers/links are set up by CG_InitMarkPolys.
 *
 * cg_freeMarkPolys @ 0x303b5d20: head of the markPoly_t free list (->nextMark). */
struct markPoly_s *cg_freeMarkPolys;
/* cg_markPolys @ 0x303b5d40: the mark-poly pool array (MAX_MARK_POLYS nodes).
 * 0x303b5eb4 (== &cg_markPolys[1], the exporter's separate g_data_..._303b5eb4)
 * is only the init free-list threading cursor and is subsumed by this array. */
struct markPoly_s cg_markPolys[MAX_MARK_POLYS];
/* cg_activeMarkPolys @ 0x30412d40: sentinel of the circular doubly-linked active
 * list. prevMark at +0x0 (0x30412d40) and nextMark at +0x4 (0x30412d44) — the
 * two mechanical dwords the exporter split out — are its head/tail links. */
struct markPoly_s cg_activeMarkPolys;
#include "client/cgame/effects/cg_initmarkpolys.c"
#include "client/cgame/ui/cg_freemarkpoly.c"
#include "client/cgame/effects/cg_allocmark.c"
#pragma optimize("p", on)
#include "client/cgame/effects/cg_impactmark.c"
#pragma optimize("", on)
#include "client/cgame/effects/cg_addmarks.c"
