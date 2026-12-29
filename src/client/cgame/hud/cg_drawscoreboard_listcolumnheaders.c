#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

/*
 * CG_DrawScoreboard_ListColumnHeaders (0x30036d60) — paints the translated
 * header of each cg_scoreboardColumns entry 10.5 below `y`, starting at x 129
 * and advancing by each column's share of `width`; measured columns are
 * right-aligned in their cell. Returns the y of the first row below the
 * headers. Same-module Mac symbol. `color` arrives in EBX under LTCG; both
 * trap wrappers are inlined.
 */

#define CG_SB_HEADER_X 129.0f
#define CG_SB_HEADER_Y_OFFSET 10.5f
#define CG_SB_HEADER_HEIGHT 14.0f
#define CG_SB_HEADER_SCALE 0.3f
#define CG_SB_HEADER_FONT 0
#define CG_SB_HEADER_TEXT_STYLE 3

float CG_DrawScoreboard_ListColumnHeaders(float y, float width, const vec4_t color)
{
    float x = CG_SB_HEADER_X;
    float ofs;
    const char *s;
    int i;

    for (i = 0; i < sizeof(cg_scoreboardColumns) / sizeof(cg_scoreboardColumns[0]); i++) {
        if (cg_scoreboardColumns[i].headerRef[0]) {
            s = CG_SafeTranslateString(cg_scoreboardColumns[i].headerRef);
            if (cg_scoreboardColumns[i].mode == CG_SB_COLUMN_MODE_MEASURED) {
                /* The cast keeps the FISUB of the inlined Text_Width result before the
                 * syscall's ADD ESP (0x30036dbc). */
                ofs = (float)(width * cg_scoreboardColumns[i].widthFraction)
                      - trap_R_Text_Width(s, CG_SB_HEADER_FONT, CG_SB_HEADER_SCALE, 0);
            } else {
                ofs = 0;
            }
            trap_R_Text_Paint(ofs + x, y + CG_SB_HEADER_Y_OFFSET, CG_SB_HEADER_FONT, CG_SB_HEADER_SCALE, color, s, 0, 0,
                              CG_SB_HEADER_TEXT_STYLE);
        }
        x += width * cg_scoreboardColumns[i].widthFraction;
    }
    return y + CG_SB_HEADER_HEIGHT;
}
