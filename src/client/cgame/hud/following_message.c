// Source: uo_cgame_mp_x86.dll 0x3001bee0..0x3001bfd9

#include "../client_recovered.h"

/*
 * CG_DrawFollow (0x3001bee0) — Q3 CG_DrawFollow: while following
 * another client, draws the localized "following <name>" banner centered at
 * y 404 ("?" for a client without valid info). Returns whether it drew.
 * The two per-arm localize calls are tail-merged into retail's per-arm pushes.
 */

#define CG_FOLLOW_SCREEN_WIDTH 640
#define CG_FOLLOW_Y 404
#define CG_FOLLOW_SCALE (1.0f / 3)
#define CG_FOLLOW_FONT 0
#define CG_FOLLOW_STYLE 3

qboolean CG_DrawFollow(void)
{
    vec4_t color;
    const char *text;
    float x;

    color[0] = 1;
    color[1] = 1;
    color[2] = 1;
    color[3] = 1;
    if (!(cg.snap->ps.playerStateFlags & PSF_FOLLOWING)) {
        return qfalse;
    }

    /* 0x3001bf2b: one localize call per arm; MSVC merges the arms' tails,
     * so ESI is saved before the branch and both calls' pops share one
     * ADD ESP,0x14. */
    if (bgs.clientinfo[cg.snap->ps.psClientNum].infoValid) {
        text = trap_SE_LocalizeMessage(va("CGAME_FOLLOWING\x15: %s", bgs.clientinfo[cg.snap->ps.psClientNum].name),
                                       "spectator follow string");
    } else {
        text = trap_SE_LocalizeMessage(va("CGAME_FOLLOWING\x15: %s", "?"), "spectator follow string");
    }
    x = (CG_FOLLOW_SCREEN_WIDTH - trap_R_Text_Width(text, CG_FOLLOW_FONT, CG_FOLLOW_SCALE, 0)) * 0.5f;
    trap_R_Text_Paint(x, CG_FOLLOW_Y, CG_FOLLOW_FONT, CG_FOLLOW_SCALE, color, text, 0, 0, CG_FOLLOW_STYLE);
    return qtrue;
}

