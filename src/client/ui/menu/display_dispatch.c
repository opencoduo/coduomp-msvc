#include "../module/ui_functions.h"

// Source: uo_ui_mp_x86.dll 0x4001ce20..0x4001ce2b
void Menu_Reset(void)
{
    menuCount = 0;
}

// Source: uo_ui_mp_x86.dll 0x4001ce30..0x4001ce36
displayContextDef_t *Display_GetContext(void)
{
    return DC;
}
