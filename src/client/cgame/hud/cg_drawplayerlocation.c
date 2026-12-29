#include "../client_recovered.h"
#include "../globals.h"

// Source: uo_cgame_mp_x86.dll 0x30031280..0x300312fb
//
// CG_DrawPlayerLocation — owner draw CG_PLAYER_LOCATION (Q3 TA cg_newdraw.c
// shape): paints the local player's translated location string at the rect's
// bottom-left through the inlined trap_R_Text_Paint. The clientinfo validity
// test replaces Q3's pointer test. The rect arrives in ESI under LTCG;
// CG_GetTranslatedLocationString (0x300310b0) takes the location in EAX.

void CG_DrawPlayerLocation(rectDef_t *rect, int32_t font, float scale, const vec4_t color, int32_t textStyle)
{
    clientInfo_t *ci = &bgs.clientinfo[cg.snap->ps.psClientNum];

    if (ci->infoValid) {
        const char *p = CG_GetTranslatedLocationString(ci->location);
        trap_R_Text_Paint(rect->x, rect->h + rect->y, font, scale, color, p, 0, 0, textStyle);
    }
}
