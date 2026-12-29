// Source: uo_cgame_mp_x86.dll 0x30017bc0..0x30017db3

#include "../client_recovered.h"
#include "../globals.h"

#include <stdint.h>
#include <string.h>

/*
 * CG_DrawField (0x30017bc0) — the DRAW counterpart of the width-measurement
 * helper CG_DrawFieldWidth (0x30017aa0, its immediate neighbor). Given a fixed
 * digit-count field `width`, an integer `value`, a screen position and a per-glyph
 * cell size, it clamps the value to what fits in `width` characters, formats it as
 * signed decimal ("%i"), and blits each character left-to-right as one bitmap glyph
 * from cgs.media.numberShaders[] via trap_R_DrawStretchPic (cgame trap 0x49 ==
 * CG_R_DRAWSTRETCHPIC). It returns the field's starting X pen position (after any
 * right/center-justify adjustment), matching the pen-advance return of the sibling.
 *
 * Behavior proven from the machine code:
 *   - width (ECX -> EBX): if width < 1, return 0 immediately (0x30017bdb JGE past the
 *     early XOR EAX,EAX / RET); if width > 5 it is clamped to 5 (0x30017bf1 CMP 5 /
 *     MOV 5). Width 5 skips the value clamp (the switch only handles widths 1..4).
 *   - value clamp switch on (width-1) via the jump table at 0x30017db4 (LEA ECX,[EBX-1];
 *     CMP ECX,3; JA default), the SAME per-digit-magnitude clamps as
 *     CG_DrawFieldWidth / CG_DrawPlayerHealth:
 *         width 1 -> [0, 9]      (max 9; negatives forced to 0 via SETL/DEC/AND)
 *         width 2 -> [-9, 99]    (0x63 / 0xfffffff7)
 *         width 3 -> [-99, 999]  (0x3e7 / 0xffffff9d)
 *         width 4 -> [-999, 9999](0x270f / 0xfffffc19)
 *         width 5 -> no clamp
 *   - Com_sprintf(text, 16, "%i", value) formats the clamped value (0x3004e820; dest in
 *     EDI, size 16 in ESI, "%i" and value pushed then caller-cleaned via ADD ESP,8).
 *   - strlen(text) computed inline (0x30017c84..0x30017c8e), capped at `width`
 *     (glyphs = min(strlen, width)).
 *   - Right/center-justify (0x30017c9e): when the `justify` flag arg is 0, the starting
 *     X pen is shifted left by (2 + glyphs*charWidth); a non-zero flag leaves it as-is
 *     (left-justify). The adjusted pen is what the function returns.
 *   - Per-character loop (0x30017cd0..0x30017d9a): for each formatted character, index
 *     cgs.media.numberShaders[] by digit value (MOVSX AL; SUB '0') or by 10 for '-'
 *     (CG_NUMBER_SHADER_MINUS), and — only when the draw-enable flag arg is non-zero
 *     (0x30017cef TEST/JZ) — issue trap_R_DrawStretchPic with the glyph's device-pixel
 *     rect: x = pen*screenXScale, y = y*screenYScale, w = charWidth*screenXScale,
 *     h = charHeight*screenYScale, full 0..1 texture coords. The pen always advances by
 *     charWidth (0x30017d8e ADD pen,charWidth), whether or not the glyph was drawn, and
 *     the loop stops on the NUL terminator or once the glyph budget (min(strlen,width))
 *     is exhausted.
 *
 * Register/stack ABI (proven from the body; no direct callers are visible because it is
 * dispatched through a HUD-element method table, like the width sibling):
 *   ECX   = width       (thiscall-style register argument, clamped 1..5)
 *   arg0  = x           ([ESP+0x44] on entry) — starting X pen; RETURNED (adjusted)
 *   arg1  = y           ([ESP+...]) — field Y
 *   arg2  = value       — the integer to draw
 *   arg3  = charWidth   ([ESP+0x4c] -> EBP) — per-glyph horizontal advance AND draw width
 *   arg4  = charHeight  — per-glyph draw height
 *   arg5  = drawGlyphs  — draw-enable flag: 0 lays out the pen without emitting any pic
 *   arg6  = justify     — 0 => right/center adjust (pen -= 2 + glyphs*charWidth); != 0 => left
 * Returns the (justify-adjusted) starting X pen in EAX. All coordinates are virtual
 * 640x480 units scaled to device pixels by cgs.screenXScale/cgs.screenYScale, exactly
 * as CG_DrawPlayerHealth and the other 2D draw paths do.
 *
 * Both exits carry the MSVC /GS canary boilerplate (MOV EAX,[__security_cookie] at
 * 0x30017bc3, __security_check_cookie 0x30061639 at both exits) — a compiler artifact
 * with no source-level meaning.
 *
 * This body
 * formats an integer and issues per-glyph 2D HUD stretch-pics against cgs.media.numberShaders[]
 * with screen-scale multiplies and the 0x49 draw trap. The same-module Mac symbol
 * bank identifies this exact bitmap numeric-field behavior as CG_DrawField. That
 * name also avoids colliding with the distinct CG_DrawHudElemString at 0x30029f70.
 */

/* "%i" (0x300769e0 in .rdata): signed-decimal format for the numeric field. */
#define STAT_MINUS 10 /* number shader index of the minus sign */

/* Quake 3 CG_DrawField: clamp, format, optional right-justify, then one
 * CG_DrawPic per digit (inlined with its UnresolvedFunction_3001c4c0 and PASSFLOAT trap).
 * Returns the starting x. Parameter order from the Mac CG_DrawField; LTCG still
 * passes width in ECX. */
int CG_DrawField(int x, int y, int width, int value, int charWidth, int charHeight, int drawGlyphs, int justify)
{
    char num[16], *ptr;
    int l;
    int frame;
    int startX;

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
    if (!justify) {
        x = x - 2 - l * charWidth;
    }
    startX = x;

    ptr = num;
    while (*ptr && l) {
        if (*ptr == '-') {
            frame = STAT_MINUS;
        } else {
            frame = *ptr - '0';
        }

        if (drawGlyphs) {
            CG_DrawPic(x, y, charWidth, charHeight, cgs.media.numberShaders[frame]);
        }
        x += charWidth;
        ptr++;
        l--;
    }

    return startX;
}
