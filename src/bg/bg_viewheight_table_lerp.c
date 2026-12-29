// Source: uo_cgame_mp_x86.dll 0x3000a8e0..0x3000a96d
//
// PM_ViewHeightTableLerp - linear interpolation over a pmLerpEntry_t table keyed
// by an integer. The Windows game body at 0x2000a6a0 is instruction-identical
// to this cgame body apart from relocations. Both Mac modules and the Linux ELF
// retain PM_ViewHeightTableLerp, resolving the earlier PM_TableLerp recovery
// spelling.
//
// Custom register ABI proven at every call site in FUN_3000aa70:
//   EAX = key (search key), EDI = table, EBX = out (float *).
// The interpolated float range value is returned in ST0 (FLD/FADD chain); the
// second interpolated value is stored through EBX. The function issues a bare
// RET (no callee stack cleanup of arguments; the two SUB ESP,8 / ADD ESP,8
// dwords are its own scratch locals), so the register inputs are modeled here as
// ordinary C parameters.

#include "bg_pmove.h"

float PM_ViewHeightTableLerp(int32_t percent, const pmLerpEntry_t *table, float *out)
{
    // TEST ESI,ESI / JZ 0x3000a907: percent == 0 returns table[0] verbatim.
    // The scan starts at table[1] and stops at the first entry whose percent is
    //   - equal to the lookup percentage (JZ, exact match),
    //   - greater than the lookup percentage (JG, bracketing -> interpolate), or
    //   - the -1 terminator (CMP ECX,-1 / JNZ loop) -> falls through to the
    //     same table[0]-verbatim path as percent == 0.
    if (percent != 0) {
        int32_t i = 1;                    // EDX, index into table
        const pmLerpEntry_t *cur = &table[i]; // EAX points at the entry; ECX loads its percent.

        do {
            // CMP ECX,ESI ; JZ 0x3000a914
            if (cur->percent == percent) {
                // Exact match: return table[i] verbatim.
                *out = (float)cur->originAdjust; // FILD [EAX+8] ; FSTP [EBX]
                return cur->height; // FLD  [EAX+4]
            }
            // JG 0x3000a921: table[i].percent > percent -> interpolate.
            if (cur->percent > percent) {
            float interpolatedHeight;

                const pmLerpEntry_t *prev = &table[i - 1]; // EDI + i*12 - 12

                // t = (percent - prev.percent) / (cur.percent - prev.percent)
                // Both subtractions are 32-bit wrapping SUBs whose result is then
                // read back by FILD as a signed 32-bit integer.
                int32_t num = percent - prev->percent;
                int32_t den = cur->percent - prev->percent;
                /* FILD num; FIDIV den leaves t live in x87 for both interpolations. */
                float t = (float)num / den;

                // originAdjust (int) diff, interpolated in float, stored through *out.
                int32_t db = cur->originAdjust - prev->originAdjust;
                // FILD db (bare) ; FMUL t ; FIADD prev.originAdjust (integer add) ; FSTP [EBX]
                float interpolatedOrigin = db * t;
                interpolatedOrigin += prev->originAdjust;
                *out = (float)interpolatedOrigin;

                // height (float) diff, interpolated, returned in ST0.
                // FLD cur.height ; FSUB prev.height ; FMULP by t ; FADD prev.height
                interpolatedHeight = cur->height - prev->height;
                interpolatedHeight *= t;
                interpolatedHeight += prev->height;
                return interpolatedHeight;
            }
            // MOV ECX,[EAX+0xc] ; ADD EAX,0xc ; INC EDX : advance to next entry.
            // CMP ECX,-1 ; JNZ: keep scanning until the terminator percentage.
            ++i;
            cur = &table[i];
        } while (cur->percent != PM_LERP_TABLE_END);
    }

    // 0x3000a907: percent == 0, or the scan reached the -1 terminator without
    // finding percent <= entry -> return table[0] verbatim.
    *out = (float)table[0].originAdjust; // FILD [EDI+8] ; FSTP [EBX]
    return table[0].height; // FLD  [EDI+4]
}
