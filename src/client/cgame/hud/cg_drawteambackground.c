#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

/*
 * CG_DrawTeamBackground (0x30017dd0) — Q3 cg_drawtools.c shape: a red (axis)
 * or blue (allies) bar at the caller's alpha through the inlined CG_DrawPic
 * (0x3001caa0); other teams draw nothing. The team arrives in EAX under LTCG.
 */
void CG_DrawTeamBackground(int32_t team, float x, float y, float width, float height, float alpha)
{
    vec4_t hcolor;

    hcolor[3] = alpha;
    if (team == TEAM_AXIS) {
        hcolor[0] = 1;
        hcolor[1] = 0;
        hcolor[2] = 0;
    } else if (team == TEAM_ALLIES) {
        hcolor[0] = 0;
        hcolor[1] = 0;
        hcolor[2] = 1;
    } else {
        return;
    }
    trap_R_SetColor(hcolor);
    CG_DrawPic(x, y, width, height, cgs.media.hudColorBar);
    trap_R_SetColor(NULL);
}
