/* CG_ScoresUp_f: retail cgame cg_consolecmds (split from recovered_weapon_score_cvar_leaves.c). */

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

void CG_ScoresUp_f(void) /* 0x30017310: release of the +scores command */
{
    if (cg.showScores) {
        cg.showScores = qfalse;
        cg.scoreFadeTime = cg.time;
    }
}
