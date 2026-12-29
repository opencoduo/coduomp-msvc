#include "../client_recovered.h"
#include "../globals.h"

// Source: uo_cgame_mp_x86.dll 0x3001d160..0x3001d1ff
//
// CG_TileClear — clear the screen border around a reduced 3D view with the
// background tile (Q3 cg_drawtools.c shape). Caller: CG_DrawActive.

void CG_TileClear(void)
{
    int top, bottom, left, right;
    int w, h;

    w = cgs.glconfig.vidWidth;
    h = cgs.glconfig.vidHeight;

    if (cg.refdef.x == 0 && cg.refdef.y == 0 && cg.refdef.width == w && cg.refdef.height == h) {
        return; // full screen rendering
    }

    top = cg.refdef.y;
    bottom = top + cg.refdef.height - 1;
    left = cg.refdef.x;
    right = left + cg.refdef.width - 1;

    // clear above view screen
    CG_TileClearBox(cgs.media.backTileShader, 0, 0, w, top);

    // clear below view screen
    CG_TileClearBox(cgs.media.backTileShader, 0, bottom, w, h - bottom);

    // clear left of view screen
    CG_TileClearBox(cgs.media.backTileShader, 0, top, left, bottom - top + 1);

    // clear right of view screen
    CG_TileClearBox(cgs.media.backTileShader, right, top, w - right, bottom - top + 1);
}
