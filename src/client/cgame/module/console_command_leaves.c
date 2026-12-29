// Source: uo_cgame_mp_x86.dll console-command handlers at the RVAs shown.
// Evidence: corresponding records.

#include <stdint.h>
#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

void CG_ScoresDown_f(void) /* 0x30017330 */
{
    int32_t refreshDeadline = (int32_t)((uint32_t)cg.scoresRequestTime + 2000u);
    if (refreshDeadline < cg.time) {
        cg.scoresRequestTime = cg.time;
        trap_SendClientCommand("score");
        if (!cg.showScores) {
            cg.numScores = 0;
            cg.scoreboardScrollPos = 0;
        } else {
            /* 0x30017363 jumps directly to RET when the post-command value is
             * any nonzero dword; it does not normalize that value to qtrue. */
            return;
        }
    }
    cg.showScores = qtrue;
}

void CG_LoadHud_f(void) /* 0x30017380 */
{
    /* The retail frame holds only the /GS cookie: the original's hud-file
     * buffer is declared but unused. */
    char buff[1024];

    String_Init();
    Menu_Reset();
    CG_LoadMenus(5, "ui_mp/hud.txt");
    cg_loadHudState = 0;
}
