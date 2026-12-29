#include "../module/ui_functions.h"
#include "../module/ui_globals.h"

// Source: uo_ui_mp_x86.dll 0x400078b0..0x400078da
// The ui_cache console dispatch, 0x810 menu stride, and same-module PPC call
// graph identify the inlined Display_CacheAll body as UI_Cache_f.
void UI_Cache_f(void)
{
    Display_CacheAll();
}
