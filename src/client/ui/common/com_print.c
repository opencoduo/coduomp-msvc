#include "../module/ui_functions.h"

#include <stdarg.h>
#include <stdio.h>

// Source: uo_ui_mp_x86.dll 0x40007760..0x400077b7
// Exact same-module PPC symbol: Com_Error.
void Com_Error(errorParm_t level, const char *format, ...)
{
    char message[MAX_STRING_CHARS];
    va_list arguments;

    (void)level;
    va_start(arguments, format);
    /* Retail 0x40007787 passes three arguments: unbounded vsprintf. */
    vsprintf(message, format, arguments);
    va_end(arguments);
    trap_Error(va("%s", message));
}

// Source: uo_ui_mp_x86.dll 0x400077c0..0x40007817
// Exact same-module PPC symbol: Com_Printf.
void Com_Printf(const char *format, ...)
{
    char message[MAX_STRING_CHARS];
    va_list arguments;

    va_start(arguments, format);
    /* Retail 0x400077e7 passes three arguments: unbounded vsprintf. */
    vsprintf(message, format, arguments);
    va_end(arguments);
    trap_Print(va("%s", message));
}

// Source: uo_ui_mp_x86.dll 0x40007820..0x4000784c, no incoming reference.
// Quake 3 ui_atoms.c UI_ClampCvar, retained after Com_Printf; the body is
// byte-identical to Com_Clamp 0x40006100.
float UI_ClampCvar(float min, float max, float value)
{
    if (value < min) {
        return min;
    }
    if (value > max) {
        return max;
    }
    return value;
}
