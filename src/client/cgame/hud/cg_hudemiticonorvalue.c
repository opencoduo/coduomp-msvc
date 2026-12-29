// Source: uo_cgame_mp_x86.dll 0x30030f10..0x3003101f
//
// CG_DrawSelectedPlayerHealth — owner draw CG_OD_ICON_OR_VALUE (Q3 TA cg_newdraw.c
// CG_DrawSelectedPlayerHealth shape): clamps cg_currentSelectedPlayer to the
// sorted team list (inlined CG_GetSelectedPlayer) and, for a valid client,
// draws the owner-draw shader over the rect or, without a shader, that
// client's health centered in the rect. The value buffer carries the /GS
// cookie (units.mk), whose EAX use leaves the shader to ECX under LTCG; the
// rect arrives in EBX.

#include "../client_recovered.h"
#include "../globals.h"

#include <stddef.h>

void CG_DrawSelectedPlayerHealth(qhandle_t shader, const rectDef_t *rect, int32_t font, float scale, const vec4_t color,
                           int32_t textStyle)
{
    clientInfo_t *ci;
    int value;
    char num[16];

    ci = &bgs.clientinfo[cg_hudEmitClientTable[CG_GetSelectedPlayer()]];
    if (ci->infoValid) {
        if (shader) {
            trap_R_SetColor(color);
            CG_DrawPic(rect->x, rect->y, rect->w, rect->h, shader);
            trap_R_SetColor(NULL);
        } else {
            Com_sprintf(num, sizeof(num), "%i", ci->health);
            value = trap_R_Text_Width(num, font, scale, 0);
            trap_R_Text_Paint(rect->x + (rect->w - value) / 2, rect->h + rect->y, font, scale, color, num, 0, 0,
                              textStyle);
        }
    }
}
