/* CG_TeamVoiceChat_f: retail cgame cg_consolecmds (split from console_command_leaves.c). */

#include <stdint.h>
#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

void CG_TeamVoiceChat_f(void) /* 0x30017820 */
{
    snapshot_t *snap;
    char token[64];
    if (trap_Argc() != 2) return;
    snap = cg.snap;
    if (snap != NULL && snap->ps.pmType != PM_TYPE_INTERMISSION &&
        (snap->ps.playerStateFlags & PSF_ACTIVE_PLAYER) == 0) {
        CG_Printf("%s\n", CG_SafeTranslateString("CGAME_NOSPECTATORVOICECHAT"));
        return;
    }
    trap_Argv(1, token, sizeof(token));
    trap_SendConsoleCommand(va("cmd vsay_team %s\n", token));
}
