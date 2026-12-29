/* UI_ConsoleCommand: retail ui ui_atoms (split from ui_console.c). */
#include "../abi/ui_module_abi.h"
#include "ui_functions.h"
#include "ui_globals.h"

// Source: uo_ui_mp_x86.dll 0x400078e0..0x400079b1
// Same-module PPC symbol/call graph: UI_ConsoleCommand.
qboolean UI_ConsoleCommand(int32_t realtime)
{
    const char *command;

    uiInfo.uiDC.frameTime =
        realtime - uiInfo.uiDC.realTime;
    uiInfo.uiDC.realTime = realtime;
    command = UI_Argv(0);

    if (Q_stricmp(command, "ui_test") == 0) {
        UI_ShowPostGame(qtrue);
    }
    if (Q_stricmp(command, "ui_report") == 0) {
        UI_Report();
        return qtrue;
    }
    if (Q_stricmp(command, "ui_load") == 0) {
        UI_Load();
        return qtrue;
    }
    if (Q_stricmp(command, "ui_cache") == 0) {
        UI_Cache_f();
        return qtrue;
    }

    return Q_stricmp(command, "ui_cdkey") == 0;
}
