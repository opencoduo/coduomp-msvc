// Source: uo_cgame_mp_x86.dll 0x30037b50..0x30037d8d
//
// CG_DrawScoreboard_ScoresList — draw the whole multiplayer scoreboard for one frame:
// the objective-info band, the localized column headers, the four team sections
// (the two scored teams in lead order, then free-for-all, then spectators), and
// the scroll indicators when the list overflows; finally it clamps the scroll
// position and resets the 2D draw color.
//
// CG_EntityPreEvent is entity-event dispatch (event bits, sound/effect spawns);
// this function does none of that. Its behaviour and call graph prove it owns the
// scoreboard-draw cluster:
//   * it registers the {1,1,1,alpha} draw color, calls
//     CG_DrawObjectiveInfo (0x30036900, "scoreboard objective info"),
//     CG_DrawScoreboard_ListHeight (0x30036e50), CG_DrawScoreboard_ListColumnHeaders
//     (0x30036d60), CG_DrawScoreboard_ListBanner (0x30037090) and
//     CG_DrawTeamOfClientScore (0x30037810) — the entire scoreboard section
//     drawer family, all of which name THIS address as their sole caller;
//   * it reads/writes the scoreboard state globals cg.scoreboardOverflowed,
//     cg.teamScores[], cg.scoreboardTeamCount[], cg_scoreboardLeadTeam and
//     cg.scoreboardScrollPos.
// The name CG_DrawScoreboard_ScoresList is the role already used by every callee's
// reconstruction comment and by the client_recovered.h forward decl
// (void CG_DrawScoreboard_ScoresList(float fadeAlpha)); exact original CoD symbol
// unproven, so it is a proven-role name, not an RVA/size match.
//
// ABI (i386, evidence): one cdecl stack arg (fadeAlpha, [ESP+0x20] read before the
// callee-save pushes). No result. RET with immediate-less cleanup is via
// ADD ESP,0x24 at 0x30037d89 (the trailing trap-72 call's 8-byte cleanup folded
// into the frame teardown). EBX/ESI/EDI are callee-saved (pushed/popped).
//
// FLOAT constants (dumped exact via objdump -s -j .rdata):
//   0x3007bdc0 = 0x43d80000 = 432.0f  (screen/visible-area height)
//   0x3007be40 = 0x40800000 = 4.0f    (inter-section vertical gap)
//   immediates: 0x42500000 = 52.0f (objective-band starting Y),
//               0x42000000 = 32.0f (team-header banner height),
//               0x43bb0000 = 374.0f / 0x43bf0000 = 382.0f (board width:
//               narrower when a scrollbar is shown), 0x3f800000 = 1.0f.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

/* Starting Y coordinate of the objective-text band. */
#define CG_SB_OBJECTIVE_BAND_START_Y 52.0f
/* Banner height passed to each team-section header. */
#define CG_SB_TEAM_BANNER_HEIGHT   32.0f
/* Vertical gap added after each drawn section. */
#define CG_SB_SECTION_GAP          4.0f
/* Visible-area height; if the list is taller a scrollbar is shown. */
#define CG_SB_VISIBLE_HEIGHT       432.0f
/* Board width with / without the scrollbar column. */
#define CG_SB_WIDTH_SCROLLING      374.0f
#define CG_SB_WIDTH_FULL           382.0f

void CG_DrawScoreboard_ScoresList(float fadeAlpha)
{
    cgScoreboardDrawCtx_t drawCtx;
    int scrollable;
    int lineCount;
    int sectionLine;
    float y;
    float boardWidth;
    float headerBottomY;
    team_t team;

    scrollable = 0;
    cg.scoreboardOverflowed = 0;
    drawCtx.color[0] = 1.0f;
    drawCtx.color[1] = 1.0f;
    drawCtx.color[2] = 1.0f;
    drawCtx.color[3] = fadeAlpha;

    y = CG_DrawObjectiveInfo(&drawCtx, CG_SB_OBJECTIVE_BAND_START_Y);
    if (CG_DrawScoreboard_ListHeight(&lineCount) > CG_SB_VISIBLE_HEIGHT - y) {
        boardWidth = CG_SB_WIDTH_SCROLLING;
        scrollable = 1;
    } else {
        boardWidth = CG_SB_WIDTH_FULL;
    }

    y = CG_DrawScoreboard_ListColumnHeaders(y + CG_SB_SECTION_GAP, boardWidth, drawCtx.color);
    headerBottomY = y;
    sectionLine = 0;

    if (cg.scoreboardTeamCount[TEAM_AXIS] || cg.scoreboardTeamCount[TEAM_ALLIES]) {
        if (cg.teamScores[TEAM_AXIS] > cg.teamScores[TEAM_ALLIES]) {
            team = TEAM_AXIS;
        } else if (cg.teamScores[TEAM_ALLIES] > cg.teamScores[TEAM_AXIS]) {
            team = TEAM_ALLIES;
        } else {
            team = cg_scoreboardLeadTeam;
        }
        cg_scoreboardLeadTeam = team;

        y = CG_DrawScoreboard_ListBanner(&drawCtx, y, boardWidth, CG_SB_TEAM_BANNER_HEIGHT, team, &sectionLine);
        y = CG_DrawTeamOfClientScore(&drawCtx, y, team, boardWidth, &sectionLine);

        team = (team == TEAM_AXIS) ? TEAM_ALLIES : TEAM_AXIS;
        y = CG_DrawScoreboard_ListBanner(&drawCtx, y + CG_SB_SECTION_GAP, boardWidth, CG_SB_TEAM_BANNER_HEIGHT, team,
                                        &sectionLine);
        y = CG_DrawTeamOfClientScore(&drawCtx, y, team, boardWidth, &sectionLine) + CG_SB_SECTION_GAP;
    }

    if (cg.scoreboardTeamCount[TEAM_FREE]) {
        y = CG_DrawScoreboard_ListBanner(&drawCtx, y, boardWidth, CG_SB_TEAM_BANNER_HEIGHT, TEAM_FREE, &sectionLine);
        y = CG_DrawTeamOfClientScore(&drawCtx, y, TEAM_FREE, boardWidth, &sectionLine) + CG_SB_SECTION_GAP;
    }

    if (cg.scoreboardTeamCount[TEAM_SPECTATOR]) {
        y = CG_DrawScoreboard_ListBanner(&drawCtx, y, boardWidth, CG_SB_TEAM_BANNER_HEIGHT, TEAM_SPECTATOR,
                                        &sectionLine);
        CG_DrawTeamOfClientScore(&drawCtx, y, TEAM_SPECTATOR, boardWidth, &sectionLine);
    }

    if (scrollable) {
        CG_DrawScrollbar(drawCtx.color, headerBottomY, lineCount, sectionLine);
    }

    if (cg.scoreboardScrollPos > lineCount - 1) {
        cg.scoreboardScrollPos = lineCount - 1;
    }

    trap_R_SetColor(NULL);
}
