// Source: uo_cgame_mp_x86.dll 0x300378b0..0x30037b45
//
// CG_DrawScrollbar — draw the multiplayer scoreboard's vertical
// scrollbar down the right edge when the collected row list overflows the visible
// window. Drawn by CG_DrawScoreboard_ScoresList (0x30037b50) only when it decided a
// scrollbar column is needed. Four elements:
//   1. a dimmed "black" track bar (trap_R_DrawStretchPic) spanning the window,
//   2. a dimmer "white" proportional thumb (trap_R_DrawStretchPic) whose position
//      tracks cg.scoreboardScrollPos and whose height tracks the visible fraction,
//   3. an up-arrow + up-key glyph pair (CG_DrawPic) at the top, only when scrolled
//      down from the top (cg.scoreboardScrollPos > 0),
//   4. a down-arrow + down-key glyph pair (CG_DrawPic) at the bottom, only when more
//      rows remain below (visibleLineCount < lineCount).
// This draws the scoreboard scroll indicators — it
// registers "black"/"white" and the hudScoreboardScroll_* arrow/key shaders and
// stretch-draws them; it is not a UI text-field widget. The behavioral name
// CG_DrawScrollbar is the role already used by the caller's
// reconstruction and the client_recovered.h forward decl; exact CoD symbol unproven.
//
// ABI (proven from this function's own bytes and the sole caller at 0x30037d62):
//   - color  : ESI register arg, pointer to the {r,g,b,alpha} 2D draw color vec4.
//              r/g/b (color[0..2]) are copied verbatim into a local color; alpha
//              (color[3], read as [ESI+0xc]) is scaled per element. ESI is never
//              saved/restored => incoming register arg.
//   - topY   : first cdecl stack arg (the caller's ECX). Header-baseline Y where the
//              track top and the up glyphs sit.
//   - lineCount        : second cdecl stack arg (the caller's EDI). Total collected
//              line count; the caller cleans these two stack args (ADD ESP,8).
//   - visibleLineCount : EBX register arg (the caller's running line cursor). Never
//              saved/restored => incoming register arg. Drives thumb height and the
//              down-glyph visibility.
//   No return; bare RET after the frame teardown (ADD ESP,0x1c).
//
// COORDINATES: every draw is in virtual-640x480 space rescaled to the physical
// framebuffer by cgs.screenXScale (x/width) and cgs.screenYScale (y/height), the
// standard UnresolvedFunction_3001c4c0 rescale that trap_R_DrawStretchPic expects. CG_DrawPic
// (0x3001caa0) performs that same rescale internally, so the arrow/key glyphs pass
// their virtual coordinates directly. Every coordinate is single-precision x87 math
// forwarded to the variadic trap as a raw 32-bit word via CG_FloatBits.
//
// FLOAT constants (dumped exact via objdump -s -j .rdata):
//   0x3007bce0 = 0x3f800000 = 1.0f   0x3007bce4 = 0x40000000 = 2.0f
//   0x3007bce8 = 0x3f000000 = 0.5f   0x3007be58 = 0x3e800000 = 0.25f
//   0x3007bdc0 = 0x43d80000 = 432.0f (visible window height)
//   0x3007be08 = 0x41000000 = 8.0f   (track width)
//   0x3007bddc = 0x40c00000 = 6.0f   (thumb width)
//   0x3007c00c = 0x43fc8000 = 505.0f (track x)
//   0x3007c008 = 0x43fd0000 = 506.0f (thumb x)
//   0x3007bf10 = 0x41900000 = 18.0f  (up-key x offset from track)
//   immediates: 0x41800000 = 16.0f (glyph w/h), 0x44024000 = 521.0f (glyph x),
//               0x43cf8000 = 415.0f (down-arrow y), 0x43c68000 = 397.0f (down-key y).

#include "client/cgame/globals.h"
#include "client/cgame/client_recovered.h"

/* Visible scoreboard window height in virtual pixels (0x3007bdc0). */
#define CG_SB_SCROLL_WINDOW_HEIGHT 432.0f

/* Track (background bar) geometry. */
#define CG_SB_SCROLL_TRACK_X       505.0f  /* 0x3007c00c */
#define CG_SB_SCROLL_TRACK_WIDTH     8.0f  /* 0x3007be08 */
/* The track spans from topY to the window bottom, less a 1px top inset. */
#define CG_SB_SCROLL_TOP_INSET       1.0f  /* 0x3007bce0 */

/* Thumb (proportional handle) geometry. */
#define CG_SB_SCROLL_THUMB_X       506.0f  /* 0x3007c008 */
#define CG_SB_SCROLL_THUMB_WIDTH     6.0f  /* 0x3007bddc */
/* Thumb travel/height is measured in the track less this 2px end margin. */
#define CG_SB_SCROLL_THUMB_MARGIN    2.0f  /* 0x3007bce4 */

/* Alpha scale applied to the incoming color: dim for the track, dimmer for the
 * thumb, full for the arrow/key glyphs. */
#define CG_SB_SCROLL_TRACK_ALPHA   0.5f    /* 0x3007bce8 */
#define CG_SB_SCROLL_THUMB_ALPHA   0.25f   /* 0x3007be58 */

/* Arrow/key glyph geometry (fixed virtual pixels). */
#define CG_SB_SCROLL_GLYPH_X       521.0f  /* 0x44024000 */
#define CG_SB_SCROLL_GLYPH_SIZE     16.0f  /* 0x41800000 */
#define CG_SB_SCROLL_UPKEY_DY       18.0f  /* 0x3007bf10: up-key below up-arrow */
#define CG_SB_SCROLL_DOWNARROW_Y   415.0f  /* 0x43cf8000 */
#define CG_SB_SCROLL_DOWNKEY_Y     397.0f  /* 0x43c68000 */

/* sort/precache class passed to the register-shader trap for every element. */
enum { CG_SB_SCROLL_SHADER_SORT = 5 };

void CG_DrawScrollbar(const vec_t *color, float topY,
                                        int lineCount, int visibleLineCount)
{
    vec4_t drawColor;
    float h;
    float thumbY;
    float thumbH;
    float x;
    float y;
    float size;

    drawColor[0] = color[0];
    drawColor[1] = color[1];
    drawColor[2] = color[2];

    {
        qhandle_t black = trap_R_RegisterShaderNoMip(cg_blackMaterialName, CG_SB_SCROLL_SHADER_SORT);

        drawColor[3] = color[3] * CG_SB_SCROLL_TRACK_ALPHA;
        trap_R_SetColor(drawColor);
        h = CG_SB_SCROLL_WINDOW_HEIGHT - topY - CG_SB_SCROLL_TOP_INSET;
        CG_DrawPic(CG_SB_SCROLL_TRACK_X, topY, CG_SB_SCROLL_TRACK_WIDTH, h, black);
    }

    thumbY = topY + CG_SB_SCROLL_TOP_INSET;
    thumbH = h - CG_SB_SCROLL_THUMB_MARGIN;
    if (cg.scoreboardScrollPos && lineCount) {
        thumbY = (float)cg.scoreboardScrollPos / lineCount * thumbH + thumbY;
    }
    if (visibleLineCount - cg.scoreboardScrollPos > 1 && lineCount > 1) {
        thumbH = (float)(visibleLineCount - cg.scoreboardScrollPos) / lineCount * thumbH;
    }

    {
        qhandle_t white = trap_R_RegisterShaderNoMip(cg_whiteMaterialName, CG_SB_SCROLL_SHADER_SORT);

        drawColor[3] = color[3] * CG_SB_SCROLL_THUMB_ALPHA;
        trap_R_SetColor(drawColor);
        CG_DrawPic(CG_SB_SCROLL_THUMB_X, thumbY, CG_SB_SCROLL_THUMB_WIDTH, thumbH, white);
    }

    drawColor[3] = color[3];
    trap_R_SetColor(drawColor);

    /* Mac shape: no outer guard. The glyph x and size are locals, which LTCG
     * weighs before constant propagation: all four glyph CG_DrawPic sites stay
     * calls (retail 0x37a94..0x37b39), pushing immediates. */
    x = CG_SB_SCROLL_GLYPH_X;
    size = CG_SB_SCROLL_GLYPH_SIZE;
    if (cg.scoreboardScrollPos > 0) {
        CG_DrawPic(x, topY, size, size,
                   trap_R_RegisterShaderNoMip(cg_scoreboardScrollUpArrowMaterialName, CG_SB_SCROLL_SHADER_SORT));
        CG_DrawPic(x, topY + CG_SB_SCROLL_UPKEY_DY, size, size,
                   trap_R_RegisterShaderNoMip(cg_scoreboardScrollUpKeyMaterialName, CG_SB_SCROLL_SHADER_SORT));
    }

    if (visibleLineCount < lineCount) {
        y = CG_SB_SCROLL_DOWNARROW_Y;
        CG_DrawPic(x, y, size, size,
                   trap_R_RegisterShaderNoMip(cg_scoreboardScrollDownArrowMaterialName, CG_SB_SCROLL_SHADER_SORT));
        y -= CG_SB_SCROLL_UPKEY_DY;
        CG_DrawPic(x, y, size, size,
                   trap_R_RegisterShaderNoMip(cg_scoreboardScrollDownKeyMaterialName, CG_SB_SCROLL_SHADER_SORT));
    }
}
