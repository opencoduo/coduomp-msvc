#include "../module/ui_functions.h"

// Source: uo_ui_mp_x86.dll 0x40007890..0x400078ac
// The exact same-module PPC symbol and unique 1024-byte cvar-buffer operation
// identify this function as UI_Cvar_VariableString.
const char *UI_Cvar_VariableString(const char *name)
{
    static char buffer[MAX_STRING_CHARS];
    trap_Cvar_VariableStringBuffer(name, buffer,
                                   MAX_STRING_CHARS);
    return buffer;
}
