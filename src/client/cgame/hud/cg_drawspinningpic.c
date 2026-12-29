#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

/*
 * CG_DrawPlayerCompass (0x3002f910) — owner draw CG_OD_SPINNING_PIC. Scales the
 * rect about the compass anchor (-25, 345) by cg_hudCompassSize, slides it up
 * by (size - 1) * 160, advances the spin angle (CG_UpdateCompassOrientation,
 * 0x3001d3a0) and draws the shader rotated by it. The final
 * trap_R_SetColor(NULL) is a tail jump.
 */
void CG_DrawPlayerCompass(const rectDef_t *rect, qhandle_t hShader, const float *color)
{
    float x = (rect->x - -25.0f) * cg_hudCompassSize.value - 25.0f;
    float y = (rect->y - 345.0f) * cg_hudCompassSize.value + 345.0f
              - (cg_hudCompassSize.value - 1.0f) * 160.0f;
    float w = cg_hudCompassSize.value * rect->w;
    float h = cg_hudCompassSize.value * rect->h;

    CG_UpdateCompassOrientation();
    trap_R_SetColor(color);
    CG_DrawRotatedPic(x, y, w, h, cg.hudSpinAngle, hShader);
    trap_R_SetColor(NULL);
}
