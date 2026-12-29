/* CG_ShellShock_Save_f: retail cgame cg_consolecmds (split from console_command_leaves.c). */

#include <stdint.h>
#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

void CG_ShellShock_Save_f(void) /* 0x300175f0 */
{
    char name[64];
    if (trap_Argc() != 2) {
        CG_Printf("USAGE: cg_shellshock_save <name>\n");
        return;
    }
    trap_Argv(1, name, sizeof(name));
    CG_SaveShellShockCvars(name);
}

void CG_TellTarget_f(void) /* 0x30017660 */
{
    int clientNum;
    char command[128];
    char message[128];

    clientNum = CG_CrosshairPlayer();
    if (clientNum == -1) {
        return;
    }

    trap_Args(message, 128);
    Com_sprintf(command, 128, "tell %i \"\x15%s\"", clientNum, message);
    trap_SendClientCommand(command);
}
