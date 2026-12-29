#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

/*
 * CG_DrawBlueScore (0x300315e0) — owner draw CG_BLUE_SCORE, the twin of
 * CG_DrawRedScore (0x30031510) for the blue team score (cgs.scores2).
 * Same-module Mac symbol. The 16-byte buffer brings in the /GS cookie (units.mk).
 */
void CG_DrawBlueScore(rectDef_t *rect, int32_t font, float scale, const vec4_t color, int32_t textStyle)
{
    int value;
    char num[16];

    if (cgs.scores2 == CG_SCORE_VALUE_UNSET) {
        Com_sprintf(num, sizeof(num), "-");
    } else {
        Com_sprintf(num, sizeof(num), "%i", cgs.scores2);
    }
    value = trap_R_Text_Width(num, font, scale, 0);
    trap_R_Text_Paint(rect->w + rect->x - value, rect->h + rect->y, font, scale, color, num, 0, 0, textStyle);
}
