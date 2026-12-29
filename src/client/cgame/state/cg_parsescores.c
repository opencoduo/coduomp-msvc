// Source: uo_cgame_mp_x86.dll 0x30038060..0x3003837a
//
// CG_ParseScores — consume the `scores` server-command arguments, rebuild the
// 64-row client scoreboard, and derive per-team row counts/average pings.
// Behavior plus the same-module PPC name CG_ParseScores
// identifies it directly.

#include "../client_recovered.h"
#include "../globals.h"

#include <string.h>

#define CG_SCORE_MAX_CLIENTS 64
#define CG_SCORE_FIRST_CLIENT_ARG 4
#define CG_SCORE_ARGS_PER_CLIENT 5
#define CG_SCORE_STATUS_LAST 16
#define CG_SCORE_STATUS_CONFIG_BASE 21
#define CG_SCORE_SHADER_LOAD_MODE 5
#define CG_SCORE_TEAM_COUNT 4

/* Q3/RTCW cg_servercmds.c CG_ParseScores shape: every row field is stored to
 * cg.scores[i] directly and re-read from there. */
void CG_ParseScores(void)
{
    int i;

    cg.numScores = atoi(CG_Argv(1));
    if (cg.numScores > CG_SCORE_MAX_CLIENTS) {
        cg.numScores = CG_SCORE_MAX_CLIENTS;
    }

    memset(cg.teamScores, 0, sizeof(cg.teamScores));
    cg.teamScores[TEAM_AXIS] = atoi(CG_Argv(2));
    cg.teamScores[TEAM_ALLIES] = atoi(CG_Argv(3));

    memset(cg.scores, 0, sizeof(cg.scores));
    memset(cg.scoreboardTeamPings, 0, sizeof(cg.scoreboardTeamPings));
    memset(cg.scoreboardTeamCount, 0, sizeof(cg.scoreboardTeamCount));

    for (i = 0; i < cg.numScores; i++) {
        cg.scores[i].client = atoi(CG_Argv(i * CG_SCORE_ARGS_PER_CLIENT + CG_SCORE_FIRST_CLIENT_ARG));
        cg.scores[i].score = atoi(CG_Argv(i * CG_SCORE_ARGS_PER_CLIENT + CG_SCORE_FIRST_CLIENT_ARG + 1));
        cg.scores[i].ping = atoi(CG_Argv(i * CG_SCORE_ARGS_PER_CLIENT + CG_SCORE_FIRST_CLIENT_ARG + 2));
        cg.scores[i].deaths = atoi(CG_Argv(i * CG_SCORE_ARGS_PER_CLIENT + CG_SCORE_FIRST_CLIENT_ARG + 3));
        cg.scores[i].statusIcon = atoi(CG_Argv(i * CG_SCORE_ARGS_PER_CLIENT + CG_SCORE_FIRST_CLIENT_ARG + 4));
        if (cg.scores[i].statusIcon > 0 && cg.scores[i].statusIcon <= CG_SCORE_STATUS_LAST) {
            cg.scores[i].statusIcon = trap_R_RegisterShaderNoMip(
                CG_ConfigString(cg.scores[i].statusIcon + CG_SCORE_STATUS_CONFIG_BASE),
                CG_SCORE_SHADER_LOAD_MODE);
        }

        if (cg.scores[i].client < 0 || cg.scores[i].client >= CG_SCORE_MAX_CLIENTS) {
            cg.scores[i].client = 0;
        }

        /* 0x30038278: clientInfo_t.score (+0x34), read by owner draw
         * CG_PLAYER_SCORE (21). */
        bgs.clientinfo[cg.scores[i].client].score = cg.scores[i].score;
        /* 0x30038284: one conditional value stored once to scores[i].team. */
        cg.scores[i].team = bgs.clientinfo[cg.scores[i].client].infoValid ? bgs.clientinfo[cg.scores[i].client].team : TEAM_FREE;

        /* clientState_t.team is a two-bit snapshot netfield: domain 0..3. */
        cg.scoreboardTeamCount[cg.scores[i].team]++;
        cg.scoreboardTeamPings[cg.scores[i].team] += cg.scores[i].ping;
    }

    for (i = 0; i < CG_SCORE_TEAM_COUNT; i++) {
        if (cg.scoreboardTeamCount[i] >= 1 && cg.scoreboardTeamPings[i] >= 1) {
            cg.scoreboardTeamPings[i] /= cg.scoreboardTeamCount[i];
        } else {
            cg.scoreboardTeamPings[i] = 0;
        }
    }
}
