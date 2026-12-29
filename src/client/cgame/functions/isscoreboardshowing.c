/* CG_ScoreboardDisplayed: retail cgame cg_scoreboard (split from recovered_weapon_score_cvar_leaves.c). */

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

// Source RVA: 0x30037e20
qboolean CG_ScoreboardDisplayed(void)
{
    return cg.showScores != qfalse ? qtrue : qfalse;
}
