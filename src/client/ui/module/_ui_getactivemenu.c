/* _UI_GetActiveMenu: retail ui ui_main (split from ui_lifecycle.c). */
#include "../abi/ui_module_abi.h"
#include "ui_functions.h"

// Source: uo_ui_mp_x86.dll 0x4000ff30..0x4000ff36
// Exact same-module PPC symbol: _UI_GetActiveMenu.
int32_t _UI_GetActiveMenu(void)
{
    return ui_activeMenu;
}
