#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

/*
 * CG_DrawRedScore (0x30031510) — owner draw CG_RED_SCORE (Q3 TA cg_newdraw.c
 * shape; same-module Mac symbol). Formats the red team score, or "-" while it
 * holds CG_SCORE_VALUE_UNSET, and paints it right-aligned at the rect's
 * bottom-right corner. Both trap wrappers are inlined; the 16-byte buffer
 * brings in the /GS cookie (units.mk).
 */
void CG_DrawRedScore(rectDef_t *rect, int32_t font, float scale, const vec4_t color, int32_t textStyle)
{
    int value;
    char num[16];

    if (cgs.scores1 == CG_SCORE_VALUE_UNSET) {
        Com_sprintf(num, sizeof(num), "-");
    } else {
        Com_sprintf(num, sizeof(num), "%i", cgs.scores1);
    }
    value = trap_R_Text_Width(num, font, scale, 0);
    trap_R_Text_Paint(rect->w + rect->x - value, rect->h + rect->y, font, scale, color, num, 0, 0, textStyle);
}
