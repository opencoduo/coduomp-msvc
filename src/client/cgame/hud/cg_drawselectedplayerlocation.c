#include "../client_recovered.h"
#include "../globals.h"

// Source: uo_cgame_mp_x86.dll 0x300311f0..0x3003127e
//
// CG_DrawSelectedPlayerLocation — owner draw CG_SELECTEDPLAYER_LOCATION (Q3 TA
// cg_newdraw.c shape): clamps cg_currentSelectedPlayer to the sorted team list
// (inlined CG_GetSelectedPlayer) and paints that client's translated location
// at the rect's bottom-left through the inlined trap_R_Text_Paint. The rect
// arrives in ESI under LTCG.

void CG_DrawSelectedPlayerLocation(rectDef_t *rect, int32_t font, float scale, const vec4_t color,
                                   int32_t textStyle)
{
    clientInfo_t *ci;

    ci = &bgs.clientinfo[cg_hudEmitClientTable[CG_GetSelectedPlayer()]];
    if (ci->infoValid) {
        const char *p = CG_GetTranslatedLocationString(ci->location);
        trap_R_Text_Paint(rect->x, rect->h + rect->y, font, scale, color, p, 0, 0, textStyle);
    }
}
