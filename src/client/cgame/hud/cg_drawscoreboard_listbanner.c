// Source: uo_cgame_mp_x86.dll 0x300361d0..0x300368f9

#include "../client_recovered.h"
#include "../globals.h"

#include <string.h>

/*
 * CG_DrawScoreboard_Backdrop (0x300361d0)
 *
 * Draws the header/banner block at the top of the multiplayer scoreboard: a dark
 * background panel, a frame of divider bars, the localized game-type name, the map
 * name, and the server host name. Takes a single float argument `fade`, the global
 * scoreboard alpha (0..1). The panel is drawn at alpha fade*0.55, the bars at
 * fade*0.1; the four text lines are drawn at alpha = fade (the raw argument is
 * copied back into color[3] at 0x3003636b before any text draw).
 *
 * G_GetActivateEnt is a *server* entity-activation lookup returning gentity_t*;
 * this function does no entity work. It is pure cgame 2D HUD drawing: it registers
 * the "black"/"white" shaders, sets the 2D draw color and issues stretch-pics
 * (trap_R_SetColor / trap_R_DrawStretchPic), then formats/measures/draws text
 * through the cgame text traps (52 width, 53 height, 54 draw). The strings it
 * touches ("scoreboard gametype display", "CGAME_LISTENSERVER", "0.0.0.0:0",
 * "maps"/"mp"/".bsp") and the cgs.gametype/hostname/mapname mirrors it reads prove
 * the scoreboard-banner role. The symbolized Mac cgame confirms the exact source
 * name CG_DrawScoreboard_Backdrop.
 *
 * ABI: cdecl, one float arg (arg0 at entry+4), plain RET, no return value. The body
 * is /GS-guarded: it snapshots __security_cookie ([0x30081650]) on entry and
 * revalidates it via __security_check_cookie just before RET; that compiler
 * artifact is not modeled.
 */

/* Banner frame bars {x, y, w, h} in virtual 640x480 units (.rdata 0x30071ab0). */
const vec4_t cg_scoreboardBannerBars[6] = {
    { 123.0f,  25.0f, 394.0f,   2.0f },
    { 123.0f, 447.0f, 394.0f,   2.0f },
    { 123.0f,  27.0f,   2.0f, 420.0f },
    { 515.0f,  27.0f,   2.0f, 420.0f },
    { 125.0f,  51.0f, 390.0f,   1.0f },
    { 125.0f, 432.0f, 390.0f,   1.0f }
};
/* .rdata 0x30071b10, directly after the bars: an unreferenced 6, the Quake 3
 * `sizeof(table) / sizeof(table[0])` count (the draw loop folds it). */
const int cg_numScoreboardBannerBars = sizeof(cg_scoreboardBannerBars) / sizeof(cg_scoreboardBannerBars[0]);

/* Retained trap wrappers (cg_drawinformation.c); LTCG inlines them here. */

/*
 * Q3-family shape: Q_stricmpn strips the ".bsp" suffix and the "maps/" and
 * "mp/" prefixes (inlined three times, 0x30036450..0x30036573); Q_stricmp
 * inlines to its Q_stricmpn call with 99999 (0x30036705). Each text pair
 * shrinks its scale until it fits the 386-unit row.
 */
void CG_DrawScoreboard_Backdrop(float fade)
{
    vec4_t color;
    qhandle_t hShader;
    const char *gametype;
    const char *address;
    char mapName[64];
    char *s;
    float scale;
    float x;
    float y;
    int i;

    color[0] = 1.0f;
    color[1] = 1.0f;
    color[2] = 1.0f;
    color[3] = fade * 0.55f;
    trap_R_SetColor(color);
    CG_DrawPic(120, 22, 400, 430, trap_R_RegisterShaderNoMip(cg_blackMaterialName, 5));

    color[3] = fade * 0.1f;
    trap_R_SetColor(color);
    hShader = trap_R_RegisterShaderNoMip(cg_whiteMaterialName, 5);
    for (i = 0; i < 6; i++) {
        CG_DrawPic(cg_scoreboardBannerBars[i][0], cg_scoreboardBannerBars[i][1], cg_scoreboardBannerBars[i][2], cg_scoreboardBannerBars[i][3], hShader);
    }

    color[3] = fade;
    gametype = trap_SE_LocalizeMessage(trap_UI_GetGameTypeDisplayName(cgs.gametype), "scoreboard gametype display");
    scale = 0.41f;
/* Each y cast stores and FILDs the height difference before the first
 * Text_Paint push (0x300363c1, 0x300366cd, 0x30036843). */
    y = 51.0f - (float)((24 - trap_R_Text_Height(0, scale)) * 0.5f);
    trap_R_Text_Paint(129, y, 0, scale, color, gametype, 0, 0, 3);

    strcpy(mapName, cgs.mapname);
    s = mapName + strlen(mapName) - 4;
    if (!Q_stricmpn(s, ".bsp", 4)) {
        *s = 0;
    }
    s = mapName;
    if (!Q_stricmpn(s, "maps", 4) && (s[4] == '/' || s[4] == '\\')) {
        s += 5;
    }
    if (!Q_stricmpn(s, "mp", 2) && (s[2] == '/' || s[2] == '\\')) {
        s += 3;
    }

    scale = 0.41f;
    while (trap_R_Text_Width(gametype, 0, 0.41f, 0) + trap_R_Text_Width(s, 0, scale, 0) + 4 > 386 && scale > 0.075f) {
        scale -= 0.025f;
    }
    x = 511.0f - (trap_R_Text_Width(s, 0, scale, 0) + 4);
    y = 51.0f - (float)((24 - trap_R_Text_Height(0, scale)) * 0.5f);
    trap_R_Text_Paint(x, y, 0, scale, color, s, 0, 0, 3);

    address = trap_CL_GetServerIPAddress();
    if (!Q_stricmp(address, "0.0.0.0:0")) {
        address = CG_SafeTranslateString("CGAME_LISTENSERVER");
    }

    scale = 0.2f;
    while (trap_R_Text_Width(cgs.hostname, 0, scale, 0) + trap_R_Text_Width(address, 0, scale, 0) + 4 > 386 && scale > 0.075f) {
        scale -= 0.01f;
    }
    y = 447.0f - (float)((14 - trap_R_Text_Height(0, scale)) * 0.5f);
    trap_R_Text_Paint(129, y, 0, scale, color, cgs.hostname, 0, 0, 3);
    x = 511.0f - (trap_R_Text_Width(address, 0, scale, 0) + 4);
    trap_R_Text_Paint(x, y, 0, scale, color, address, 0, 0, 3);
}

