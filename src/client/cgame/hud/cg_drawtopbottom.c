#include "../client_recovered.h"
#include "../globals.h"

// Source: uo_cgame_mp_x86.dll 0x3001c980..0x3001ca1d
//
// CG_DrawTopBottom — draw the top and bottom horizontal bars of a HUD
// rectangle border (Q3 cg_drawtools.c shape). The rectangle is rescaled in
// place by the inlined CG_AdjustFrom640 (0x3001c490); retail keeps the
// scaled height in ST0 across the first draw for `y + h - size`. Caller:
// CG_DrawRect (0x3001ca20).

void CG_DrawTopBottom(float x, float y, float w, float h, float size)
{
    CG_AdjustFrom640(&x, &y, &w, &h);
    size *= cgs.screenYScale;
    trap_R_DrawStretchPic(x, y, w, size, 0, 0, 0, 0, cgs.media.whiteShader);
    trap_R_DrawStretchPic(x, y + h - size, w, size, 0, 0, 0, 0, cgs.media.whiteShader);
}
