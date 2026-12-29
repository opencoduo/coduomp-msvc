// Source: uo_cgame_mp_x86.dll 0x30037090..0x30037417

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <stdint.h>

/*
 * CG_DrawScoreboard_ListBanner (0x30037090)
 *
 * Draws one multiplayer-scoreboard team-section header: the "<team name> (N
 * players)" banner line and, for the AXIS/ALLIES sections, a per-team totals row
 * (the team score in the score column and average ping in the ping column).
 * Returns the Y at which the section's client rows should begin (the input Y
 * advanced past the 24-pixel banner). Called four times per frame by
 * CG_DrawScoreboard_ScoresList (0x30037b50), once per team section.
 * G_Damage is a
 * SERVER combat/damage routine (game_mp.dll); it does no drawing, touches no
 * cgame traps, and shares nothing with this body. This
 * function is pure cgame scoreboard UI: it formats a localized player-count
 * banner via CG_SE_LOCALIZE_MESSAGE, registers/sets a 2D shader (traps 89/72), draws the
 * banner background (CG_DrawPic), the team name and the totals columns
 * (CG_R_TEXT_PAINT text draws), and walks the static cg_scoreboardColumns[] table.
 * The name CG_DrawScoreboard_ListBanner is provisional, chosen by proven role
 * (it is the per-team banner drawer invoked by CG_DrawScoreboard_ScoresList, adjacent
 * to CG_DrawScoreboard_ListColumnHeaders / CG_DrawClientScore); the exact CoD:UO
 * symbol is not proven from the allowed inputs.
 *
 * ABI (proven from the four call sites 0x30037c49/c8f/cda/d28 in
 * CG_DrawScoreboard_ScoresList):
 *   - drawCtx : arg0, cdecl stack slot [ESP+0xb8] (a cgScoreboardDrawCtx_t *; only
 *               +0x0c, the fade alpha, is read -> MOV ECX,[EAX+0xc]).
 *   - y       : arg1, cdecl stack float [ESP+0xbc] (the section's top Y).
 *   - boardWidth : arg2, cdecl stack float [ESP+0xc0] (the caller's ESI, 374.0f
 *               or 382.0f; the banner-bar pixel width forwarded to CG_DrawPic).
 *   - bannerHeight : arg3, cdecl stack float [ESP+0xc4] (0x42000000 = 32.0f in
 *               every caller; the banner-bar pixel height for CG_DrawPic).
 *   - team    : EBX register argument (0/1/2 = the team_t section selector).
 *   - lineCounter : EDX register argument, `int *` (the running scoreboard line
 *               index; `*lineCounter` is compared/incremented for scroll clipping).
 *   - returns : float, on the x87 stack (y + 24.0f). Caller `FSTP [ESP+0x3c]`.
 *   RET with no immediate (caller-cleaned cdecl for the four stack slots; the two
 *   register args are not on the stack). Modeled as ordered parameters; no
 *   calling-convention attribute is added because the syntax-only build does not
 *   need one.
 *
 * SCROLL / OVERFLOW clipping (shared with CG_DrawClientScore, which reads the same
 * two globals):
 *   - cg.scoreboardOverflowed (0x3048a564): once a drawn line has flowed past the
 *     bottom of the visible area this latch is set; further header/row draws for
 *     the frame early-out. The body drawer clears it to 0 at frame start.
 *   - cg.scoreboardScrollPos (0x3048a560): the top visible line index. Lines whose
 *     running index is below the scroll position are skipped (counter advanced,
 *     nothing drawn).
 *
 * The /GS stack cookie is snapshotted on entry (__security_cookie into a local)
 * and verified on every exit via __security_check_cookie (0x30061639); that is an
 * MSVC calling-convention detail, recorded here but not part of the source logic.
 */

/* .rdata float constants (dumped by address; not inferred from neighbors). */
#define CG_SB_BANNER_HEIGHT      24.0f  /* [0x3007bdd4]: banner line height (Y advance) */
#define CG_SB_NAME_Y_OFFSET      18.0f  /* [0x3007bf10]: team-name baseline below Y */
#define CG_SB_ZERO                0.0f  /* [0x3007bcec]: 0.0f (non-measured x offset) */
#define CG_SB_BANNER_X          129.0f  /* 0x43010000: banner-bar / totals left X */
#define CG_SB_NAME_X            133.0f  /* 0x43050000: team-name draw X */
#define CG_SB_TEXT_SCALE         0.32f  /* 0x3ea3d70a: text scale for name/totals draws */

/* Fixed trailing mode word in the CG_R_TEXT_PAINT draw vector (PUSH 0x3). */
enum { CG_SB_TRAP54_MODE = 3 };

/* Shader-registration mode passed to CG_R_REGISTERSHADER for the banner bar. */
enum { CG_SB_BANNER_SHADER_MODE = 5 };

/*
 * Per-column value-source selector read at cg_scoreboardColumns[i].valueSelect
 * (+0x0c) — the field the header drawer at 0x30036d60 left `reserved`. This
 * function proves it is meaningful: only columns whose selector is 1 or 3 draw a
 * per-team aggregate value; every other selector (0/2/4) skips the column body.
 * Values from the .rdata table: {4,0,1,2,3} across the standalone pre-array dword
 * (0x30071a60) and cg_scoreboardColumns[0..3]. Provisional names by proven role.
 */
enum {
    CG_SB_VALSEL_TEAMSCORE = 1, /* draw cg.teamScores[team] (score column) */
    CG_SB_VALSEL_TEAMPING  = 3  /* draw cg.scoreboardTeamPings[team]  (ping column) */
};

/*
 * The banner player-count formats, localized via CG_SE_LOCALIZE_MESSAGE. Each has a "\x15"
 * (0x15) control prefix before "%i" — the string-editor width/pad code the CoD
 * localizer consumes. Dumped at their .rdata addresses.
 */
#define CG_SB_FMT_PLAYERS_SINGULAR "CGAME_SB_PLAYER\x15%i"   /* 0x30079cf8 */
#define CG_SB_FMT_PLAYERS_PLURAL   "CGAME_SB_PLAYERS\x15%i"  /* 0x30079ce4 */
#define CG_SB_KEY_BANNER_TEXT      "scoreboard banner text"  /* 0x30079d0c */
#define CG_SB_FMT_INT              "%i"                        /* 0x300769e0 */

/* Section selector encoded as `team - 0` / DEC EAX chain (0x30037171): the caller
 * passes team in EBX; TEAM_FREE => "None"/spectator-band banner, followed by
 * Axis and Allies, while other values select the default spectators banner. */

float CG_DrawScoreboard_ListBanner(const cgScoreboardDrawCtx_t *drawCtx, float y,
                                  float boardWidth, float bannerHeight, team_t team,
                                  int *lineCounter)
{
    float nameY;
    float x;
    int i;
    int count;
    const char *playersText;
    const char *teamName;
    const char *s;
    char iconName[64];
    char nameCvar[64];
    vec4_t color;

    /* Mac CG_DrawScoreboard_Backdrop (this body's traceback twin) calls
     * the retained line check 0x30036ed0; LTCG inlines it here. */
    if (!CG_CheckDrawScoreboardLine(lineCounter, y, CG_SB_BANNER_HEIGHT)) {
        return y;
    }

    color[0] = 1.0f;
    color[1] = 1.0f;
    color[2] = 1.0f;
    color[3] = drawCtx->color[3];

    /* Mac twin: one localize call per arm; LTCG cross-jumps the two tails
     * into one va CALL (0x30037149..0x30037159), so ESI/EDI are saved
     * before the colour stores, ahead of both arms. */
    count = cg.scoreboardTeamCount[team];
    if (count == 1) {
        playersText = trap_SE_LocalizeMessage(va(CG_SB_FMT_PLAYERS_SINGULAR, count), CG_SB_KEY_BANNER_TEXT);
    } else {
        playersText = trap_SE_LocalizeMessage(va(CG_SB_FMT_PLAYERS_PLURAL, count), CG_SB_KEY_BANNER_TEXT);
    }

    switch (team) {
    case TEAM_FREE:
        trap_Cvar_VariableStringBuffer(cg_scoreboardNoneBannerCvarName, iconName, sizeof(iconName));
        teamName = playersText;
        break;
    case TEAM_AXIS:
        trap_Cvar_VariableStringBuffer(cg_scoreboardAxisBannerCvarName, iconName, sizeof(iconName));
        trap_Cvar_VariableStringBuffer(cg_scoreboardAxisTeamNameCvarName, nameCvar, sizeof(nameCvar));
        teamName = va(cg_scoreboardTeamNameFormat,
                      trap_SE_LocalizeMessage(nameCvar, cg_scoreboardTeamNameLocalizationContext),
                      playersText);
        break;
    case TEAM_ALLIES:
        trap_Cvar_VariableStringBuffer(cg_scoreboardAlliesBannerCvarName, iconName, sizeof(iconName));
        trap_Cvar_VariableStringBuffer(cg_scoreboardAlliesTeamNameCvarName, nameCvar, sizeof(nameCvar));
        teamName = va(cg_scoreboardTeamNameFormat,
                      trap_SE_LocalizeMessage(nameCvar, cg_scoreboardTeamNameLocalizationContext),
                      playersText);
        break;
    default:
        trap_Cvar_VariableStringBuffer(cg_scoreboardSpectatorsBannerCvarName, iconName, sizeof(iconName));
        teamName = va(cg_scoreboardTeamNameFormat,
                      trap_SE_LocalizeMessage(cg_scoreboardSpectatorsLocalizationKey,
                                              cg_scoreboardTeamNameLocalizationContext),
                      playersText);
        break;
    }

    {
        qhandle_t shader = trap_R_RegisterShaderNoMip(iconName, CG_SB_BANNER_SHADER_MODE);

        trap_R_SetColor(color);
        CG_DrawPic(CG_SB_BANNER_X, y, boardWidth, bannerHeight, shader);
    }
    CG_DrawScoreboard_GetTeamColor(team, color);

    nameY = y + CG_SB_NAME_Y_OFFSET;
    trap_R_Text_Paint(CG_SB_NAME_X, nameY, 0, CG_SB_TEXT_SCALE, color, teamName, 0, 0, CG_SB_TRAP54_MODE);

    if (team == TEAM_AXIS || team == TEAM_ALLIES) {
        x = CG_SB_BANNER_X;
        for (i = 0; i < sizeof(cg_scoreboardColumns) / sizeof(cg_scoreboardColumns[0]); i++) {
            if (cg_scoreboardColumns[i].valueSelect == CG_SB_VALSEL_TEAMSCORE ||
                cg_scoreboardColumns[i].valueSelect == CG_SB_VALSEL_TEAMPING) {
                float xoff;

                s = va(CG_SB_FMT_INT, cg_scoreboardColumns[i].valueSelect == CG_SB_VALSEL_TEAMSCORE ?
                                          cg.teamScores[team] : cg.scoreboardTeamPings[team]);
                if (cg_scoreboardColumns[i].mode == CG_SB_COLUMN_MODE_MEASURED) {
                    /* The cast keeps the FISUB before the syscall's ADD ESP (0x30037383). */
                    xoff = (float)(boardWidth * cg_scoreboardColumns[i].widthFraction)
                           - trap_R_Text_Width(s, 0, CG_SB_TEXT_SCALE, 0);
                } else {
                    xoff = CG_SB_ZERO;
                }
                trap_R_Text_Paint(xoff + x, nameY, 0, CG_SB_TEXT_SCALE, color, s, 0, 0, CG_SB_TRAP54_MODE);
            }
            x = boardWidth * cg_scoreboardColumns[i].widthFraction + x;
        }
    }

    return y + CG_SB_BANNER_HEIGHT;
}
