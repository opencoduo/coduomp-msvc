#include "../client_recovered.h"
#include "../globals.h"

#include <stddef.h>
#include "reference_static_assert.h"

// Source: uo_cgame_mp_x86.dll 0x30029b00..0x30029b6d
//
// Assigned mechanical name `Q_SwayRand` is REJECTED. It was matched to this
// function only by byte size (win 0x6d == matched 0x6d), which the naming rules
// forbid; there is no RNG here (no seed state, no LCG/multiply-add, no masking).
// This function reads the client game clock cg.time, time-interpolates an integer
// endpoint pair, and returns a float in ST0 with a type-selected owner-relative
// post-adjustment. It is a UI/HUD coordinate value-node evaluator.
//
// This is the byte-for-byte parallel sibling of CG_HudElemX
// (0x30029a90). The two are identical except this one reads the per-component
// fields one slot higher (node +0x50/+0x8/+0x18 and owner +0xc, versus the
// sibling's +0x4c/+0x4/+0x14 and +0x8), which proves those node/owner fields are
// 2-element arrays indexed by component. The shared caller FUN_30029c00 invokes
// the run with EAX = the node (EBP) and ESI = the owning output object:
//   call 0x30029a90 -> FSTP [ESI]      => item->x   (sibling, component 0)
//   call 0x30029b00 -> FSTP [ESI+0x4]  => item->y  (THIS, component 1)
// So this evaluates component 1 into item->y.
//
// The canonical hudElem_t fields and HUDELEM_ALIGN_* enum live in the shared
// player-state declarations. The exact name CG_HudElemY is anchored by the same-module
// Mac traceback symbol order.
//
// ABI: compiler-internal register helper (no stack args, plain `RET`). EAX = node
// pointer, ESI = cgAlignedDrawItem pointer (leaf read of item->height only). Both are
// expressed as explicit pointer parameters; no calling-convention attribute is
// added because the syntax-only build target does not require one.

REFERENCE_STATIC_ASSERT(cg_hudelemy_35, offsetof(cgAlignedDrawItem, height) == 0x0c); /* "cgAlignedDrawItem.height at +0x0c" */

long double CG_HudElemY(const hudElem_t *node,
                        const cgAlignedDrawItem *item)
{
    int32_t duration;
    int32_t elapsed;
    long double y;

    /* 0x30029b03..0x30029b2f: integer endpoint lerp over the move window,
     * prev + (goal - prev) * elapsed * (1.0f / duration). */
    duration = node->moveTime;
    if (duration > 0 &&
        (elapsed = (int32_t)(cg.time - (uint32_t)node->moveStartTime)) < duration) {
        y = (node->y - node->moveFromY) * elapsed * (1.0f / duration) + node->moveFromY;
    } else {
        y = node->y;
    }

    /* 0x30029b48..0x30029b6c: owner-relative alignment. */
    switch (node->alignY) {
    case HUDELEM_ALIGN_START:
        return y;
    case HUDELEM_ALIGN_CENTER:
        return y - item->height * 0.5f;
    case HUDELEM_ALIGN_END:
        return y - item->height;
    default:
        return y;
    }
}
