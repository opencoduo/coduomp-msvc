#include "../client_recovered.h"
#include "../globals.h"

// Source: uo_cgame_mp_x86.dll 0x30031020..0x300310a9
//
// CG_DrawSelectedPlayerName — owner draw for CG_SELECTEDPLAYER_NAME and
// CG_VOICE_NAME (Q3 TA cg_newdraw.c shape): clamps cg_currentSelectedPlayer to
// the sorted team list (inlined CG_GetSelectedPlayer) and paints that client's
// name at the rect's bottom-left through the inlined trap_R_Text_Paint. The
// rect arrives in ECX under LTCG.

void CG_DrawSelectedPlayerName(rectDef_t *rect, int32_t font, float scale, const vec4_t color, int32_t textStyle)
{
    clientInfo_t *ci;

    ci = &bgs.clientinfo[cg_hudEmitClientTable[CG_GetSelectedPlayer()]];
    if (ci->infoValid) {
        trap_R_Text_Paint(rect->x, rect->h + rect->y, font, scale, color, ci->name, 0, 0, textStyle);
    }
}
