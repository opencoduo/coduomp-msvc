#include "../client_recovered.h"
#include "../globals.h"

// Source: uo_cgame_mp_x86.dll 0x3001c8e0..0x3001c97d
//
// CG_DrawSides — draw the left and right vertical bars of a HUD rectangle
// border (Q3 cg_drawtools.c shape). The rectangle is rescaled in place by the
// inlined CG_AdjustFrom640 (0x3001c490): retail writes the scaled x, y and
// h back to their parameter slots and keeps the scaled width in ST0 across the
// first draw for `x + w - size`. Caller: CG_DrawRect (0x3001ca20).

void CG_DrawSides(float x, float y, float w, float h, float size)
{
    CG_AdjustFrom640(&x, &y, &w, &h);
    size *= cgs.screenXScale;
    trap_R_DrawStretchPic(x, y, size, h, 0, 0, 0, 0, cgs.media.whiteShader);
    trap_R_DrawStretchPic(x + w - size, y, size, h, 0, 0, 0, 0, cgs.media.whiteShader);
}
