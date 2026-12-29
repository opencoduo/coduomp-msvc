#include "../module/ui_functions.h"

// Source: uo_ui_mp_x86.dll 0x40060000..0x400603ff.

// Source: uo_ui_mp_x86.dll 0x40011720..0x40011740
// Exact same-module PPC symbol: UI_ConfigString.
const char *UI_ConfigString(int32_t index)
{
    static char info[MAX_STRING_CHARS];
    trap_GetConfigString(index, info,
                         (int32_t)sizeof(info));
    return info;
}
