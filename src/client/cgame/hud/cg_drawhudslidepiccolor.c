#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

/*
 * CG_DrawPlayerCompassBack (0x300302d0) — owner draw CG_OD_SLIDE_PIC. The
 * CG_DrawPlayerCompass (0x3002f910) compass transform without rotation: the
 * scaled rect goes through the inlined CG_AdjustFrom640 (0x3001c490)
 * straight to trap_R_DrawStretchPic. The final trap_R_SetColor(NULL) is a
 * tail jump.
 */
void CG_DrawPlayerCompassBack(const rectDef_t *rect, qhandle_t hShader, const float *color)
{
    float x = (rect->x - -25.0f) * cg_hudCompassSize.value - 25.0f;
    float y = (rect->y - 345.0f) * cg_hudCompassSize.value + 345.0f
              - (cg_hudCompassSize.value - 1.0f) * 160.0f;
    float w = cg_hudCompassSize.value * rect->w;
    float h = cg_hudCompassSize.value * rect->h;

    CG_AdjustFrom640(&x, &y, &w, &h);
    trap_R_SetColor(color);
    trap_R_DrawStretchPic(x, y, w, h, 0, 0, 1, 1, hShader);
    trap_R_SetColor(NULL);
}
