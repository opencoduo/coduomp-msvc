// Source: uo_cgame_mp_x86.dll 0x3001c550..0x3001c5c1

#include "../client_recovered.h"

/* The Mac CG_FillRotatedRect performs the corresponding physical-screen
 * scaling, color setup, rotated-quad draw, and color reset. Retail has no
 * incoming reference; LTCG passes color in EAX. */

void CG_FillRotatedRect(const vec4_t color, float x, float y,
                           float width, float height,
                           int32_t rotation, int32_t pivot)
{
    trap_R_SetColor(color);
    trap_R_DrawStretchPicGradient(cgs.screenXScale * x, cgs.screenYScale * y,
                                cgs.screenXScale * width, cgs.screenYScale * height,
                                0, 0, 0, 0, cgs.media.whiteShader, rotation, pivot);
    trap_R_SetColor(NULL);
}
