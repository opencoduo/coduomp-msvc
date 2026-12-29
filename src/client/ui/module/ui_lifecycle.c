#include "../abi/ui_module_abi.h"
#include "ui_functions.h"

// Source: uo_ui_mp_x86.dll 0x40008bf0..0x40008c25
// The Windows optimizer expands Menus_CloseAll into a loop over the 0x810-byte
// menu array; the same-module PPC call graph retains the source-level call.
void UI_Shutdown(void)
{
    Menus_CloseAll();
    trap_LAN_SaveCachedServers();
}
