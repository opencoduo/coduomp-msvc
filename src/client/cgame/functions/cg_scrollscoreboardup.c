/* CG_ScrollScoreboardUp: retail cgame cg_scoreboard (split from recovered_dobj_effect_state_leaves.c). */

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

// Source RVA: 0x30037e30
void CG_ScrollScoreboardUp(void)
{
    if (cg.scoreboardScrollPos > 0) {
        cg.scoreboardScrollPos = (int32_t)((uint32_t)cg.scoreboardScrollPos -
            (uint32_t)cg_scoreboardScrollStep.integer);
        if (cg.scoreboardScrollPos < 0)
            cg.scoreboardScrollPos = 0;
    }
}
