/* String_Report: retail ui ui_shared (split from ui_report.c). */
#include "../module/ui_functions.h"
#include "../module/ui_globals.h"

// Source: uo_ui_mp_x86.dll 0x40011a50..0x40011ac9
// Exact same-module PPC symbol: String_Report.
void String_Report(void)
{
    float f;

    Com_Printf("Memory/String Pool Info\n");
    Com_Printf("----------------\n");
    f = strPoolIndex;
    f /= UI_STRING_POOL_CAPACITY;
    f *= 100;
    Com_Printf("String Pool is %.1f%% full, %i bytes out of %i used.\n", f, strPoolIndex, UI_STRING_POOL_CAPACITY);
    f = allocPoint;
    f /= UI_MEMORY_POOL_CAPACITY;
    f *= 100;
    Com_Printf("Memory Pool is %.1f%% full, %i bytes out of %i used.\n", f, allocPoint, UI_MEMORY_POOL_CAPACITY);
}
