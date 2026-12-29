// Source: uo_cgame_mp_x86.dll 0x30017aa0..0x30017ba6

#include "../client_recovered.h"
#include "../globals.h"

#include <stdint.h>
#include <string.h>

/*
 * CG_DrawFieldWidth (0x30017aa0) — compute the pixel width of a fixed-width
 * numeric HUD field. Given a field digit-count `width` and an integer `value`, it
 * clamps `value` to the largest magnitude that fits in `width` characters, formats
 * it as signed decimal ("%i"), counts the resulting characters (never more than
 * `width`), and returns count * charWidth — the total advance the field occupies.
 *
 * Behavior proven from the machine code:
 *   - width (ECX -> EBX): if width < 1, return 0 immediately (0x30017ab9 JGE past the
 *     early-out); if width > 5, it is clamped to 5 (0x30017acc CMP 5 / MOV 5). A width
 *     of 5 skips clamping entirely (the switch below only handles 1..4).
 *   - value clamp switch on (width-1) via jump table at 0x30017ba8 (LEA ECX,[EBX-1];
 *     CMP ECX,3; JA default):
 *         width 1 -> value clamped to [0, 9]     (max 9; negatives forced to 0 via
 *                                                  SETL/DEC/AND at 0x30017aef)
 *         width 2 -> value clamped to [-9, 99]    (0x63 / 0xfffffff7)
 *         width 3 -> value clamped to [-99, 999]  (0x3e7 / 0xffffff9d)
 *         width 4 -> value clamped to [-999, 9999](0x270f / 0xfffffc19)
 *         width 5 -> no clamp
 *     These are the same per-digit-magnitude clamps CG_DrawPlayerHealth (0x30031300) uses
 *     for its 3-glyph field.
 *   - Com_sprintf(buffer, 16, "%i", value) formats the clamped value (0x3004e820; dest
 *     in EDI, size 16 in ESI, "%i" and value pushed and caller-cleaned via ADD ESP,8).
 *   - strlen(buffer) is computed inline (0x30017b63..0x30017b6e) then capped at `width`
 *     (CMP EAX,EBX / MOV EAX,EBX): count = min(strlen, width).
 *   - width accumulation (0x30017b76..0x30017b93): while there is another non-NUL
 *     character AND count != 0, add charWidth to the accumulator; return the sum.
 *     charWidth is reloaded from its stack slot each iteration but is loop-invariant,
 *     so the result is (number of formatted chars, capped at width) * charWidth.
 *
 * Register/stack ABI (proven from the body; no direct callers are visible because it is
 * dispatched through a HUD-element method table):
 *   ECX      = width      (first arg, thiscall-style register argument)
 *   arg0     = value      ([ESP+0x20] on entry after the two callee-saved pushes)
 *   arg1     = charWidth  ([ESP+0x24]); the per-character horizontal advance
 * Returns the accumulated field width in EAX. Both exits carry the MSVC /GS canary
 * boilerplate (MOV EAX,[__security_cookie] at entry, __security_check_cookie 0x30061639
 * at exit) — a compiler artifact with no source-level meaning.
 *
 * It is a
 * numeric-field width measurement helper. The same-module Mac symbol
 * CG_HudElemStringWidth instead maps to the later 0x30029730 string measurer, so
 * this routine keeps the conservative role name CG_DrawFieldWidth. Its exact
 * original symbol remains unresolved.
 */

/* "%i" (0x300769e0 in .rdata): signed-decimal format for the numeric field. */
/* Quake 3 CG_DrawField's clamp and digit walk, measuring instead of drawing. */
int CG_DrawFieldWidth(int width, int value, int charWidth)
{
    char num[16], *ptr;
    int l;
    int x;

    x = 0;
    if (width < 1) {
        return 0;
    }

    // draw number string
    if (width > 5) {
        width = 5;
    }

    switch (width) {
    case 1:
        value = value > 9 ? 9 : value;
        value = value < 0 ? 0 : value;
        break;
    case 2:
        value = value > 99 ? 99 : value;
        value = value < -9 ? -9 : value;
        break;
    case 3:
        value = value > 999 ? 999 : value;
        value = value < -99 ? -99 : value;
        break;
    case 4:
        value = value > 9999 ? 9999 : value;
        value = value < -999 ? -999 : value;
        break;
    }

    Com_sprintf(num, sizeof(num), "%i", value);
    l = strlen(num);
    if (l > width) {
        l = width;
    }

    ptr = num;
    while (*ptr && l) {
        x += charWidth;
        ptr++;
        l--;
    }
    return x;
}
