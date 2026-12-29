#include "../client_recovered.h"
#include "../globals.h"

#include <stddef.h>
#include "reference_static_assert.h"

// Source: uo_cgame_mp_x86.dll 0x30029a90..0x30029afd
//
// Assigned mechanical name `AxisClear` is REJECTED. AxisClear is
// `void AxisClear(vec3_t axis[3])` (a 3x3 matrix zero-then-identity fill, no x87
// arithmetic, no time read) and was matched to this function only by byte size
// (win 0x6d == matched 0x6d), which the naming rules forbid. This function reads
// the client game clock cg.time, time-interpolates an integer endpoint pair, and
// returns a float in ST0 with a type-selected post-adjustment. It is a UI/HUD
// value-node coordinate evaluator, not a matrix helper.
//
// Behavior + call graph. The single caller (FUN_30029c00 at 0x30029dca) invokes
// a run of near-identical sibling evaluators with EAX = the value node (EBP) and
// ESI = the owning output object, storing each float result into a different
// owner slot:
//   call 0x30029a30 -> item->height   (+0x0c)   (the value-node dispatcher)
//   call 0x30029a90 -> item->x    (+0x00)   (THIS function)
//   call 0x30029b00 -> item->y   (+0x04)   (sibling, byte-for-byte parallel)
// So this evaluates one component (stored at item+0x00) of the object the caller
// is building; the sibling FUN_30029b00 is identical except it reads the
// node's +0x50/+0x8/+0x18 track and subtracts item+0xc. Together they form a
// small set of parallel per-component animated-value evaluators.
//
// Relation to the value-node lerp pair at 0x30029920 (CG_HudElemShaderWidth) and
// 0x30029980 (CG_HudElemShaderHeight): same subsystem and same reciprocal-multiply
// lerp idiom, but a DIFFERENT node shape. Those read integer tracks at
// +0x30/+0x34/+0x3c/+0x40 with the window at +0x44/+0x48 and substitute
// owner->defaultValue when a track integer is 0; THIS node reads integer
// endpoints at +0x4c/+0x4 with the window at +0x54/+0x58, does NO zero
// substitution, and then applies a type-selected owner-relative adjustment keyed
// on node->alignX (+0x14). The exact name CG_HudElemX is anchored by the
// same-module Mac traceback symbol order.
//
// ABI: compiler-internal register helper (no stack args, `RET` with no
// immediate). EAX = node pointer, ESI = cgAlignedDrawItem pointer (leaf read of
// item->width only). Both are expressed as explicit pointer parameters; no
// calling-convention attribute is added because the syntax-only build target
// does not require one.
//
// CG_GetHudElemInfo proves the concrete owner identity: ESI is the
// cgAlignedDrawItem whose +0x08 field is width and whose +0x00 field receives
// this result. The HUDELEM_ALIGN_* enum is shared in player_state_types.h.

REFERENCE_STATIC_ASSERT(cg_hudelemx_49, offsetof(cgAlignedDrawItem, width) == 0x08); /* "cgAlignedDrawItem.width at +0x08" */

long double CG_HudElemX(const hudElem_t *node,
                        const cgAlignedDrawItem *item)
{
    int32_t duration;
    int32_t elapsed;
    long double x;

    /* 0x30029a93..0x30029abf: integer endpoint lerp over the move window,
     * prev + (goal - prev) * elapsed * (1.0f / duration). */
    duration = node->moveTime;
    if (duration > 0 &&
        (elapsed = (int32_t)(cg.time - (uint32_t)node->moveStartTime)) < duration) {
        x = (node->x - node->moveFromX) * elapsed * (1.0f / duration) + node->moveFromX;
    } else {
        x = node->x;
    }

    /* 0x30029ad8..0x30029afc: owner-relative alignment. */
    switch (node->alignX) {
    case HUDELEM_ALIGN_START:
        return x;
    case HUDELEM_ALIGN_CENTER:
        return x - item->width * 0.5f;
    case HUDELEM_ALIGN_END:
        return x - item->width;
    default:
        return x;
    }
}
