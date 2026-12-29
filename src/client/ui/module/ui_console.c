#include "../abi/ui_module_abi.h"
#include "ui_functions.h"
#include "ui_globals.h"

enum { UI_CONSOLE_COMMAND_COMPARE_LIMIT = 99999 };

// Source: uo_ui_mp_x86.dll 0x40007870..0x4000788c
// Same-module PPC symbol: UI_Argv.
const char *UI_Argv(int32_t index)
{
    static char buffer[MAX_STRING_CHARS];
    trap_Argv(index, buffer, MAX_STRING_CHARS);
    return buffer;
}
