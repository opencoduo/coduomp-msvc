/* CG_TargetCommand_f: retail cgame cg_consolecmds (split from console_command_leaves.c). */

#include <stdint.h>
#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

void CG_TargetCommand_f(void) /* 0x30017210 */
{
    int targetNum;
    char test[4];

    targetNum = CG_CrosshairPlayer();
    if (!targetNum) {
        return;
    }

    trap_Argv(1, test, 4);
    trap_SendConsoleCommand(va("gc %i %i", targetNum, atoi(test)));
}
