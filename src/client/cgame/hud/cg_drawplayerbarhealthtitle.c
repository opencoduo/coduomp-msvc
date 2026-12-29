#include "../client_recovered.h"

// Source: uo_cgame_mp_x86.dll 0x3002fca0..0x3002fd00
//
// CG_DrawPlayerBarHealthTitle — owner draw CG_PLAYER_BAR_HEALTH_TITLE: paints
// the translated "CGAME_HEALTH" label at the rect origin through the inlined
// trap_R_Text_Paint. The rect arrives in ESI under LTCG.

void CG_DrawPlayerBarHealthTitle(rectDef_t *rect, int32_t font, float scale, const vec4_t color, int32_t textStyle)
{
    trap_R_Text_Paint(rect->x, rect->y, font, scale, color, CG_SafeTranslateString("CGAME_HEALTH"),
                      0, 0, textStyle);
}
