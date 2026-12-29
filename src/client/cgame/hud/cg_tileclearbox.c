#include "../client_recovered.h"

// Source: uo_cgame_mp_x86.dll 0x3001d0d0..0x3001d15b
//
// CG_TileClearBox — draw one tiled background segment (Q3 cg_drawtools.c
// shape). Texture coordinates are pixel positions divided by the 64-texel tile
// size; retail multiplies by the float 1/64 at 0x3007befc. The shader handle
// arrives in EAX under LTCG; its sole caller is CG_TileClear (0x3001d160).

#define CG_TILE_SIZE 64.0f

void CG_TileClearBox(int32_t hShader, int32_t x, int32_t y, int32_t w, int32_t h)
{
    float s1, t1, s2, t2;

    s1 = x / CG_TILE_SIZE;
    t1 = y / CG_TILE_SIZE;
    s2 = (x + w) / CG_TILE_SIZE;
    t2 = (y + h) / CG_TILE_SIZE;
    trap_R_DrawStretchPic(x, y, w, h, s1, t1, s2, t2, hShader);
}
