#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

/*
 * CG_GetKillerText (0x30031a60) and CG_DrawKiller (0x30031a90): Q3
 * cg_draw.c CG_GetKillerText / TA CG_DrawKiller (the same-module Mac names).
 * The owner draw inlines both CG_GetKillerText calls, the trap_R_Text_Width
 * and trap_R_Text_Paint wrappers; CG_OwnerDrawWidth (0x3002d590) inlines the
 * text too.
 */

const char *CG_GetKillerText(void)
{
    const char *s = "";

    if (cg.killerName[0]) {
        s = va("Fragged by %s", cg.killerName);
    }
    return s;
}

void CG_DrawKiller(rectDef_t *rect, int32_t font, float scale, const vec4_t color, int32_t textStyle)
{
    if (cg.killerName[0]) {
        float x = rect->x + rect->w / 2;

        trap_R_Text_Paint(x - trap_R_Text_Width(CG_GetKillerText(), font, scale, 0) / 2, rect->h + rect->y, font,
                          scale, color, CG_GetKillerText(), 0, 0, textStyle);
    }
}
