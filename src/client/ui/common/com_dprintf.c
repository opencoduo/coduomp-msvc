#include "../module/ui_functions.h"

#include <stdarg.h>
#include <stdio.h>

enum {
    COM_DEVELOPER_MESSAGE_SIZE = 4096
};

// Source: uo_ui_mp_x86.dll 0x400076e0..0x40007756
// Exact same-module PPC symbol: Com_DPrintf.
void Com_DPrintf(const char *format, ...)
{
    char message[COM_DEVELOPER_MESSAGE_SIZE];
    va_list arguments;

    if ((int32_t)trap_Cvar_VariableValue("com_developer") == 0) {
        return;
    }

    va_start(arguments, format);
    /* Retail 0x4000772c passes three arguments: unbounded vsprintf. */
    vsprintf(message, format, arguments);
    va_end(arguments);
    Com_Printf("%s", message);
}
