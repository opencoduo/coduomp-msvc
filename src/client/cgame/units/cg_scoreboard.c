/* Retail cgame cg_scoreboard translation unit: the module units in retail address order. */
#include "client/cgame/globals.h"
/* Source: uo_cgame_mp_x86.dll 0x30085db8 (.data); refs=2 width=4; first=0x30037c29; owner=cg_entitypreevent.
 * Example: 30037c29   8b 1d b8 5d 08 30            MOV EBX,dword ptr [0x30085db8] | 30037c43   89 1d b8 5d 08 30            MOV dword ptr [0x30085db8],EBX
 */
/* Source: uo_cgame_mp_x86.dll 0x30085db8. */
team_t cg_scoreboardLeadTeam = TEAM_ALLIES;
/* The column table precedes CG_DrawScoreboard_ListBanner: its header
 * strings end the unit's retail .rdata run (0x30079dcc..0x30079dfb). */
/*
 * Source: uo_cgame_mp_x86.dll 0x30071a60..0x30071aaf (.rdata) — the scoreboard
 * column table (see globals.h).
 */
const cgScoreboardColumn_t cg_scoreboardColumns[CG_SCOREBOARD_COLUMN_COUNT] = {
    { 4, 0.05f, "",                0 },
    { 0, 0.41f, "",                0 },
    { 1, 0.16f, "CGAME_SB_SCORE",  2 },
    { 2, 0.20f, "CGAME_SB_DEATHS", 2 },
    { 3, 0.18f, "CGAME_SB_PING",   2 }
};
#include "client/cgame/hud/cg_drawscoreboard_listbanner.c"
#include "client/cgame/hud/cg_drawobjectiveinfo.c"
#include "client/cgame/hud/cg_drawscoreboard_listcolumnheaders.c"
#include "client/cgame/hud/cg_scoreboardheight.c"
#include "client/cgame/functions/cg_checkdrawscoreboardline.c"
#include "client/cgame/hud/cg_drawscoreboard_getteamcolor.c"
#include "client/cgame/hud/cg_drawscoreboardteamheader.c"
#include "client/cgame/hud/cg_drawclientscore.c"
#include "client/cgame/hud/cg_drawscoreboard_scoreslist.c"
#include "client/cgame/hud/cg_drawscoreboard_scrollindicators.c"
#include "client/cgame/hud/cg_drawscoreboardbody.c"
#include "client/cgame/hud/cg_drawscoreboard.c"
#include "client/cgame/functions/isscoreboardshowing.c"
#include "client/cgame/functions/cg_scrollscoreboardup.c"
#include "client/cgame/hud/cg_scrollscoreboarddown.c"
#include "client/cgame/hud/cg_registerscoreboardshaders.c"
