// Source: uo_cgame_mp_x86.dll 0x3005a0f0..0x3005a194;
//         uo_ui_mp_x86.dll    0x4001bc60..0x4001bd04 (exact after rebasing).
//
// ParseColorRange — the shared body behind the menu-item `addColorRange` and
// `addColorRangeRel` keyword handlers (Q3/CoD ui_shared.c). Appends one
// colorRangeDef_t (a value band low..high mapped to an RGBA color) to the item's
// colorRanges[] table.
// That
// name already belongs to the reconstructed 0x30051520 (functions/
// FUN_30051520), which does a case-insensitive item-name search — this
// function does no such thing. Its real identity is proven by:
//   - the diagnostic string it prints, "both addColorRange and addColorRangeRel -
//     set within same itemdef" (0x3007b478), which is verbatim the ui_shared.c
//     ParseColorRange conflict message;
//   - its two tiny wrappers immediately following it: 0x3005a1a0 calls it with
//     type=1 (addColorRangeRel) and 0x3005a1c0 with type=0 (addColorRange), each
//     forwarding (item, handle) — matching the PPC bank's ItemParse_addColorRange /
//     ItemParse_addColorRangeRel and their shared ParseColorRange helper;
//   - it parses two floats + an RGBA color into a 0x1c-byte record and appends it
//     to item->colorRanges[item->numColors++], capped at MAX_COLOR_RANGES.
//
// Register/stack ABI (i386, compiler-chosen; recorded, expressed as ordinary C):
//   - parse handle arrives in ECX  (moved to EDI, 0x3005a0f9);
//   - `type` discriminant arrives in EAX (0 = addColorRange, 1 = addColorRangeRel);
//   - `item` is the sole stack argument, read at [ESP+0x24] after SUB ESP,0x1c
//     (0x3005a0f4);
//   - returns the qboolean in EAX; RET (no imm) — the single stack arg is
//     caller-cleaned (the wrappers do ADD ESP,4).
//
// Both PC_Float_Parse (0x30050270) and PC_Color_Parse (0x300503a0) write their
// results into stack locals; on success the local low/high/color are laid out
// contiguously as one colorRangeDef_t and REP MOVSD-copied (7 dwords) into the
// item's table slot (0x3005a166..0x3005a176). The +0x10 gap dword of the record is
// not written by this path and is copied through as-is (see colorRangeDef_t).

#include "ui_parse.h"

#include <string.h>

qboolean ParseColorRange(int handle, int type, itemDef_t *item)
{
    colorRangeDef_t color;

    if (item->numColors && type != item->colorRangeType) {
        PC_SourceError(handle, "both addColorRange and addColorRangeRel - set within same itemdef\n");
        return qfalse;
    }

    item->colorRangeType = type;

    /* The record's +0x10 lane is copied through uninitialized (no store at
     * 0x3005a157..0x3005a176). */
    if (PC_Float_Parse(handle, &color.low) &&
        PC_Float_Parse(handle, &color.high) &&
        PC_Color_Parse(handle, color.color)) {
        if (item->numColors < MAX_COLOR_RANGES) {
            memcpy(&item->colorRanges[item->numColors], &color, sizeof(color));
            item->numColors++;
        }
        return qtrue;
    }
    return qfalse;
}
